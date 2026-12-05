-- test_haskell.hs -- the Haskell binding (bindings/haskell) against
-- tests/fakedev: the scenario every binding's test follows.  Built by
-- tests/bindings.sh with ghc -Wall -Werror, and run with FAKEDEV and
-- TMPDIR_BIND set.  Copyright (c) 2026 David Walther.  ISC licence: see
-- COPYING.
module Main (main) where

import Control.Exception (try)
import Control.Monad (forM_, unless, void)
import qualified Data.ByteString as B
import Data.IORef (IORef, modifyIORef, newIORef, readIORef)
import Data.List (intercalate, isInfixOf, isPrefixOf, tails)
import qualified Data.Map.Strict as Map
import Data.Maybe (fromMaybe)
import Seatuya
import qualified Seatuya.FFI as F
import System.Environment (getEnv, lookupEnv)
import System.Exit (exitFailure)
import System.IO (hGetLine)
import System.Process

key, dev :: String
key = "0123456789abcdef"
dev = "bfa1b2c3d4e5f60718293a"

check :: IORef Int -> String -> String -> String -> IO ()
check failed name got want
  | got == want = putStrLn ("PASS: " ++ name)
  | otherwise = do
      putStrLn ("FAIL: " ++ name ++ ": got [" ++ got ++ "], want [" ++ want ++ "]")
      modifyIORef failed (+ 1)

-- a map as "1=false 2=-5 3=hello 4=2.5"
showMap :: Map.Map Int Value -> String
showMap m = unwords [show k ++ "=" ++ valueText v | (k, v) <- Map.toAscList m]

-- a fakedev, started and ready
fake :: String -> FilePath -> IO ProcessHandle
fake v logf = do
  exe <- getEnv "FAKEDEV"
  (_, Just out, _, ph) <-
    createProcess
      (proc exe ["-v", v, "-k", key, "-i", dev, "-l", logf, "-t", "60",
                 "-s", "{\"1\":false,\"2\":-5,\"3\":\"hello\",\"4\":2.5}"])
        {std_out = CreatePipe}
  void (hGetLine out) -- "ready"
  return ph

stop :: ProcessHandle -> IO ()
stop ph = terminateProcess ph >> void (waitForProcess ph)

