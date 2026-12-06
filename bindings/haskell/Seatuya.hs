-- | Seatuya -- the idiomatic layer of seatuya's Haskell binding, over the
-- generated raw layer "Seatuya.FFI":
--
-- > d <- open deviceId "192.168.1.50" localKey "3.5"
-- > ps <- refresh d                          -- fromList [(1,VBool True),(2,VInt 450) ...]
-- > set d 1 (VBool True)                     -- one data point
-- > write d (Map.fromList [(1, VBool True), (2, VInt 500)])   -- several, in one frame
-- > close d                                  -- or withDevice, or let the GC free it
-- > k <- fromConfig "sousvide" Nothing       -- from seatuya.conf
--
-- A failed call throws a 'SeatuyaError', whose 'errCode' is the
-- TUYA_ERR_* status.  The lower layers stay open: 'frameBuild', 'sendRaw',
-- 'recvFrame', 'frameDecode' and 'trace' on the same device, and
-- 'withHandle' for any call of "Seatuya.FFI".
--
-- Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
module Seatuya
  ( -- * Errors
    SeatuyaError (..)
  , version
  , parseProtocol
    -- * Data points
  , Value (..)
  , valueText
    -- * Devices
  , Device
  , Options (..)
  , defaultOptions
  , open
  , openWith
  , fromConfig
  , close
  , withDevice
  , withHandle
  , reconnect
  , disconnect
  , deviceId
  , host
  , protocol
  , session
  , isConnected
  , isEstablished
  , refresh
  , dps
  , get
  , set
  , write
  , ping
  , statusJson
    -- * Frames and bytes
  , frameBuild
  , frameDecode
  , sendRaw
  , recvFrame
  , trace
    -- * seatuya.conf
  , Config
  , loadConfig
  , loadTinytuya
  , configGet
  , closeConfig
  ) where

import Control.Exception (Exception, SomeException, bracket, catch, onException, throwIO)
import Control.Monad (forM, forM_, unless, void, when)
import Data.ByteString (ByteString)
import qualified Data.ByteString as B
import Data.IORef (IORef, newIORef, readIORef, writeIORef)
import Data.Map.Strict (Map)
import qualified Data.Map.Strict as Map
import Data.Maybe (catMaybes, fromMaybe)
import Foreign (ForeignPtr, FunPtr, Ptr, castPtr, finalizeForeignPtr, freeHaskellFunPtr,
                nullFunPtr, nullPtr, withForeignPtr)
import qualified Foreign.Concurrent as FC
import Numeric (showFFloat)
import qualified Seatuya.FFI as F

-- | A failed call: its TUYA_ERR_* status, what was being done, and why.
data SeatuyaError = SeatuyaError
  { errCode :: Int
  , errWhat :: String
  , errMessage :: String
  }

instance Show SeatuyaError where
  show e = errWhat e ++ ": " ++ errMessage e ++ " (" ++ show (errCode e) ++ ")"

instance Exception SeatuyaError

throwCode :: Int -> String -> IO a
throwCode rc what = do
  m <- F.tuya_errstr rc
  throwIO (SeatuyaError rc what m)

-- the status RC when it is not negative; else a SeatuyaError
check :: String -> IO Int -> IO Int
check what act = do
  rc <- act
  when (rc < 0) (throwCode rc what)
  return rc

check_ :: String -> IO Int -> IO ()
check_ what act = void (check what act)

-- | The library's version, "0.2.0".
version :: IO String
version = F.tuya_version

-- | "3.5" as a TUYA_PROTO_* value.
parseProtocol :: String -> IO Int
parseProtocol v = do
  (rc, p) <- F.tuya_protocol_parse v
  when (rc < 0) (throwCode rc ("protocol " ++ show v))
  return p

-- | A data point's value.  An object or array comes as its JSON text.
data Value
  = VBool Bool
  | VInt Int
  | VNumber Double
  | VStr String
  | VJson String
  deriving (Eq, Show)