-- the CONTROL lines of a fakedev's log
controls :: FilePath -> IO String
controls logf = do
  ls <- lines <$> readFile logf
  return $ intercalate "|"
    [ trim t | l <- ls, " CONTROL " `isInfixOf` l
    , t <- take 1 [t' | t' <- tails l, "CONTROL " `isPrefixOf` t'] ]
  where
    trim = reverse . dropWhile (== ' ') . reverse

-- opening DEV in VERSION: its error code, or 0
openCode :: Int -> String -> IO Int
openCode timeout v = do
  r <- try (openWith defaultOptions {optTimeoutMs = Just timeout} dev "127.0.0.1" key v)
  case r of
    Left e -> return (errCode e)
    Right d -> close d >> return 0

main :: IO ()
main = do
  failed <- newIORef (0 :: Int)
  tmp <- fromMaybe "." <$> lookupEnv "TMPDIR_BIND"
  let ck = check failed

  version >>= \v -> ck "version" v "0.2.0"
  ck "enum" (show F.TUYA_ERR_TIMEOUT ++ show F.TUYA_PROTO_V35) "-63"
  F.tuya_errstr F.TUYA_ERR_TIMEOUT >>= \s -> ck "errstr" s "timed out"
  openCode 500 "9.9" >>= \c -> ck "a bad version" (show c) (show F.TUYA_ERR_INVAL)

  forM_ ["3.3", "3.5"] $ \v -> do
    let logf = tmp ++ "/fake-haskell-" ++ v ++ ".log"
    openCode 500 v >>= \c -> ck (v ++ " refused") (show c) (show F.TUYA_ERR_CONNECT)
    ph <- fake v logf
    seen <- newIORef []
    d <- withDevice (open dev "127.0.0.1" key v) $ \d -> do
      isEstablished d >>= \e -> ck (v ++ " established") (show e) "True"
      deviceId d >>= \i -> ck (v ++ " device_id") i dev
      protocol d >>= \p -> ck (v ++ " protocol") p v
      refresh d >>= \m -> ck (v ++ " refresh") (showMap m) "1=false 2=-5 3=hello 4=2.5"
      get d 3 >>= \x -> ck (v ++ " get 3") (show x) (show (Just (VStr "hello")))
      get d 99 >>= \x -> ck (v ++ " absent") (show x) "Nothing"
      set d 1 (VBool True)
      write d (Map.fromList [(3, VStr "world"), (2, VInt 450)])
      refresh d >>= \m -> ck (v ++ " after the writes") (showMap m) "1=true 2=450 3=world 4=2.5"
      trace d (Just (\sent f -> modifyIORef seen (++ [(if sent then "out" else "in") ++
                                                     (if B.length f > 20 then " frame" else "")])))
      ping d
      trace d Nothing
      readIORef seen >>= \s ->
        ck (v ++ " trace: the heartbeat out, its answer in") (intercalate "," s) "out frame,in frame"
      f <- frameBuild d F.TUYA_CMD_DP_QUERY ""
      void (sendRaw d f)
      recvFrame d 30 >>= frameDecode d
      get d 3 >>= \x -> ck (v ++ " frames by hand") (show x) (show (Just (VStr "world")))
      statusJson d >>= \j ->
        ck (v ++ " status_json") (show (maybe False ("\"world\"" `isInfixOf`) j)) "True"
      -- the last two writes the device is to receive
      set d 1 (VBool False)
      set d 2 (VInt 7)
      return d
    close d -- closed already: nothing
    r <- try (isConnected d)
    ck (v ++ " closed") (either (show . errCode) show r) (show F.TUYA_ERR_STATE)
    stop ph
    controls logf >>= \c ->
      ck (v ++ " the device received") c
        "CONTROL 1=true|CONTROL 2=450 3=\"world\"|CONTROL 1=false|CONTROL 2=7"

  -- the handshake a step at a time, through the raw layer
  ph <- fake "3.5" (tmp ++ "/fake-haskell-hs.log")
  (rc, h) <- F.tuya_new "3.5"
  ck "hs new" (show rc) "0"
  F.tuya_set_credentials h dev key >>= \c -> ck "hs credentials" (show c) "0"
  F.tuya_connect_tcp h "127.0.0.1" 0 >>= \c -> ck "hs connect_tcp" (show c) "0"
  F.tuya_session_begin h >>= \c -> ck "hs session_begin" (show c) "0"
  (n, fr) <- F.tuya_recv_frame h 4096 0
  ck "hs answer" (show (n > 0)) "True"
  F.tuya_session_end h fr >>= \c -> ck "hs session_end" (show c) "0"
  F.tuya_session h >>= \s -> ck "hs established" (show s) (show F.TUYA_SESSION_ESTABLISHED)
  F.tuya_free h
  stop ph

  -- seatuya.conf
  let conf = tmp ++ "/seatuya-haskell.conf"
  writeFile conf $ unlines
    [ "[kitchen]", "device_id = \"" ++ dev ++ "\"", "local_key = \"" ++ key ++ "\""
    , "ip = \"127.0.0.1\"", "version = \"3.3\"" ]
  ph2 <- fake "3.3" (tmp ++ "/fake-haskell-conf.log")
  withDevice (fromConfig "kitchen" (Just conf)) $ \d ->
    refresh d >>= \m -> ck "conf: from_config" (maybe "" valueText (Map.lookup 3 m)) "hello"
  stop ph2
  c <- loadConfig (Just conf)
  configGet c "kitchen" "version" >>= \x -> ck "conf: get" (show x) (show (Just "3.3"))
  configGet c "kitchen" "nothing" >>= \x -> ck "conf: absent key" (show x) "Nothing"
  closeConfig c
  closeConfig c
  configGet c "kitchen" "version" >>= \x -> ck "conf: closed" (show x) "Nothing"
  r <- try (loadConfig (Just (tmp ++ "/absent.conf")))
  ck "conf: absent file" (either (const "raised") (const "loaded") (r :: Either SeatuyaError Config))
    "raised"

  nf <- readIORef failed
  putStrLn (show nf ++ " failed")
  unless (nf == 0) exitFailure