-- | The value as text: true, 450, 2.5, hello, or a JSON value's text.
valueText :: Value -> String
valueText (VBool b) = if b then "true" else "false"
valueText (VInt i) = show i
valueText (VNumber x)
  | x == fromIntegral (round x :: Integer) = show (round x :: Integer)
  | otherwise = showFFloat Nothing x ""
valueText (VStr s) = s
valueText (VJson s) = s

-- | One device: freed by 'close', by 'withDevice', or by the GC.
data Device = Device
  { devPtr :: ForeignPtr F.Device
  , devClosed :: IORef Bool
  , devTrace :: IORef (Maybe (FunPtr F.TraceFn))
  }

-- | How 'openWith' opens a device.
data Options = Options
  { optPort :: Int            -- ^ 0: the default, 6668
  , optTimeoutMs :: Maybe Int -- ^ Nothing: the default
  , optConnect :: Bool        -- ^ False: credentials only, not connected
  }

-- | Port 0, the default timeout, connected.
defaultOptions :: Options
defaultOptions = Options {optPort = 0, optTimeoutMs = Nothing, optConnect = True}

wrapDevice :: Ptr F.Device -> IO Device
wrapDevice h = do
  closed <- newIORef False
  tr <- newIORef Nothing
  fp <- FC.newForeignPtr h $ do
    F.tuya_set_trace h nullFunPtr nullPtr
    F.tuya_free h
    readIORef tr >>= mapM_ freeHaskellFunPtr
  return (Device fp closed tr)

-- | A device, connected to HOST in protocol VERSION ("3.5").
open :: String -> String -> String -> String -> IO Device
open = openWith defaultOptions

-- | 'open', with 'Options'.
openWith :: Options -> String -> String -> String -> String -> IO Device
openWith o devId hst key ver = do
  (rc, h) <- F.tuya_new ver
  when (rc < 0) (throwCode rc ("tuya_new " ++ show ver))
  d <- wrapDevice h
  ( do
      check_ "credentials" (F.tuya_set_credentials h devId key)
      forM_ (optTimeoutMs o) $ \ms -> check_ "timeout" (F.tuya_set_timeout h ms)
      when (optConnect o) $ check_ ("connect " ++ hst) (F.tuya_connect h hst (optPort o))
    )
    `onException` close d
  return d

-- | The device [NAME] of seatuya.conf at PATH (Nothing: the usual place).
fromConfig :: String -> Maybe FilePath -> IO Device
fromConfig name path = do
  c <- loadConfig path
  [i, ip, k, v] <- forM ["device_id", "ip", "local_key", "version"] (configGet c name)
  closeConfig c
  case (i, ip, k) of
    (Just i', Just ip', Just k') -> open i' ip' k' (fromMaybe "3.3" v)
    _ -> throwIO (SeatuyaError F.TUYA_ERR_INVAL "seatuya.conf"
                    ("[" ++ name ++ "] lacks device_id, ip or local_key"))

-- | Frees the device; it may be called more than once.
close :: Device -> IO ()
close d = do
  c <- readIORef (devClosed d)
  unless c $ do
    writeIORef (devClosed d) True
    finalizeForeignPtr (devPtr d)

-- | Opens a device for ACTION, and closes it after, whatever happens.
withDevice :: IO Device -> (Device -> IO a) -> IO a
withDevice opening = bracket opening close

-- | The raw handle, for "Seatuya.FFI"'s calls: the layers stay open.
withHandle :: Device -> (Ptr F.Device -> IO a) -> IO a
withHandle d f = do
  c <- readIORef (devClosed d)
  when c $ throwIO (SeatuyaError F.TUYA_ERR_STATE "seatuya" "the device is closed")
  withForeignPtr (devPtr d) f

-- connection

reconnect :: Device -> IO ()
reconnect d = withHandle d $ check_ "reconnect" . F.tuya_reconnect

disconnect :: Device -> IO ()
disconnect d = withHandle d F.tuya_disconnect

deviceId :: Device -> IO String
deviceId d = withHandle d $ fmap snd . F.tuya_device_id

host :: Device -> IO String
host d = withHandle d $ fmap snd . F.tuya_host

-- | The protocol's name, "3.5".
protocol :: Device -> IO String
protocol d = withHandle d $ \h -> F.tuya_protocol h >>= fmap snd . F.tuya_protocol_name

-- | The session's state, a TUYA_SESSION_* value.
session :: Device -> IO Int
session d = withHandle d F.tuya_session

isConnected :: Device -> IO Bool
isConnected d = withHandle d $ fmap (>= 0) . F.tuya_fd

isEstablished :: Device -> IO Bool
isEstablished d = (== F.TUYA_SESSION_ESTABLISHED) <$> session d

-- data points

valueAt :: Ptr F.Device -> Int -> IO (Maybe Value)
valueAt h i = do
  t <- F.tuya_dp_type_at h i
  case t of
    F.TUYA_VAL_BOOL -> Just . VBool . (/= 0) <$> F.tuya_dp_int_at h i
    F.TUYA_VAL_INT -> Just . VInt <$> F.tuya_dp_int_at h i
    F.TUYA_VAL_NUMBER -> Just . number <$> str
    F.TUYA_VAL_STR -> Just . VStr <$> str
    F.TUYA_VAL_JSON -> Just . VJson <$> str
    _ -> return Nothing
  where
    str = snd <$> F.tuya_dp_str_at h i
    number s = case reads s of
      [(x, "")] -> VNumber x
      _ -> VJson s

-- | Asks the device for its data points.
refresh :: Device -> IO (Map Int Value)
refresh d = do
  withHandle d $ check_ "refresh" . F.tuya_refresh
  dps d

-- | The data points the last exchange left.
dps :: Device -> IO (Map Int Value)
dps d = withHandle d $ \h -> do
  n <- F.tuya_dp_count h
  ps <- forM [0 .. n - 1] $ \i -> do
    k <- F.tuya_dp_id_at h i
    fmap ((,) k) <$> valueAt h i
  return (Map.fromList (catMaybes ps))

-- | One data point's value, or Nothing.
get :: Device -> Int -> IO (Maybe Value)
get d dp = withHandle d $ \h -> do
  i <- F.tuya_dp_index h dp
  if i < 0 then return Nothing else valueAt h i

-- | Writes one data point.
set :: Device -> Int -> Value -> IO ()
set d dp v = write d (Map.singleton dp v)

-- | Writes the values in one frame, in the order of their numbers.
write :: Device -> Map Int Value -> IO ()
write d m = withHandle d $ \h -> do
  check_ "write" (F.tuya_write_begin h)
  forM_ (Map.toAscList m) (\(dp, v) -> check_ ("dp " ++ show dp) (one h dp v))
    `onException` F.tuya_write_abort h
  check_ "write" (F.tuya_write_commit h)
  where
    one h dp (VBool b) = F.tuya_write_bool h dp (if b then 1 else 0)
    one h dp (VInt i) = F.tuya_write_int h dp i
    one h dp (VNumber x)
      | isNaN x || isInfinite x = return F.TUYA_ERR_INVAL
      | otherwise = F.tuya_write_number h dp (show x)
    one h dp (VStr s) = F.tuya_write_str h dp s
    one h dp (VJson s) = F.tuya_write_str h dp s

-- | Sends a heartbeat and waits for its answer.
ping :: Device -> IO ()
ping d = withHandle d $ check_ "ping" . F.tuya_ping

-- | The last answer as the device sent it.
statusJson :: Device -> IO (Maybe String)
statusJson d = withHandle d $ \h -> do
  (rc, s) <- F.tuya_status_json h
  return (if rc == F.TUYA_OK then Just s else Nothing)

-- frames and bytes (the lower layers)

-- | An encrypted frame for the command CMD (a TUYA_CMD_*), with PAYLOAD
-- ("": the command's own).
frameBuild :: Device -> Int -> String -> IO ByteString
frameBuild d cmd payload = withHandle d $ \h -> do
  (rc, f) <- F.tuya_frame_build h cmd payload F.TUYA_MAX_FRAME
  when (rc < 0) (throwCode rc "frame_build")
  return f

-- | Decrypts a received frame and keeps its data points.
frameDecode :: Device -> ByteString -> IO ()
frameDecode d f = withHandle d $ \h -> check_ "frame_decode" (F.tuya_frame_decode h f)

-- | Sends bytes as they are; how many were sent.
sendRaw :: Device -> ByteString -> IO Int
sendRaw d b = withHandle d $ \h -> check "send_raw" (F.tuya_send h b)

-- | Receives one whole frame, of MINSIZE bytes at least.
recvFrame :: Device -> Int -> IO ByteString
recvFrame d minsize = withHandle d $ \h -> do
  (rc, f) <- F.tuya_recv_frame h F.TUYA_MAX_FRAME minsize
  when (rc < 0) (throwCode rc "recv_frame")
  return f

-- | @f sent frame@ for every frame sent (True) or received; Nothing stops
-- it.  An exception in f goes no further.
trace :: Device -> Maybe (Bool -> ByteString -> IO ()) -> IO ()
trace d mf = withHandle d $ \h -> do
  old <- readIORef (devTrace d)
  case mf of
    Nothing -> do
      F.tuya_set_trace h nullFunPtr nullPtr
      writeIORef (devTrace d) Nothing
    Just f -> do
      fp <- F.mkTraceFn $ \_ tx buf len -> do
        b <- B.packCStringLen (castPtr buf, fromIntegral len)
        f (tx /= 0) b `catch` ignore
      F.tuya_set_trace h fp nullPtr
      writeIORef (devTrace d) (Just fp)
  mapM_ freeHaskellFunPtr old
  where
    ignore :: SomeException -> IO ()
    ignore _ = return ()

-- seatuya.conf

-- | seatuya.conf (seatuya.conf(5)), or a tinytuya.json: freed by
-- 'closeConfig' or by the GC.
newtype Config = Config (IORef (Maybe (ForeignPtr F.Conf)))

loadWith :: (String -> IO (Int, Ptr F.Conf)) -> Maybe FilePath -> IO Config
loadWith loader path = do
  (_, p) <- loader (fromMaybe "" path)
  when (p == nullPtr) $
    throwIO (SeatuyaError F.TUYA_ERR_NOMEM "seatuya.conf" "no memory for the configuration")
  (ec, m) <- F.tuya_conf_error p
  case () of
    _ | ec /= F.TUYA_OK || not (null m) -> do
      F.tuya_conf_free p
      throwIO (SeatuyaError F.TUYA_ERR_INVAL "seatuya.conf" m)
    _ -> do
      fp <- FC.newForeignPtr p (F.tuya_conf_free p)
      Config <$> newIORef (Just fp)

-- | seatuya.conf at PATH (Nothing: the usual place); a SeatuyaError says
-- why it cannot be read.
loadConfig :: Maybe FilePath -> IO Config
loadConfig = loadWith F.tuya_conf_load

-- | A tinytuya.json at PATH (Nothing: the usual place).
loadTinytuya :: Maybe FilePath -> IO Config
loadTinytuya = loadWith F.tuya_conf_load_tinytuya

-- | KEY in [TABLE] ("": tinytuya.json's top level), or Nothing.
configGet :: Config -> String -> String -> IO (Maybe String)
configGet (Config r) table key = do
  c <- readIORef r
  case c of
    Nothing -> return Nothing
    Just fp -> withForeignPtr fp $ \p -> do
      (rc, v) <- F.tuya_conf_get p table key
      return (if rc == F.TUYA_OK then Just v else Nothing)

-- | Frees it; it may be called more than once.
closeConfig :: Config -> IO ()
closeConfig (Config r) = do
  readIORef r >>= mapM_ finalizeForeignPtr
  writeIORef r Nothing
