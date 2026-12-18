{-# LANGUAGE PatternSynonyms #-}
-- | Seatuya.FFI -- the raw layer of seatuya's Haskell binding.
-- Made by tools/genapi from api/seatuya.api (make api): do not edit.
-- Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
--
-- Every call of libseatuya (seatuya(3)): c_NAME is the C function as it
-- is, NAME its wrapper with Haskell's types.  An out argument is not
-- passed but returned after the result, in a tuple; bytes are a
-- ByteString; a buffer the call fills is given by its size and returned
-- as a ByteString; an array is a list.  A string argument is a String,
-- "" passed as NULL; a string result is copied (a Maybe String when the
-- call may return NULL).  Handles are Ptrs, freed with their free call;
-- a callback is a FunPtr made with mkNAME, freed by its maker with
-- freeHaskellFunPtr once nothing calls it.  Every constant and enum
-- member is a pattern of type Int.  The idiomatic layer is Seatuya.
module Seatuya.FFI where

import Data.ByteString (ByteString)
import qualified Data.ByteString as B
import Foreign
import Foreign.C
import qualified GHC.Foreign as GF
import GHC.IO.Encoding (utf8)

-- | S as a C string for the call (UTF-8), or NULL when it is empty
withStr :: String -> (CString -> IO a) -> IO a
withStr "" f = f nullPtr
withStr s f = GF.withCString utf8 s f

-- | a string the library returned, copied; NULL is ""
peekStr :: CString -> IO String
peekStr p = if p == nullPtr then return "" else GF.peekCString utf8 p

-- | tuya_device_t, a handle: only ever a Ptr
data Device

-- | told of each frame sent or received
type TraceFn = (Ptr ()) -> CInt -> (Ptr CUChar) -> CInt -> IO ()

-- | a FunPtr for a Haskell function, to be freed with freeHaskellFunPtr
foreign import ccall "wrapper" mkTraceFn :: TraceFn -> IO (FunPtr TraceFn)

-- | tuya_conf_t, a handle: only ever a Ptr
data Conf

-- | tuya_obj_t, a handle: only ever a Ptr
data Obj

-- | tuya_cloud_t, a handle: only ever a Ptr
data Cloud

-- enum tuya_err
pattern TUYA_OK :: Int
pattern TUYA_OK = 0
pattern TUYA_ERR_INVAL :: Int
pattern TUYA_ERR_INVAL = -1
pattern TUYA_ERR_NOMEM :: Int
pattern TUYA_ERR_NOMEM = -2
pattern TUYA_ERR_STATE :: Int
pattern TUYA_ERR_STATE = -3
pattern TUYA_ERR_RESOLVE :: Int
pattern TUYA_ERR_RESOLVE = -4
pattern TUYA_ERR_CONNECT :: Int
pattern TUYA_ERR_CONNECT = -5
pattern TUYA_ERR_TIMEOUT :: Int
pattern TUYA_ERR_TIMEOUT = -6
pattern TUYA_ERR_IO :: Int
pattern TUYA_ERR_IO = -7
pattern TUYA_ERR_PROTOCOL :: Int
pattern TUYA_ERR_PROTOCOL = -8
pattern TUYA_ERR_CRYPTO :: Int
pattern TUYA_ERR_CRYPTO = -9
pattern TUYA_ERR_SESSION :: Int
pattern TUYA_ERR_SESSION = -10
pattern TUYA_ERR_DEVICE :: Int
pattern TUYA_ERR_DEVICE = -11
pattern TUYA_ERR_NOSPACE :: Int
pattern TUYA_ERR_NOSPACE = -12
pattern TUYA_ERR_AGAIN :: Int
pattern TUYA_ERR_AGAIN = -13
pattern TUYA_ERR_ABSENT :: Int
pattern TUYA_ERR_ABSENT = -14

-- enum tuya_command
pattern TUYA_CMD_UDP :: Int
pattern TUYA_CMD_UDP = 0
pattern TUYA_CMD_AP_CONFIG :: Int
pattern TUYA_CMD_AP_CONFIG = 1
pattern TUYA_CMD_ACTIVE :: Int
pattern TUYA_CMD_ACTIVE = 2
pattern TUYA_CMD_BIND :: Int
pattern TUYA_CMD_BIND = 3
pattern TUYA_CMD_RENAME_GW :: Int
pattern TUYA_CMD_RENAME_GW = 4
pattern TUYA_CMD_RENAME_DEVICE :: Int
pattern TUYA_CMD_RENAME_DEVICE = 5
pattern TUYA_CMD_UNBIND :: Int
pattern TUYA_CMD_UNBIND = 6
pattern TUYA_CMD_CONTROL :: Int
pattern TUYA_CMD_CONTROL = 7
pattern TUYA_CMD_STATUS :: Int
pattern TUYA_CMD_STATUS = 8
pattern TUYA_CMD_HEART_BEAT :: Int
pattern TUYA_CMD_HEART_BEAT = 9
pattern TUYA_CMD_DP_QUERY :: Int
pattern TUYA_CMD_DP_QUERY = 10
pattern TUYA_CMD_QUERY_WIFI :: Int
pattern TUYA_CMD_QUERY_WIFI = 11
pattern TUYA_CMD_TOKEN_BIND :: Int
pattern TUYA_CMD_TOKEN_BIND = 12
pattern TUYA_CMD_CONTROL_NEW :: Int
pattern TUYA_CMD_CONTROL_NEW = 13
pattern TUYA_CMD_ENABLE_WIFI :: Int
pattern TUYA_CMD_ENABLE_WIFI = 14
pattern TUYA_CMD_DP_QUERY_NEW :: Int
pattern TUYA_CMD_DP_QUERY_NEW = 16
pattern TUYA_CMD_SCENE_EXECUTE :: Int
pattern TUYA_CMD_SCENE_EXECUTE = 17
pattern TUYA_CMD_UPDATEDPS :: Int
pattern TUYA_CMD_UPDATEDPS = 18
pattern TUYA_CMD_UDP_NEW :: Int
pattern TUYA_CMD_UDP_NEW = 19
pattern TUYA_CMD_AP_CONFIG_NEW :: Int
pattern TUYA_CMD_AP_CONFIG_NEW = 20
pattern TUYA_CMD_GET_LOCAL_TIME :: Int
pattern TUYA_CMD_GET_LOCAL_TIME = 28
pattern TUYA_CMD_WEATHER_OPEN :: Int
pattern TUYA_CMD_WEATHER_OPEN = 32
pattern TUYA_CMD_WEATHER_DATA :: Int
pattern TUYA_CMD_WEATHER_DATA = 33
pattern TUYA_CMD_STATE_UPLOAD_SYN :: Int
pattern TUYA_CMD_STATE_UPLOAD_SYN = 34
pattern TUYA_CMD_STATE_UPLOAD_SYN_RECV :: Int
pattern TUYA_CMD_STATE_UPLOAD_SYN_RECV = 35
pattern TUYA_CMD_HEART_BEAT_STOP :: Int
pattern TUYA_CMD_HEART_BEAT_STOP = 37
pattern TUYA_CMD_STREAM_TRANS :: Int
pattern TUYA_CMD_STREAM_TRANS = 38
pattern TUYA_CMD_GET_WIFI_STATUS :: Int
pattern TUYA_CMD_GET_WIFI_STATUS = 43
pattern TUYA_CMD_WIFI_CONNECT_TEST :: Int
pattern TUYA_CMD_WIFI_CONNECT_TEST = 44
pattern TUYA_CMD_GET_MAC :: Int
pattern TUYA_CMD_GET_MAC = 45
pattern TUYA_CMD_GET_IR_STATUS :: Int
pattern TUYA_CMD_GET_IR_STATUS = 46
pattern TUYA_CMD_IR_TX_RX_TEST :: Int
pattern TUYA_CMD_IR_TX_RX_TEST = 47
pattern TUYA_CMD_LAN_GW_ACTIVE :: Int
pattern TUYA_CMD_LAN_GW_ACTIVE = 240
pattern TUYA_CMD_LAN_SUB_DEV_REQUEST :: Int
pattern TUYA_CMD_LAN_SUB_DEV_REQUEST = 241
pattern TUYA_CMD_LAN_DELETE_SUB_DEV :: Int
pattern TUYA_CMD_LAN_DELETE_SUB_DEV = 242
pattern TUYA_CMD_LAN_REPORT_SUB_DEV :: Int
pattern TUYA_CMD_LAN_REPORT_SUB_DEV = 243
pattern TUYA_CMD_LAN_SCENE :: Int
pattern TUYA_CMD_LAN_SCENE = 244
pattern TUYA_CMD_LAN_PUBLISH_CLOUD_CONFIG :: Int
pattern TUYA_CMD_LAN_PUBLISH_CLOUD_CONFIG = 245
pattern TUYA_CMD_LAN_PUBLISH_APP_CONFIG :: Int
pattern TUYA_CMD_LAN_PUBLISH_APP_CONFIG = 246
pattern TUYA_CMD_LAN_EXPORT_APP_CONFIG :: Int
pattern TUYA_CMD_LAN_EXPORT_APP_CONFIG = 247
pattern TUYA_CMD_LAN_PUBLISH_SCENE_PANEL :: Int
pattern TUYA_CMD_LAN_PUBLISH_SCENE_PANEL = 248
pattern TUYA_CMD_LAN_REMOVE_GW :: Int
pattern TUYA_CMD_LAN_REMOVE_GW = 249
pattern TUYA_CMD_LAN_CHECK_GW_UPDATE :: Int
pattern TUYA_CMD_LAN_CHECK_GW_UPDATE = 250
pattern TUYA_CMD_LAN_GW_UPDATE :: Int
pattern TUYA_CMD_LAN_GW_UPDATE = 251
pattern TUYA_CMD_LAN_SET_GW_CHANNEL :: Int
pattern TUYA_CMD_LAN_SET_GW_CHANNEL = 252

-- enum tuya_protocol
pattern TUYA_PROTO_V31 :: Int
pattern TUYA_PROTO_V31 = 0
pattern TUYA_PROTO_V33 :: Int
pattern TUYA_PROTO_V33 = 1
pattern TUYA_PROTO_V34 :: Int
pattern TUYA_PROTO_V34 = 2
pattern TUYA_PROTO_V35 :: Int
pattern TUYA_PROTO_V35 = 3

-- enum tuya_session_state
pattern TUYA_SESSION_INVALID :: Int
pattern TUYA_SESSION_INVALID = 0
pattern TUYA_SESSION_STARTING :: Int
pattern TUYA_SESSION_STARTING = 1
pattern TUYA_SESSION_FINALIZING :: Int
pattern TUYA_SESSION_FINALIZING = 2
pattern TUYA_SESSION_ESTABLISHED :: Int
pattern TUYA_SESSION_ESTABLISHED = 3

-- enum tuya_socket_state
pattern TUYA_SOCK_NO_SUCH_HOST :: Int
pattern TUYA_SOCK_NO_SUCH_HOST = 0
pattern TUYA_SOCK_NO_SOCK_AVAIL :: Int
pattern TUYA_SOCK_NO_SOCK_AVAIL = 1
pattern TUYA_SOCK_FAILED :: Int
pattern TUYA_SOCK_FAILED = 2
pattern TUYA_SOCK_DISCONNECTED :: Int
pattern TUYA_SOCK_DISCONNECTED = 3
pattern TUYA_SOCK_CONNECTING :: Int
pattern TUYA_SOCK_CONNECTING = 4
pattern TUYA_SOCK_CONNECTED :: Int
pattern TUYA_SOCK_CONNECTED = 5
pattern TUYA_SOCK_READY :: Int
pattern TUYA_SOCK_READY = 6
pattern TUYA_SOCK_RECEIVING :: Int
pattern TUYA_SOCK_RECEIVING = 7

pattern TUYA_DEFAULT_PORT :: Int
pattern TUYA_DEFAULT_PORT = 6668

pattern TUYA_DEFAULT_RETRY_LIMIT :: Int
pattern TUYA_DEFAULT_RETRY_LIMIT = 5

pattern TUYA_DEFAULT_RETRY_DELAY_MS :: Int
pattern TUYA_DEFAULT_RETRY_DELAY_MS = 100

pattern TUYA_DEFAULT_TIMEOUT_MS :: Int
pattern TUYA_DEFAULT_TIMEOUT_MS = 1000

-- enum tuya_value_type
pattern TUYA_VAL_NONE :: Int
pattern TUYA_VAL_NONE = 0
pattern TUYA_VAL_BOOL :: Int
pattern TUYA_VAL_BOOL = 1
pattern TUYA_VAL_INT :: Int
pattern TUYA_VAL_INT = 2
pattern TUYA_VAL_STR :: Int
pattern TUYA_VAL_STR = 3
pattern TUYA_VAL_JSON :: Int
pattern TUYA_VAL_JSON = 4
pattern TUYA_VAL_NUMBER :: Int
pattern TUYA_VAL_NUMBER = 5

pattern TUYA_MAX_FRAME :: Int
pattern TUYA_MAX_FRAME = 4096

-- enum tuya_report_state
pattern TUYA_REPORT_UNASKED :: Int
pattern TUYA_REPORT_UNASKED = 0
pattern TUYA_REPORT_DECLINED :: Int
pattern TUYA_REPORT_DECLINED = 1
pattern TUYA_REPORT_ACCEPTED :: Int
pattern TUYA_REPORT_ACCEPTED = 2
pattern TUYA_REPORT_SENT :: Int
pattern TUYA_REPORT_SENT = 3

-- ---- Version ----

-- | the library's version, "0.2.0"
foreign import ccall "tuya_version" c_tuya_version :: IO CString
tuya_version :: IO String
tuya_version =
  do
    rv <- c_tuya_version
    sv <- peekStr rv
    return sv

-- | the ABI generation, raised only when a symbol changes meaning or goes
foreign import ccall "tuya_abi_version" c_tuya_abi_version :: IO CInt
tuya_abi_version :: IO Int
tuya_abi_version =
  do
    rv <- c_tuya_abi_version
    return (fromIntegral rv)

-- ---- Status codes ----

-- | the words for a status code
foreign import ccall "tuya_errstr" c_tuya_errstr :: CInt -> IO CString
tuya_errstr :: Int -> IO String
tuya_errstr err =
  do
    rv <- c_tuya_errstr (fromIntegral err)
    sv <- peekStr rv
    return sv

-- ---- Rules ----

-- ---- Tuya command types ----

-- ---- Protocol versions ----

-- ---- Session state ----

-- ---- Socket state ----

-- ---- Opaque device handle ----

-- ---- Constants ----

-- ---- Protocol names ----

-- | a protocol version from its name, "3.1" to "3.5"
foreign import ccall "tuya_protocol_parse" c_tuya_protocol_parse :: CString -> (Ptr CInt) -> IO CInt
tuya_protocol_parse :: String -> IO (Int, Int)
tuya_protocol_parse s =
  withStr s $ \c_s ->
  alloca $ \c_out ->
  do
    poke c_out 0
    rv <- c_tuya_protocol_parse c_s c_out
    o_out <- fromIntegral <$> peek c_out
    return ((fromIntegral rv), o_out)

-- | the name of a protocol version, "3.3", into *out
foreign import ccall "tuya_protocol_name" c_tuya_protocol_name :: CInt -> (Ptr CString) -> IO CInt
tuya_protocol_name :: Int -> IO (Int, String)
tuya_protocol_name p =
  alloca $ \c_out ->
  do
    poke c_out nullPtr
    rv <- c_tuya_protocol_name (fromIntegral p) c_out
    o_out <- peek c_out >>= peekStr
    return ((fromIntegral rv), o_out)

-- ---- Handles ----

-- | a new handle, not connected, into *out
foreign import ccall "tuya_new" c_tuya_new :: (Ptr (Ptr Device)) -> CString -> IO CInt
tuya_new :: String -> IO (Int, (Ptr Device))
tuya_new version =
  alloca $ \c_out ->
  withStr version $ \c_version ->
  do
    poke c_out nullPtr
    rv <- c_tuya_new c_out c_version
    o_out <- peek c_out
    return ((fromIntegral rv), o_out)

-- | a new handle into *out, its credentials set, connected and negotiated
foreign import ccall "tuya_open" c_tuya_open :: (Ptr (Ptr Device)) -> CString -> CString -> CString -> CString -> IO CInt
tuya_open :: String -> String -> String -> String -> IO (Int, (Ptr Device))
tuya_open device_id host local_key version =
  alloca $ \c_out ->
  withStr device_id $ \c_device_id ->
  withStr host $ \c_host ->
  withStr local_key $ \c_local_key ->
  withStr version $ \c_version ->
  do
    poke c_out nullPtr
    rv <- c_tuya_open c_out c_device_id c_host c_local_key c_version
    o_out <- peek c_out
    return ((fromIntegral rv), o_out)

-- | disconnect and free a handle
foreign import ccall "tuya_free" c_tuya_free :: (Ptr Device) -> IO ()
tuya_free :: (Ptr Device) -> IO ()
tuya_free dev =
  do
    rv <- c_tuya_free dev
    return rv

-- | change the protocol of a handle that is not connected
foreign import ccall "tuya_set_protocol" c_tuya_set_protocol :: (Ptr Device) -> CString -> IO CInt
tuya_set_protocol :: (Ptr Device) -> String -> IO Int
tuya_set_protocol dev version =
  withStr version $ \c_version ->
  do
    rv <- c_tuya_set_protocol dev c_version
    return (fromIntegral rv)

-- | set a handle's protocol and device22 from what is known of the product
foreign import ccall "tuya_overlay_apply" c_tuya_overlay_apply :: (Ptr Device) -> CString -> CString -> IO CInt
tuya_overlay_apply :: (Ptr Device) -> String -> String -> IO Int
tuya_overlay_apply dev product_id config_stem =
  withStr product_id $ \c_product_id ->
  withStr config_stem $ \c_config_stem ->
  do
    rv <- c_tuya_overlay_apply dev c_product_id c_config_stem
    return (fromIntegral rv)

-- | set the device id and local key
foreign import ccall "tuya_set_credentials" c_tuya_set_credentials :: (Ptr Device) -> CString -> CString -> IO CInt
tuya_set_credentials :: (Ptr Device) -> String -> String -> IO Int
tuya_set_credentials dev device_id local_key =
  withStr device_id $ \c_device_id ->
  withStr local_key $ \c_local_key ->
  do
    rv <- c_tuya_set_credentials dev c_device_id c_local_key
    return (fromIntegral rv)

-- | the device id, into *out
foreign import ccall "tuya_device_id" c_tuya_device_id :: (Ptr Device) -> (Ptr CString) -> IO CInt
tuya_device_id :: (Ptr Device) -> IO (Int, String)
tuya_device_id dev =
  alloca $ \c_out ->
  do
    poke c_out nullPtr
    rv <- c_tuya_device_id dev c_out
    o_out <- peek c_out >>= peekStr
    return ((fromIntegral rv), o_out)

-- | the local key, into *out
foreign import ccall "tuya_local_key" c_tuya_local_key :: (Ptr Device) -> (Ptr CString) -> IO CInt
tuya_local_key :: (Ptr Device) -> IO (Int, String)
tuya_local_key dev =
  alloca $ \c_out ->
  do
    poke c_out nullPtr
    rv <- c_tuya_local_key dev c_out
    o_out <- peek c_out >>= peekStr
    return ((fromIntegral rv), o_out)

-- | the host it connects to, into *out
foreign import ccall "tuya_host" c_tuya_host :: (Ptr Device) -> (Ptr CString) -> IO CInt
tuya_host :: (Ptr Device) -> IO (Int, String)
tuya_host dev =
  alloca $ \c_out ->
  do
    poke c_out nullPtr
    rv <- c_tuya_host dev c_out
    o_out <- peek c_out >>= peekStr
    return ((fromIntegral rv), o_out)

-- | the protocol version
foreign import ccall "tuya_protocol" c_tuya_protocol :: (Ptr Device) -> IO CInt
tuya_protocol :: (Ptr Device) -> IO Int
tuya_protocol dev =
  do
    rv <- c_tuya_protocol dev
    return (fromIntegral rv)

-- | the state of the session
foreign import ccall "tuya_session" c_tuya_session :: (Ptr Device) -> IO CInt
tuya_session :: (Ptr Device) -> IO Int
tuya_session dev =
  do
    rv <- c_tuya_session dev
    return (fromIntegral rv)

-- | the state of the socket
foreign import ccall "tuya_socket" c_tuya_socket :: (Ptr Device) -> IO CInt
tuya_socket :: (Ptr Device) -> IO Int
tuya_socket dev =
  do
    rv <- c_tuya_socket dev
    return (fromIntegral rv)

-- | the status code of the handle's last failing call, TUYA_OK when it succeeded
foreign import ccall "tuya_errno" c_tuya_errno :: (Ptr Device) -> IO CInt
tuya_errno :: (Ptr Device) -> IO Int
tuya_errno dev =
  do
    rv <- c_tuya_errno dev
    return (fromIntegral rv)

-- ---- Connection ----

-- | connect to a host and port and negotiate the session
foreign import ccall "tuya_connect" c_tuya_connect :: (Ptr Device) -> CString -> CInt -> IO CInt
tuya_connect :: (Ptr Device) -> String -> Int -> IO Int
tuya_connect dev host port =
  withStr host $ \c_host ->
  do
    rv <- c_tuya_connect dev c_host (fromIntegral port)
    return (fromIntegral rv)

-- | carry on a non-blocking connect
foreign import ccall "tuya_connect_resume" c_tuya_connect_resume :: (Ptr Device) -> IO CInt
tuya_connect_resume :: (Ptr Device) -> IO Int
tuya_connect_resume dev =
  do
    rv <- c_tuya_connect_resume dev
    return (fromIntegral rv)

-- | close the connection
foreign import ccall "tuya_disconnect" c_tuya_disconnect :: (Ptr Device) -> IO ()
tuya_disconnect :: (Ptr Device) -> IO ()
tuya_disconnect dev =
  do
    rv <- c_tuya_disconnect dev
    return rv

-- | reconnect to the same host, with a status code
foreign import ccall "tuya_reconnect" c_tuya_reconnect :: (Ptr Device) -> IO CInt
tuya_reconnect :: (Ptr Device) -> IO Int
tuya_reconnect dev =
  do
    rv <- c_tuya_reconnect dev
    return (fromIntegral rv)

-- | the socket, for an event loop; -1 when not connected
foreign import ccall "tuya_fd" c_tuya_fd :: (Ptr Device) -> IO CIntPtr
tuya_fd :: (Ptr Device) -> IO Int
tuya_fd dev =
  do
    rv <- c_tuya_fd dev
    return (fromIntegral rv)

-- ---- Timing and retry ----

-- | the deadline of a round trip, in milliseconds
foreign import ccall "tuya_set_timeout" c_tuya_set_timeout :: (Ptr Device) -> CInt -> IO CInt
tuya_set_timeout :: (Ptr Device) -> Int -> IO Int
tuya_set_timeout dev ms =
  do
    rv <- c_tuya_set_timeout dev (fromIntegral ms)
    return (fromIntegral rv)

-- | how often, and how far apart, a failed exchange is retried
foreign import ccall "tuya_set_retry" c_tuya_set_retry :: (Ptr Device) -> CInt -> CInt -> IO CInt
tuya_set_retry :: (Ptr Device) -> Int -> Int -> IO Int
tuya_set_retry dev limit delay_ms =
  do
    rv <- c_tuya_set_retry dev (fromIntegral limit) (fromIntegral delay_ms)
    return (fromIntegral rv)

-- | the deadline of a round trip, in milliseconds
foreign import ccall "tuya_timeout" c_tuya_timeout :: (Ptr Device) -> IO CInt
tuya_timeout :: (Ptr Device) -> IO Int
tuya_timeout dev =
  do
    rv <- c_tuya_timeout dev
    return (fromIntegral rv)

-- | how often a failed exchange is retried
foreign import ccall "tuya_retry_limit" c_tuya_retry_limit :: (Ptr Device) -> IO CInt
tuya_retry_limit :: (Ptr Device) -> IO Int
tuya_retry_limit dev =
  do
    rv <- c_tuya_retry_limit dev
    return (fromIntegral rv)

-- | the milliseconds between retries
foreign import ccall "tuya_retry_delay" c_tuya_retry_delay :: (Ptr Device) -> IO CInt
tuya_retry_delay :: (Ptr Device) -> IO Int
tuya_retry_delay dev =
  do
    rv <- c_tuya_retry_delay dev
    return (fromIntegral rv)

-- | non-blocking mode on (1) or off (0)
foreign import ccall "tuya_set_nonblocking" c_tuya_set_nonblocking :: (Ptr Device) -> CInt -> IO CInt
tuya_set_nonblocking :: (Ptr Device) -> Int -> IO Int
tuya_set_nonblocking dev enable =
  do
    rv <- c_tuya_set_nonblocking dev (fromIntegral enable)
    return (fromIntegral rv)

-- ---- device22 ----

-- | the data points a device22 status query asks for
foreign import ccall "tuya_set_poll_dps" c_tuya_set_poll_dps :: (Ptr Device) -> (Ptr Word16) -> CInt -> IO CInt
tuya_set_poll_dps :: (Ptr Device) -> [Int] -> IO Int
tuya_set_poll_dps dev dps =
  withArrayLen (map fromIntegral dps) $ \c_n c_dps ->
  do
    rv <- c_tuya_set_poll_dps dev c_dps (fromIntegral c_n)
    return (fromIntegral rv)

-- | poll the data points named (device22 mode), or stop with NULL
foreign import ccall "tuya_set_device22" c_tuya_set_device22 :: (Ptr Device) -> CString -> IO ()
tuya_set_device22 :: (Ptr Device) -> String -> IO ()
tuya_set_device22 dev null_dps_json =
  withStr null_dps_json $ \c_null_dps_json ->
  do
    rv <- c_tuya_set_device22 dev c_null_dps_json
    return rv

-- | whether device22 mode is on
foreign import ccall "tuya_is_device22" c_tuya_is_device22 :: (Ptr Device) -> IO CBool
tuya_is_device22 :: (Ptr Device) -> IO Bool
tuya_is_device22 dev =
  do
    rv <- c_tuya_is_device22 dev
    return (toBool rv)

-- ---- Data points ----

-- | ask the device for its data points and keep them on the handle
foreign import ccall "tuya_refresh" c_tuya_refresh :: (Ptr Device) -> IO CInt
tuya_refresh :: (Ptr Device) -> IO Int
tuya_refresh dev =
  do
    rv <- c_tuya_refresh dev
    return (fromIntegral rv)

-- | a heartbeat: whether the device answers
foreign import ccall "tuya_ping" c_tuya_ping :: (Ptr Device) -> IO CInt
tuya_ping :: (Ptr Device) -> IO Int
tuya_ping dev =
  do
    rv <- c_tuya_ping dev
    return (fromIntegral rv)

-- | how many data points the handle holds
foreign import ccall "tuya_dp_count" c_tuya_dp_count :: (Ptr Device) -> IO CInt
tuya_dp_count :: (Ptr Device) -> IO Int
tuya_dp_count dev =
  do
    rv <- c_tuya_dp_count dev
    return (fromIntegral rv)

-- | the position of data point dp, or -1
foreign import ccall "tuya_dp_index" c_tuya_dp_index :: (Ptr Device) -> Word16 -> IO CInt
tuya_dp_index :: (Ptr Device) -> Int -> IO Int
tuya_dp_index dev dp =
  do
    rv <- c_tuya_dp_index dev (fromIntegral dp)
    return (fromIntegral rv)

-- | the id of the data point at position i
foreign import ccall "tuya_dp_id_at" c_tuya_dp_id_at :: (Ptr Device) -> CInt -> IO Word16
tuya_dp_id_at :: (Ptr Device) -> Int -> IO Int
tuya_dp_id_at dev i =
  do
    rv <- c_tuya_dp_id_at dev (fromIntegral i)
    return (fromIntegral rv)

-- | the kind of the value at position i, enum tuya_value_type
foreign import ccall "tuya_dp_type_at" c_tuya_dp_type_at :: (Ptr Device) -> CInt -> IO CInt
tuya_dp_type_at :: (Ptr Device) -> Int -> IO Int
tuya_dp_type_at dev i =
  do
    rv <- c_tuya_dp_type_at dev (fromIntegral i)
    return (fromIntegral rv)

-- | the value at position i, a bool or int
foreign import ccall "tuya_dp_int_at" c_tuya_dp_int_at :: (Ptr Device) -> CInt -> IO Int32
tuya_dp_int_at :: (Ptr Device) -> Int -> IO Int
tuya_dp_int_at dev i =
  do
    rv <- c_tuya_dp_int_at dev (fromIntegral i)
    return (fromIntegral rv)

-- | the value at position i as text, into *out
foreign import ccall "tuya_dp_str_at" c_tuya_dp_str_at :: (Ptr Device) -> CInt -> (Ptr CString) -> IO CInt
tuya_dp_str_at :: (Ptr Device) -> Int -> IO (Int, String)
tuya_dp_str_at dev i =
  alloca $ \c_out ->
  do
    poke c_out nullPtr
    rv <- c_tuya_dp_str_at dev (fromIntegral i) c_out
    o_out <- peek c_out >>= peekStr
    return ((fromIntegral rv), o_out)

-- | the data points as the device sent them, JSON, into *out
foreign import ccall "tuya_status_json" c_tuya_status_json :: (Ptr Device) -> (Ptr CString) -> IO CInt
tuya_status_json :: (Ptr Device) -> IO (Int, String)
tuya_status_json dev =
  alloca $ \c_out ->
  do
    poke c_out nullPtr
    rv <- c_tuya_status_json dev c_out
    o_out <- peek c_out >>= peekStr
    return ((fromIntegral rv), o_out)

-- ---- Writing data points ----

-- | open a batch of writes
foreign import ccall "tuya_write_begin" c_tuya_write_begin :: (Ptr Device) -> IO CInt
tuya_write_begin :: (Ptr Device) -> IO Int
tuya_write_begin dev =
  do
    rv <- c_tuya_write_begin dev
    return (fromIntegral rv)

-- | add a bool (0 or 1) to the batch
foreign import ccall "tuya_write_bool" c_tuya_write_bool :: (Ptr Device) -> Word16 -> CInt -> IO CInt
tuya_write_bool :: (Ptr Device) -> Int -> Int -> IO Int
tuya_write_bool dev dp value =
  do
    rv <- c_tuya_write_bool dev (fromIntegral dp) (fromIntegral value)
    return (fromIntegral rv)

-- | add an integer to the batch
foreign import ccall "tuya_write_int" c_tuya_write_int :: (Ptr Device) -> Word16 -> Int32 -> IO CInt
tuya_write_int :: (Ptr Device) -> Int -> Int -> IO Int
tuya_write_int dev dp value =
  do
    rv <- c_tuya_write_int dev (fromIntegral dp) (fromIntegral value)
    return (fromIntegral rv)

-- | add a string to the batch
foreign import ccall "tuya_write_str" c_tuya_write_str :: (Ptr Device) -> Word16 -> CString -> IO CInt
tuya_write_str :: (Ptr Device) -> Int -> String -> IO Int
tuya_write_str dev dp value =
  withStr value $ \c_value ->
  do
    rv <- c_tuya_write_str dev (fromIntegral dp) c_value
    return (fromIntegral rv)

-- | add a number, given as text, to the batch
foreign import ccall "tuya_write_number" c_tuya_write_number :: (Ptr Device) -> Word16 -> CString -> IO CInt
tuya_write_number :: (Ptr Device) -> Int -> String -> IO Int
tuya_write_number dev dp text =
  withStr text $ \c_text ->
  do
    rv <- c_tuya_write_number dev (fromIntegral dp) c_text
    return (fromIntegral rv)

-- | send the batch in one frame and keep the answer
foreign import ccall "tuya_write_commit" c_tuya_write_commit :: (Ptr Device) -> IO CInt
tuya_write_commit :: (Ptr Device) -> IO Int
tuya_write_commit dev =
  do
    rv <- c_tuya_write_commit dev
    return (fromIntegral rv)

-- | drop the batch
foreign import ccall "tuya_write_abort" c_tuya_write_abort :: (Ptr Device) -> IO ()
tuya_write_abort :: (Ptr Device) -> IO ()
tuya_write_abort dev =
  do
    rv <- c_tuya_write_abort dev
    return rv

-- | write one bool (0 or 1)
foreign import ccall "tuya_set_bool" c_tuya_set_bool :: (Ptr Device) -> Word16 -> CInt -> IO CInt
tuya_set_bool :: (Ptr Device) -> Int -> Int -> IO Int
tuya_set_bool dev dp value =
  do
    rv <- c_tuya_set_bool dev (fromIntegral dp) (fromIntegral value)
    return (fromIntegral rv)

-- | write one integer
foreign import ccall "tuya_set_int" c_tuya_set_int :: (Ptr Device) -> Word16 -> Int32 -> IO CInt
tuya_set_int :: (Ptr Device) -> Int -> Int -> IO Int
tuya_set_int dev dp value =
  do
    rv <- c_tuya_set_int dev (fromIntegral dp) (fromIntegral value)
    return (fromIntegral rv)

-- | write one string
foreign import ccall "tuya_set_str" c_tuya_set_str :: (Ptr Device) -> Word16 -> CString -> IO CInt
tuya_set_str :: (Ptr Device) -> Int -> String -> IO Int
tuya_set_str dev dp value =
  withStr value $ \c_value ->
  do
    rv <- c_tuya_set_str dev (fromIntegral dp) c_value
    return (fromIntegral rv)

-- | write one number, given as text
foreign import ccall "tuya_set_number" c_tuya_set_number :: (Ptr Device) -> Word16 -> CString -> IO CInt
tuya_set_number :: (Ptr Device) -> Int -> String -> IO Int
tuya_set_number dev dp text =
  withStr text $ \c_text ->
  do
    rv <- c_tuya_set_number dev (fromIntegral dp) c_text
    return (fromIntegral rv)

-- ---- Raw frames ----

-- | an encrypted frame for a command, into the caller's buffer
foreign import ccall "tuya_frame_build" c_tuya_frame_build :: (Ptr Device) -> CInt -> CString -> (Ptr CUChar) -> CInt -> IO CInt
tuya_frame_build :: (Ptr Device) -> Int -> String -> Int -> IO (Int, ByteString)
tuya_frame_build dev cmd payload cap =
  withStr payload $ \c_payload ->
  allocaBytes (max 1 cap) $ \c_out ->
  do
    rv <- c_tuya_frame_build dev (fromIntegral cmd) c_payload (castPtr c_out) (fromIntegral cap)
    o_out <- if rv > 0 then B.packCStringLen (castPtr c_out, fromIntegral rv) else return B.empty
    return ((fromIntegral rv), o_out)

-- | decrypt a received frame and keep its data points
foreign import ccall "tuya_frame_decode" c_tuya_frame_decode :: (Ptr Device) -> (Ptr CUChar) -> CInt -> IO CInt
tuya_frame_decode :: (Ptr Device) -> ByteString -> IO Int
tuya_frame_decode dev in_ =
  B.useAsCStringLen in_ $ \(c_in, c_len) ->
  do
    rv <- c_tuya_frame_decode dev (castPtr c_in) (fromIntegral c_len)
    return (fromIntegral rv)

-- | send bytes as they are
foreign import ccall "tuya_send" c_tuya_send :: (Ptr Device) -> (Ptr CUChar) -> CInt -> IO CInt
tuya_send :: (Ptr Device) -> ByteString -> IO Int
tuya_send dev buf =
  B.useAsCStringLen buf $ \(c_buf, c_len) ->
  do
    rv <- c_tuya_send dev (castPtr c_buf) (fromIntegral c_len)
    return (fromIntegral rv)

-- | receive what bytes there are
foreign import ccall "tuya_recv" c_tuya_recv :: (Ptr Device) -> (Ptr CUChar) -> CInt -> IO CInt
tuya_recv :: (Ptr Device) -> Int -> IO (Int, ByteString)
tuya_recv dev cap =
  allocaBytes (max 1 cap) $ \c_buf ->
  do
    rv <- c_tuya_recv dev (castPtr c_buf) (fromIntegral cap)
    o_buf <- if rv > 0 then B.packCStringLen (castPtr c_buf, fromIntegral rv) else return B.empty
    return ((fromIntegral rv), o_buf)

-- | receive one whole frame
foreign import ccall "tuya_recv_frame" c_tuya_recv_frame :: (Ptr Device) -> (Ptr CUChar) -> CInt -> CInt -> IO CInt
tuya_recv_frame :: (Ptr Device) -> Int -> Int -> IO (Int, ByteString)
tuya_recv_frame dev cap minsize =
  allocaBytes (max 1 cap) $ \c_buf ->
  do
    rv <- c_tuya_recv_frame dev (castPtr c_buf) (fromIntegral cap) (fromIntegral minsize)
    o_buf <- if rv > 0 then B.packCStringLen (castPtr c_buf, fromIntegral rv) else return B.empty
    return ((fromIntegral rv), o_buf)

-- | 1 when a receive would not wait
foreign import ccall "tuya_readable" c_tuya_readable :: (Ptr Device) -> IO CInt
tuya_readable :: (Ptr Device) -> IO Int
tuya_readable dev =
  do
    rv <- c_tuya_readable dev
    return (fromIntegral rv)

-- | 1 when a send would not wait
foreign import ccall "tuya_writable" c_tuya_writable :: (Ptr Device) -> IO CInt
tuya_writable :: (Ptr Device) -> IO Int
tuya_writable dev =
  do
    rv <- c_tuya_writable dev
    return (fromIntegral rv)

-- | a function told of every frame, for debugging
foreign import ccall "tuya_set_trace" c_tuya_set_trace :: (Ptr Device) -> (FunPtr TraceFn) -> (Ptr ()) -> IO ()
tuya_set_trace :: (Ptr Device) -> (FunPtr TraceFn) -> Ptr () -> IO ()
tuya_set_trace dev cb ctx =
  do
    rv <- c_tuya_set_trace dev cb ctx
    return rv

-- ---- The handshake, step by step ----

-- | connect to a host and port without the handshake
foreign import ccall "tuya_connect_tcp" c_tuya_connect_tcp :: (Ptr Device) -> CString -> CInt -> IO CInt
tuya_connect_tcp :: (Ptr Device) -> String -> Int -> IO Int
tuya_connect_tcp dev host port =
  withStr host $ \c_host ->
  do
    rv <- c_tuya_connect_tcp dev c_host (fromIntegral port)
    return (fromIntegral rv)

-- | send the handshake's opening frame
foreign import ccall "tuya_session_begin" c_tuya_session_begin :: (Ptr Device) -> IO CInt
tuya_session_begin :: (Ptr Device) -> IO Int
tuya_session_begin dev =
  do
    rv <- c_tuya_session_begin dev
    return (fromIntegral rv)

-- | check the device's answer and send the closing frame
foreign import ccall "tuya_session_end" c_tuya_session_end :: (Ptr Device) -> (Ptr CUChar) -> CInt -> IO CInt
tuya_session_end :: (Ptr Device) -> ByteString -> IO Int
tuya_session_end dev in_ =
  B.useAsCStringLen in_ $ \(c_in, c_len) ->
  do
    rv <- c_tuya_session_end dev (castPtr c_in) (fromIntegral c_len)
    return (fromIntegral rv)

-- ---- Configuration files ----

-- | read seatuya.conf at PATH (NULL or "": $XDG_CONFIG_HOME/seatuya/seatuya.conf), a handle into *out
foreign import ccall "tuya_conf_load" c_tuya_conf_load :: CString -> (Ptr (Ptr Conf)) -> IO CInt
tuya_conf_load :: String -> IO (Int, (Ptr Conf))
tuya_conf_load path =
  withStr path $ \c_path ->
  alloca $ \c_out ->
  do
    poke c_out nullPtr
    rv <- c_tuya_conf_load c_path c_out
    o_out <- peek c_out
    return ((fromIntegral rv), o_out)

-- | read tinytuya.json at PATH (NULL or "": tinytuya.json in the current directory), a handle into *out
foreign import ccall "tuya_conf_load_tinytuya" c_tuya_conf_load_tinytuya :: CString -> (Ptr (Ptr Conf)) -> IO CInt
tuya_conf_load_tinytuya :: String -> IO (Int, (Ptr Conf))
tuya_conf_load_tinytuya path =
  withStr path $ \c_path ->
  alloca $ \c_out ->
  do
    poke c_out nullPtr
    rv <- c_tuya_conf_load_tinytuya c_path c_out
    o_out <- peek c_out
    return ((fromIntegral rv), o_out)

-- | why the file was not read: the code, and the words into *out
foreign import ccall "tuya_conf_error" c_tuya_conf_error :: (Ptr Conf) -> (Ptr CString) -> IO CInt
tuya_conf_error :: (Ptr Conf) -> IO (Int, String)
tuya_conf_error conf =
  alloca $ \c_out ->
  do
    poke c_out nullPtr
    rv <- c_tuya_conf_error conf c_out
    o_out <- peek c_out >>= peekStr
    return ((fromIntegral rv), o_out)

-- | the value of KEY in [TABLE], into *out
foreign import ccall "tuya_conf_get" c_tuya_conf_get :: (Ptr Conf) -> CString -> CString -> (Ptr CString) -> IO CInt
tuya_conf_get :: (Ptr Conf) -> String -> String -> IO (Int, String)
tuya_conf_get conf table key =
  withStr table $ \c_table ->
  withStr key $ \c_key ->
  alloca $ \c_out ->
  do
    poke c_out nullPtr
    rv <- c_tuya_conf_get conf c_table c_key c_out
    o_out <- peek c_out >>= peekStr
    return ((fromIntegral rv), o_out)

-- | write VALUE as the string KEY in [TABLE] of the seatuya.conf at PATH (NULL or "": the usual one): the file is read and parsed, the value's bytes are replaced where the parse found them, the result is read once more to check it is the same but for that value, and it is put in place through a temporary name; comments, layout and line endings are kept
foreign import ccall "tuya_conf_set" c_tuya_conf_set :: CString -> CString -> CString -> CString -> IO CInt
tuya_conf_set :: String -> String -> String -> String -> IO Int
tuya_conf_set path table key value =
  withStr path $ \c_path ->
  withStr table $ \c_table ->
  withStr key $ \c_key ->
  withStr value $ \c_value ->
  do
    rv <- c_tuya_conf_set c_path c_table c_key c_value
    return (fromIntegral rv)

-- | free the handle
foreign import ccall "tuya_conf_free" c_tuya_conf_free :: (Ptr Conf) -> IO ()
tuya_conf_free :: (Ptr Conf) -> IO ()
tuya_conf_free conf =
  do
    rv <- c_tuya_conf_free conf
    return rv

-- ---- Models and entities ----

-- | how many models there are
foreign import ccall "tuya_model_count" c_tuya_model_count :: IO CInt
tuya_model_count :: IO Int
tuya_model_count =
  do
    rv <- c_tuya_model_count
    return (fromIntegral rv)

-- | the stem of the Ith model (0 up, in the order of the stems), into *out
foreign import ccall "tuya_model_at" c_tuya_model_at :: CInt -> (Ptr CString) -> IO CInt
tuya_model_at :: Int -> IO (Int, String)
tuya_model_at i =
  alloca $ \c_out ->
  do
    poke c_out nullPtr
    rv <- c_tuya_model_at (fromIntegral i) c_out
    o_out <- peek c_out >>= peekStr
    return ((fromIntegral rv), o_out)

-- | the stem of the Ith model that lists the product id (run-time models first), into *out
foreign import ccall "tuya_model_for_product" c_tuya_model_for_product :: CString -> CInt -> (Ptr CString) -> IO CInt
tuya_model_for_product :: String -> Int -> IO (Int, String)
tuya_model_for_product product_id i =
  withStr product_id $ \c_product_id ->
  alloca $ \c_out ->
  do
    poke c_out nullPtr
    rv <- c_tuya_model_for_product c_product_id (fromIntegral i) c_out
    o_out <- peek c_out >>= peekStr
    return ((fromIntegral rv), o_out)

-- | a fact about the model of STEM, into *out
foreign import ccall "tuya_model_info" c_tuya_model_info :: CString -> CString -> (Ptr CString) -> IO CInt
tuya_model_info :: String -> String -> IO (Int, String)
tuya_model_info stem key =
  withStr stem $ \c_stem ->
  withStr key $ \c_key ->
  alloca $ \c_out ->
  do
    poke c_out nullPtr
    rv <- c_tuya_model_info c_stem c_key c_out
    o_out <- peek c_out >>= peekStr
    return ((fromIntegral rv), o_out)

-- | load the models of a .device file, or of every one in a directory, over those held: how many
foreign import ccall "tuya_model_load" c_tuya_model_load :: CString -> IO CInt
tuya_model_load :: String -> IO Int
tuya_model_load path =
  withStr path $ \c_path ->
  do
    rv <- c_tuya_model_load c_path
    return (fromIntegral rv)

-- | what went wrong last in tuya_model_load (FILE:LINE:COL: why), into *out
foreign import ccall "tuya_model_error" c_tuya_model_error :: (Ptr CString) -> IO CInt
tuya_model_error :: IO (Int, String)
tuya_model_error =
  alloca $ \c_out ->
  do
    poke c_out nullPtr
    rv <- c_tuya_model_error c_out
    o_out <- peek c_out >>= peekStr
    return ((fromIntegral rv), o_out)

-- | set a device's model, by stem or product id
foreign import ccall "tuya_set_model" c_tuya_set_model :: (Ptr Device) -> CString -> IO CInt
tuya_set_model :: (Ptr Device) -> String -> IO Int
tuya_set_model dev stem_or_product =
  withStr stem_or_product $ \c_stem_or_product ->
  do
    rv <- c_tuya_set_model dev c_stem_or_product
    return (fromIntegral rv)

-- | the stem of the model a product id would get on this device, into *out
foreign import ccall "tuya_match_model" c_tuya_match_model :: (Ptr Device) -> CString -> (Ptr CString) -> IO CInt
tuya_match_model :: (Ptr Device) -> String -> IO (Int, String)
tuya_match_model dev product_id =
  withStr product_id $ \c_product_id ->
  alloca $ \c_out ->
  do
    poke c_out nullPtr
    rv <- c_tuya_match_model dev c_product_id c_out
    o_out <- peek c_out >>= peekStr
    return ((fromIntegral rv), o_out)

-- | the stem of a device's model, into *out
foreign import ccall "tuya_device_model" c_tuya_device_model :: (Ptr Device) -> (Ptr CString) -> IO CInt
tuya_device_model :: (Ptr Device) -> IO (Int, String)
tuya_device_model dev =
  alloca $ \c_out ->
  do
    poke c_out nullPtr
    rv <- c_tuya_device_model dev c_out
    o_out <- peek c_out >>= peekStr
    return ((fromIntegral rv), o_out)

-- | how many entities a device's model has
foreign import ccall "tuya_entity_count" c_tuya_entity_count :: (Ptr Device) -> IO CInt
tuya_entity_count :: (Ptr Device) -> IO Int
tuya_entity_count dev =
  do
    rv <- c_tuya_entity_count dev
    return (fromIntegral rv)

-- | the key of the Ith entity, into *out
foreign import ccall "tuya_entity_at" c_tuya_entity_at :: (Ptr Device) -> CInt -> (Ptr CString) -> IO CInt
tuya_entity_at :: (Ptr Device) -> Int -> IO (Int, String)
tuya_entity_at dev i =
  alloca $ \c_out ->
  do
    poke c_out nullPtr
    rv <- c_tuya_entity_at dev (fromIntegral i) c_out
    o_out <- peek c_out >>= peekStr
    return ((fromIntegral rv), o_out)

-- | a fact about an entity, into *out
foreign import ccall "tuya_entity_info" c_tuya_entity_info :: (Ptr Device) -> CString -> CString -> (Ptr CString) -> IO CInt
tuya_entity_info :: (Ptr Device) -> String -> String -> IO (Int, String)
tuya_entity_info dev ent key =
  withStr ent $ \c_ent ->
  withStr key $ \c_key ->
  alloca $ \c_out ->
  do
    poke c_out nullPtr
    rv <- c_tuya_entity_info dev c_ent c_key c_out
    o_out <- peek c_out >>= peekStr
    return ((fromIntegral rv), o_out)

-- | how many properties an entity has
foreign import ccall "tuya_prop_count" c_tuya_prop_count :: (Ptr Device) -> CString -> IO CInt
tuya_prop_count :: (Ptr Device) -> String -> IO Int
tuya_prop_count dev ent =
  withStr ent $ \c_ent ->
  do
    rv <- c_tuya_prop_count dev c_ent
    return (fromIntegral rv)

-- | the name of the Ith property of an entity, into *out
foreign import ccall "tuya_prop_at" c_tuya_prop_at :: (Ptr Device) -> CString -> CInt -> (Ptr CString) -> IO CInt
tuya_prop_at :: (Ptr Device) -> String -> Int -> IO (Int, String)
tuya_prop_at dev ent i =
  withStr ent $ \c_ent ->
  alloca $ \c_out ->
  do
    poke c_out nullPtr
    rv <- c_tuya_prop_at dev c_ent (fromIntegral i) c_out
    o_out <- peek c_out >>= peekStr
    return ((fromIntegral rv), o_out)

-- | a fact about a property, into *out
foreign import ccall "tuya_prop_info" c_tuya_prop_info :: (Ptr Device) -> CString -> CString -> CString -> (Ptr CString) -> IO CInt
tuya_prop_info :: (Ptr Device) -> String -> String -> String -> IO (Int, String)
tuya_prop_info dev ent prop key =
  withStr ent $ \c_ent ->
  withStr prop $ \c_prop ->
  withStr key $ \c_key ->
  alloca $ \c_out ->
  do
    poke c_out nullPtr
    rv <- c_tuya_prop_info dev c_ent c_prop c_key c_out
    o_out <- peek c_out >>= peekStr
    return ((fromIntegral rv), o_out)

-- | the value of a property, into *out
foreign import ccall "tuya_get" c_tuya_get :: (Ptr Device) -> CString -> CString -> (Ptr CString) -> IO CInt
tuya_get :: (Ptr Device) -> String -> String -> IO (Int, String)
tuya_get dev ent prop =
  withStr ent $ \c_ent ->
  withStr prop $ \c_prop ->
  alloca $ \c_out ->
  do
    poke c_out nullPtr
    rv <- c_tuya_get dev c_ent c_prop c_out
    o_out <- peek c_out >>= peekStr
    return ((fromIntegral rv), o_out)

-- | set a property to a value, by the rules of the model
foreign import ccall "tuya_set" c_tuya_set :: (Ptr Device) -> CString -> CString -> CString -> IO CInt
tuya_set :: (Ptr Device) -> String -> String -> String -> IO Int
tuya_set dev ent prop value =
  withStr ent $ \c_ent ->
  withStr prop $ \c_prop ->
  withStr value $ \c_value ->
  do
    rv <- c_tuya_set dev c_ent c_prop c_value
    return (fromIntegral rv)

-- | the ID=JSON lines tuya_set would write, into *out; writes nothing
foreign import ccall "tuya_set_preview" c_tuya_set_preview :: (Ptr Device) -> CString -> CString -> CString -> (Ptr CString) -> IO CInt
tuya_set_preview :: (Ptr Device) -> String -> String -> String -> IO (Int, String)
tuya_set_preview dev ent prop value =
  withStr ent $ \c_ent ->
  withStr prop $ \c_prop ->
  withStr value $ \c_value ->
  alloca $ \c_out ->
  do
    poke c_out nullPtr
    rv <- c_tuya_set_preview dev c_ent c_prop c_value c_out
    o_out <- peek c_out >>= peekStr
    return ((fromIntegral rv), o_out)

-- | why the last entity call failed, into *out
foreign import ccall "tuya_entity_error" c_tuya_entity_error :: (Ptr Device) -> (Ptr CString) -> IO CInt
tuya_entity_error :: (Ptr Device) -> IO (Int, String)
tuya_entity_error dev =
  alloca $ \c_out ->
  do
    poke c_out nullPtr
    rv <- c_tuya_entity_error dev c_out
    o_out <- peek c_out >>= peekStr
    return ((fromIntegral rv), o_out)

-- | TUYA_OK when a property has a value now
foreign import ccall "tuya_prop_has_value" c_tuya_prop_has_value :: (Ptr Device) -> CString -> CString -> IO CInt
tuya_prop_has_value :: (Ptr Device) -> String -> String -> IO Int
tuya_prop_has_value dev ent prop =
  withStr ent $ \c_ent ->
  withStr prop $ \c_prop ->
  do
    rv <- c_tuya_prop_has_value dev c_ent c_prop
    return (fromIntegral rv)

-- | a property's value as an int (0 when it has none)
foreign import ccall "tuya_prop_int" c_tuya_prop_int :: (Ptr Device) -> CString -> CString -> IO Int32
tuya_prop_int :: (Ptr Device) -> String -> String -> IO Int
tuya_prop_int dev ent prop =
  withStr ent $ \c_ent ->
  withStr prop $ \c_prop ->
  do
    rv <- c_tuya_prop_int dev c_ent c_prop
    return (fromIntegral rv)

-- | a property's value as a double (0 when it has none)
foreign import ccall "tuya_prop_float" c_tuya_prop_float :: (Ptr Device) -> CString -> CString -> IO CDouble
tuya_prop_float :: (Ptr Device) -> String -> String -> IO Double
tuya_prop_float dev ent prop =
  withStr ent $ \c_ent ->
  withStr prop $ \c_prop ->
  do
    rv <- c_tuya_prop_float dev c_ent c_prop
    return (realToFrac rv)

-- | a property's value as 0 or 1 (0 when it has none)
foreign import ccall "tuya_prop_bool" c_tuya_prop_bool :: (Ptr Device) -> CString -> CString -> IO CInt
tuya_prop_bool :: (Ptr Device) -> String -> String -> IO Int
tuya_prop_bool dev ent prop =
  withStr ent $ \c_ent ->
  withStr prop $ \c_prop ->
  do
    rv <- c_tuya_prop_bool dev c_ent c_prop
    return (fromIntegral rv)

-- | set a property to an int, by the rules of the model
foreign import ccall "tuya_prop_set_int" c_tuya_prop_set_int :: (Ptr Device) -> CString -> CString -> Int32 -> IO CInt
tuya_prop_set_int :: (Ptr Device) -> String -> String -> Int -> IO Int
tuya_prop_set_int dev ent prop value =
  withStr ent $ \c_ent ->
  withStr prop $ \c_prop ->
  do
    rv <- c_tuya_prop_set_int dev c_ent c_prop (fromIntegral value)
    return (fromIntegral rv)

-- | set a property to a double, by the rules of the model
foreign import ccall "tuya_prop_set_float" c_tuya_prop_set_float :: (Ptr Device) -> CString -> CString -> CDouble -> IO CInt
tuya_prop_set_float :: (Ptr Device) -> String -> String -> Double -> IO Int
tuya_prop_set_float dev ent prop value =
  withStr ent $ \c_ent ->
  withStr prop $ \c_prop ->
  do
    rv <- c_tuya_prop_set_float dev c_ent c_prop (realToFrac value)
    return (fromIntegral rv)

-- | set a property to 0 or 1, by the rules of the model
foreign import ccall "tuya_prop_set_bool" c_tuya_prop_set_bool :: (Ptr Device) -> CString -> CString -> CInt -> IO CInt
tuya_prop_set_bool :: (Ptr Device) -> String -> String -> Int -> IO Int
tuya_prop_set_bool dev ent prop value =
  withStr ent $ \c_ent ->
  withStr prop $ \c_prop ->
  do
    rv <- c_tuya_prop_set_bool dev c_ent c_prop (fromIntegral value)
    return (fromIntegral rv)

-- ---- Device classes ----

-- | an object for a device that has a model, a handle into *out (TUYA_ERR_STATE when it has none)
foreign import ccall "tuya_obj_open" c_tuya_obj_open :: (Ptr Device) -> (Ptr (Ptr Obj)) -> IO CInt
tuya_obj_open :: (Ptr Device) -> IO (Int, (Ptr Obj))
tuya_obj_open dev =
  alloca $ \c_out ->
  do
    poke c_out nullPtr
    rv <- c_tuya_obj_open dev c_out
    o_out <- peek c_out
    return ((fromIntegral rv), o_out)

-- | free the handle
foreign import ccall "tuya_obj_free" c_tuya_obj_free :: (Ptr Obj) -> IO ()
tuya_obj_free :: (Ptr Obj) -> IO ()
tuya_obj_free o =
  do
    rv <- c_tuya_obj_free o
    return rv

-- | obj role dp (seatuya_class(3))
foreign import ccall "tuya_obj_role_dp" c_tuya_obj_role_dp :: (Ptr Obj) -> CString -> IO CInt
tuya_obj_role_dp :: (Ptr Obj) -> String -> IO Int
tuya_obj_role_dp o role =
  withStr role $ \c_role ->
  do
    rv <- c_tuya_obj_role_dp o c_role
    return (fromIntegral rv)

-- | obj has role (seatuya_class(3))
foreign import ccall "tuya_obj_has_role" c_tuya_obj_has_role :: (Ptr Obj) -> CString -> IO CInt
tuya_obj_has_role :: (Ptr Obj) -> String -> IO Int
tuya_obj_has_role o role =
  withStr role $ \c_role ->
  do
    rv <- c_tuya_obj_has_role o c_role
    return (fromIntegral rv)

-- | is (seatuya_class(3))
foreign import ccall "tuya_is" c_tuya_is :: (Ptr Obj) -> CString -> IO CInt
tuya_is :: (Ptr Obj) -> String -> IO Int
tuya_is o stem =
  withStr stem $ \c_stem ->
  do
    rv <- c_tuya_is o c_stem
    return (fromIntegral rv)

-- | obj get num (seatuya_class(3))
foreign import ccall "tuya_obj_get_num" c_tuya_obj_get_num :: (Ptr Obj) -> CString -> IO CDouble
tuya_obj_get_num :: (Ptr Obj) -> String -> IO Double
tuya_obj_get_num o role =
  withStr role $ \c_role ->
  do
    rv <- c_tuya_obj_get_num o c_role
    return (realToFrac rv)

-- | obj get bool (seatuya_class(3))
foreign import ccall "tuya_obj_get_bool" c_tuya_obj_get_bool :: (Ptr Obj) -> CString -> IO CInt
tuya_obj_get_bool :: (Ptr Obj) -> String -> IO Int
tuya_obj_get_bool o role =
  withStr role $ \c_role ->
  do
    rv <- c_tuya_obj_get_bool o c_role
    return (fromIntegral rv)

-- | switchable on (seatuya_class(3))
foreign import ccall "tuya_switchable_on" c_tuya_switchable_on :: (Ptr Obj) -> IO CInt
tuya_switchable_on :: (Ptr Obj) -> IO Int
tuya_switchable_on o =
  do
    rv <- c_tuya_switchable_on o
    return (fromIntegral rv)

-- | switchable off (seatuya_class(3))
foreign import ccall "tuya_switchable_off" c_tuya_switchable_off :: (Ptr Obj) -> IO CInt
tuya_switchable_off :: (Ptr Obj) -> IO Int
tuya_switchable_off o =
  do
    rv <- c_tuya_switchable_off o
    return (fromIntegral rv)

-- | switchable toggle (seatuya_class(3))
foreign import ccall "tuya_switchable_toggle" c_tuya_switchable_toggle :: (Ptr Obj) -> IO CInt
tuya_switchable_toggle :: (Ptr Obj) -> IO Int
tuya_switchable_toggle o =
  do
    rv <- c_tuya_switchable_toggle o
    return (fromIntegral rv)

-- | switchable is on (seatuya_class(3))
foreign import ccall "tuya_switchable_is_on" c_tuya_switchable_is_on :: (Ptr Obj) -> IO CInt
tuya_switchable_is_on :: (Ptr Obj) -> IO Int
tuya_switchable_is_on o =
  do
    rv <- c_tuya_switchable_is_on o
    return (fromIntegral rv)

-- | dimmable set percent (seatuya_class(3))
foreign import ccall "tuya_dimmable_set_percent" c_tuya_dimmable_set_percent :: (Ptr Obj) -> CInt -> IO CInt
tuya_dimmable_set_percent :: (Ptr Obj) -> Int -> IO Int
tuya_dimmable_set_percent o pct =
  do
    rv <- c_tuya_dimmable_set_percent o (fromIntegral pct)
    return (fromIntegral rv)

-- | dimmable get percent (seatuya_class(3))
foreign import ccall "tuya_dimmable_get_percent" c_tuya_dimmable_get_percent :: (Ptr Obj) -> IO CInt
tuya_dimmable_get_percent :: (Ptr Obj) -> IO Int
tuya_dimmable_get_percent o =
  do
    rv <- c_tuya_dimmable_get_percent o
    return (fromIntegral rv)

-- | mode set (seatuya_class(3))
foreign import ccall "tuya_mode_set" c_tuya_mode_set :: (Ptr Obj) -> CString -> CString -> IO CInt
tuya_mode_set :: (Ptr Obj) -> String -> String -> IO Int
tuya_mode_set o role mode =
  withStr role $ \c_role ->
  withStr mode $ \c_mode ->
  do
    rv <- c_tuya_mode_set o c_role c_mode
    return (fromIntegral rv)

-- | climate set temp (seatuya_class(3))
foreign import ccall "tuya_climate_set_temp" c_tuya_climate_set_temp :: (Ptr Obj) -> CDouble -> IO CInt
tuya_climate_set_temp :: (Ptr Obj) -> Double -> IO Int
tuya_climate_set_temp o celsius =
  do
    rv <- c_tuya_climate_set_temp o (realToFrac celsius)
    return (fromIntegral rv)

-- | climate get temp (seatuya_class(3))
foreign import ccall "tuya_climate_get_temp" c_tuya_climate_get_temp :: (Ptr Obj) -> IO CDouble
tuya_climate_get_temp :: (Ptr Obj) -> IO Double
tuya_climate_get_temp o =
  do
    rv <- c_tuya_climate_get_temp o
    return (realToFrac rv)

-- | climate set mode (seatuya_class(3))
foreign import ccall "tuya_climate_set_mode" c_tuya_climate_set_mode :: (Ptr Obj) -> CString -> IO CInt
tuya_climate_set_mode :: (Ptr Obj) -> String -> IO Int
tuya_climate_set_mode o mode =
  withStr mode $ \c_mode ->
  do
    rv <- c_tuya_climate_set_mode o c_mode
    return (fromIntegral rv)

-- | climate set preset (seatuya_class(3))
foreign import ccall "tuya_climate_set_preset" c_tuya_climate_set_preset :: (Ptr Obj) -> CString -> IO CInt
tuya_climate_set_preset :: (Ptr Obj) -> String -> IO Int
tuya_climate_set_preset o preset =
  withStr preset $ \c_preset ->
  do
    rv <- c_tuya_climate_set_preset o c_preset
    return (fromIntegral rv)

-- | bulb on (seatuya_class(3))
foreign import ccall "tuya_bulb_on" c_tuya_bulb_on :: (Ptr Obj) -> IO CInt
tuya_bulb_on :: (Ptr Obj) -> IO Int
tuya_bulb_on o =
  do
    rv <- c_tuya_bulb_on o
    return (fromIntegral rv)

-- | bulb off (seatuya_class(3))
foreign import ccall "tuya_bulb_off" c_tuya_bulb_off :: (Ptr Obj) -> IO CInt
tuya_bulb_off :: (Ptr Obj) -> IO Int
tuya_bulb_off o =
  do
    rv <- c_tuya_bulb_off o
    return (fromIntegral rv)

-- | bulb set brightness (seatuya_class(3))
foreign import ccall "tuya_bulb_set_brightness" c_tuya_bulb_set_brightness :: (Ptr Obj) -> CInt -> IO CInt
tuya_bulb_set_brightness :: (Ptr Obj) -> Int -> IO Int
tuya_bulb_set_brightness o pct =
  do
    rv <- c_tuya_bulb_set_brightness o (fromIntegral pct)
    return (fromIntegral rv)

-- | bulb set color temp (seatuya_class(3))
foreign import ccall "tuya_bulb_set_color_temp" c_tuya_bulb_set_color_temp :: (Ptr Obj) -> CInt -> IO CInt
tuya_bulb_set_color_temp :: (Ptr Obj) -> Int -> IO Int
tuya_bulb_set_color_temp o pct =
  do
    rv <- c_tuya_bulb_set_color_temp o (fromIntegral pct)
    return (fromIntegral rv)

-- | outlet on (seatuya_class(3))
foreign import ccall "tuya_outlet_on" c_tuya_outlet_on :: (Ptr Obj) -> IO CInt
tuya_outlet_on :: (Ptr Obj) -> IO Int
tuya_outlet_on o =
  do
    rv <- c_tuya_outlet_on o
    return (fromIntegral rv)

-- | outlet off (seatuya_class(3))
foreign import ccall "tuya_outlet_off" c_tuya_outlet_off :: (Ptr Obj) -> IO CInt
tuya_outlet_off :: (Ptr Obj) -> IO Int
tuya_outlet_off o =
  do
    rv <- c_tuya_outlet_off o
    return (fromIntegral rv)

-- | outlet power w (seatuya_class(3))
foreign import ccall "tuya_outlet_power_w" c_tuya_outlet_power_w :: (Ptr Obj) -> IO CDouble
tuya_outlet_power_w :: (Ptr Obj) -> IO Double
tuya_outlet_power_w o =
  do
    rv <- c_tuya_outlet_power_w o
    return (realToFrac rv)

-- | outlet energy kwh (seatuya_class(3))
foreign import ccall "tuya_outlet_energy_kwh" c_tuya_outlet_energy_kwh :: (Ptr Obj) -> IO CDouble
tuya_outlet_energy_kwh :: (Ptr Obj) -> IO Double
tuya_outlet_energy_kwh o =
  do
    rv <- c_tuya_outlet_energy_kwh o
    return (realToFrac rv)

-- | cover open (seatuya_class(3))
foreign import ccall "tuya_cover_open" c_tuya_cover_open :: (Ptr Obj) -> IO CInt
tuya_cover_open :: (Ptr Obj) -> IO Int
tuya_cover_open o =
  do
    rv <- c_tuya_cover_open o
    return (fromIntegral rv)

-- | cover close (seatuya_class(3))
foreign import ccall "tuya_cover_close" c_tuya_cover_close :: (Ptr Obj) -> IO CInt
tuya_cover_close :: (Ptr Obj) -> IO Int
tuya_cover_close o =
  do
    rv <- c_tuya_cover_close o
    return (fromIntegral rv)

-- | cover stop (seatuya_class(3))
foreign import ccall "tuya_cover_stop" c_tuya_cover_stop :: (Ptr Obj) -> IO CInt
tuya_cover_stop :: (Ptr Obj) -> IO Int
tuya_cover_stop o =
  do
    rv <- c_tuya_cover_stop o
    return (fromIntegral rv)

-- | cover set position (seatuya_class(3))
foreign import ccall "tuya_cover_set_position" c_tuya_cover_set_position :: (Ptr Obj) -> CInt -> IO CInt
tuya_cover_set_position :: (Ptr Obj) -> Int -> IO Int
tuya_cover_set_position o pct =
  do
    rv <- c_tuya_cover_set_position o (fromIntegral pct)
    return (fromIntegral rv)

-- | cover get position (seatuya_class(3))
foreign import ccall "tuya_cover_get_position" c_tuya_cover_get_position :: (Ptr Obj) -> IO CInt
tuya_cover_get_position :: (Ptr Obj) -> IO Int
tuya_cover_get_position o =
  do
    rv <- c_tuya_cover_get_position o
    return (fromIntegral rv)

-- | fan on (seatuya_class(3))
foreign import ccall "tuya_fan_on" c_tuya_fan_on :: (Ptr Obj) -> IO CInt
tuya_fan_on :: (Ptr Obj) -> IO Int
tuya_fan_on o =
  do
    rv <- c_tuya_fan_on o
    return (fromIntegral rv)

-- | fan off (seatuya_class(3))
foreign import ccall "tuya_fan_off" c_tuya_fan_off :: (Ptr Obj) -> IO CInt
tuya_fan_off :: (Ptr Obj) -> IO Int
tuya_fan_off o =
  do
    rv <- c_tuya_fan_off o
    return (fromIntegral rv)

-- | fan set speed (seatuya_class(3))
foreign import ccall "tuya_fan_set_speed" c_tuya_fan_set_speed :: (Ptr Obj) -> CInt -> IO CInt
tuya_fan_set_speed :: (Ptr Obj) -> Int -> IO Int
tuya_fan_set_speed o pct =
  do
    rv <- c_tuya_fan_set_speed o (fromIntegral pct)
    return (fromIntegral rv)

-- | fan set preset (seatuya_class(3))
foreign import ccall "tuya_fan_set_preset" c_tuya_fan_set_preset :: (Ptr Obj) -> CString -> IO CInt
tuya_fan_set_preset :: (Ptr Obj) -> String -> IO Int
tuya_fan_set_preset o preset =
  withStr preset $ \c_preset ->
  do
    rv <- c_tuya_fan_set_preset o c_preset
    return (fromIntegral rv)

-- | humidifier on (seatuya_class(3))
foreign import ccall "tuya_humidifier_on" c_tuya_humidifier_on :: (Ptr Obj) -> IO CInt
tuya_humidifier_on :: (Ptr Obj) -> IO Int
tuya_humidifier_on o =
  do
    rv <- c_tuya_humidifier_on o
    return (fromIntegral rv)

-- | humidifier off (seatuya_class(3))
foreign import ccall "tuya_humidifier_off" c_tuya_humidifier_off :: (Ptr Obj) -> IO CInt
tuya_humidifier_off :: (Ptr Obj) -> IO Int
tuya_humidifier_off o =
  do
    rv <- c_tuya_humidifier_off o
    return (fromIntegral rv)

-- | humidifier set target (seatuya_class(3))
foreign import ccall "tuya_humidifier_set_target" c_tuya_humidifier_set_target :: (Ptr Obj) -> CInt -> IO CInt
tuya_humidifier_set_target :: (Ptr Obj) -> Int -> IO Int
tuya_humidifier_set_target o rh =
  do
    rv <- c_tuya_humidifier_set_target o (fromIntegral rh)
    return (fromIntegral rv)

-- | humidifier set mode (seatuya_class(3))
foreign import ccall "tuya_humidifier_set_mode" c_tuya_humidifier_set_mode :: (Ptr Obj) -> CString -> IO CInt
tuya_humidifier_set_mode :: (Ptr Obj) -> String -> IO Int
tuya_humidifier_set_mode o mode =
  withStr mode $ \c_mode ->
  do
    rv <- c_tuya_humidifier_set_mode o c_mode
    return (fromIntegral rv)

-- | vacuum start (seatuya_class(3))
foreign import ccall "tuya_vacuum_start" c_tuya_vacuum_start :: (Ptr Obj) -> IO CInt
tuya_vacuum_start :: (Ptr Obj) -> IO Int
tuya_vacuum_start o =
  do
    rv <- c_tuya_vacuum_start o
    return (fromIntegral rv)

-- | vacuum stop (seatuya_class(3))
foreign import ccall "tuya_vacuum_stop" c_tuya_vacuum_stop :: (Ptr Obj) -> IO CInt
tuya_vacuum_stop :: (Ptr Obj) -> IO Int
tuya_vacuum_stop o =
  do
    rv <- c_tuya_vacuum_stop o
    return (fromIntegral rv)

-- | vacuum return to base (seatuya_class(3))
foreign import ccall "tuya_vacuum_return_to_base" c_tuya_vacuum_return_to_base :: (Ptr Obj) -> IO CInt
tuya_vacuum_return_to_base :: (Ptr Obj) -> IO Int
tuya_vacuum_return_to_base o =
  do
    rv <- c_tuya_vacuum_return_to_base o
    return (fromIntegral rv)

-- | lock unlock (seatuya_class(3))
foreign import ccall "tuya_lock_unlock" c_tuya_lock_unlock :: (Ptr Obj) -> IO CInt
tuya_lock_unlock :: (Ptr Obj) -> IO Int
tuya_lock_unlock o =
  do
    rv <- c_tuya_lock_unlock o
    return (fromIntegral rv)

-- | lock is locked (seatuya_class(3))
foreign import ccall "tuya_lock_is_locked" c_tuya_lock_is_locked :: (Ptr Obj) -> IO CInt
tuya_lock_is_locked :: (Ptr Obj) -> IO Int
tuya_lock_is_locked o =
  do
    rv <- c_tuya_lock_is_locked o
    return (fromIntegral rv)

-- | water heater on (seatuya_class(3))
foreign import ccall "tuya_water_heater_on" c_tuya_water_heater_on :: (Ptr Obj) -> IO CInt
tuya_water_heater_on :: (Ptr Obj) -> IO Int
tuya_water_heater_on o =
  do
    rv <- c_tuya_water_heater_on o
    return (fromIntegral rv)

-- | water heater off (seatuya_class(3))
foreign import ccall "tuya_water_heater_off" c_tuya_water_heater_off :: (Ptr Obj) -> IO CInt
tuya_water_heater_off :: (Ptr Obj) -> IO Int
tuya_water_heater_off o =
  do
    rv <- c_tuya_water_heater_off o
    return (fromIntegral rv)

-- | water heater set temp (seatuya_class(3))
foreign import ccall "tuya_water_heater_set_temp" c_tuya_water_heater_set_temp :: (Ptr Obj) -> CDouble -> IO CInt
tuya_water_heater_set_temp :: (Ptr Obj) -> Double -> IO Int
tuya_water_heater_set_temp o celsius =
  do
    rv <- c_tuya_water_heater_set_temp o (realToFrac celsius)
    return (fromIntegral rv)

-- | water heater get temp (seatuya_class(3))
foreign import ccall "tuya_water_heater_get_temp" c_tuya_water_heater_get_temp :: (Ptr Obj) -> IO CDouble
tuya_water_heater_get_temp :: (Ptr Obj) -> IO Double
tuya_water_heater_get_temp o =
  do
    rv <- c_tuya_water_heater_get_temp o
    return (realToFrac rv)

-- | valve open (seatuya_class(3))
foreign import ccall "tuya_valve_open" c_tuya_valve_open :: (Ptr Obj) -> IO CInt
tuya_valve_open :: (Ptr Obj) -> IO Int
tuya_valve_open o =
  do
    rv <- c_tuya_valve_open o
    return (fromIntegral rv)

-- | valve close (seatuya_class(3))
foreign import ccall "tuya_valve_close" c_tuya_valve_close :: (Ptr Obj) -> IO CInt
tuya_valve_close :: (Ptr Obj) -> IO Int
tuya_valve_close o =
  do
    rv <- c_tuya_valve_close o
    return (fromIntegral rv)

-- | siren on (seatuya_class(3))
foreign import ccall "tuya_siren_on" c_tuya_siren_on :: (Ptr Obj) -> IO CInt
tuya_siren_on :: (Ptr Obj) -> IO Int
tuya_siren_on o =
  do
    rv <- c_tuya_siren_on o
    return (fromIntegral rv)

-- | siren off (seatuya_class(3))
foreign import ccall "tuya_siren_off" c_tuya_siren_off :: (Ptr Obj) -> IO CInt
tuya_siren_off :: (Ptr Obj) -> IO Int
tuya_siren_off o =
  do
    rv <- c_tuya_siren_off o
    return (fromIntegral rv)

-- | siren set volume (seatuya_class(3))
foreign import ccall "tuya_siren_set_volume" c_tuya_siren_set_volume :: (Ptr Obj) -> CInt -> IO CInt
tuya_siren_set_volume :: (Ptr Obj) -> Int -> IO Int
tuya_siren_set_volume o pct =
  do
    rv <- c_tuya_siren_set_volume o (fromIntegral pct)
    return (fromIntegral rv)

-- | siren set tone (seatuya_class(3))
foreign import ccall "tuya_siren_set_tone" c_tuya_siren_set_tone :: (Ptr Obj) -> CString -> IO CInt
tuya_siren_set_tone :: (Ptr Obj) -> String -> IO Int
tuya_siren_set_tone o tone =
  withStr tone $ \c_tone ->
  do
    rv <- c_tuya_siren_set_tone o c_tone
    return (fromIntegral rv)

-- ---- The Tuya cloud ----

-- | a client of the Tuya cloud's OpenAPI, a handle into *out
foreign import ccall "tuya_cloud_new" c_tuya_cloud_new :: CString -> CString -> CString -> (Ptr (Ptr Cloud)) -> IO CInt
tuya_cloud_new :: String -> String -> String -> IO (Int, (Ptr Cloud))
tuya_cloud_new region key secret =
  withStr region $ \c_region ->
  withStr key $ \c_key ->
  withStr secret $ \c_secret ->
  alloca $ \c_out ->
  do
    poke c_out nullPtr
    rv <- c_tuya_cloud_new c_region c_key c_secret c_out
    o_out <- peek c_out
    return ((fromIntegral rv), o_out)

-- | free the handle
foreign import ccall "tuya_cloud_free" c_tuya_cloud_free :: (Ptr Cloud) -> IO ()
tuya_cloud_free :: (Ptr Cloud) -> IO ()
tuya_cloud_free c =
  do
    rv <- c_tuya_cloud_free c
    return rv

-- | use the HTTPS transport of libseatuya_cloud
foreign import ccall "tuya_cloud_use_https" c_tuya_cloud_use_https :: (Ptr Cloud) -> IO CInt
tuya_cloud_use_https :: (Ptr Cloud) -> IO Int
tuya_cloud_use_https c =
  do
    rv <- c_tuya_cloud_use_https c
    return (fromIntegral rv)

-- | a signed call of the OpenAPI, the result as JSON into *out
foreign import ccall "tuya_cloud_call" c_tuya_cloud_call :: (Ptr Cloud) -> CString -> CString -> CString -> (Ptr CString) -> IO CInt
tuya_cloud_call :: (Ptr Cloud) -> String -> String -> String -> IO (Int, String)
tuya_cloud_call c method path body =
  withStr method $ \c_method ->
  withStr path $ \c_path ->
  withStr body $ \c_body ->
  alloca $ \c_out ->
  do
    poke c_out nullPtr
    rv <- c_tuya_cloud_call c c_method c_path c_body c_out
    o_out <- peek c_out >>= peekStr
    return ((fromIntegral rv), o_out)

-- | a fact of a device (local_key, name, ...) into *out
foreign import ccall "tuya_cloud_device_info" c_tuya_cloud_device_info :: (Ptr Cloud) -> CString -> CString -> (Ptr CString) -> IO CInt
tuya_cloud_device_info :: (Ptr Cloud) -> String -> String -> IO (Int, String)
tuya_cloud_device_info c device_id key =
  withStr device_id $ \c_device_id ->
  withStr key $ \c_key ->
  alloca $ \c_out ->
  do
    poke c_out nullPtr
    rv <- c_tuya_cloud_device_info c c_device_id c_key c_out
    o_out <- peek c_out >>= peekStr
    return ((fromIntegral rv), o_out)

-- | the devices of the account of a device: how many, or a negative code
foreign import ccall "tuya_cloud_devices" c_tuya_cloud_devices :: (Ptr Cloud) -> CString -> IO CInt
tuya_cloud_devices :: (Ptr Cloud) -> String -> IO Int
tuya_cloud_devices c device_id =
  withStr device_id $ \c_device_id ->
  do
    rv <- c_tuya_cloud_devices c c_device_id
    return (fromIntegral rv)

-- | a fact of the I-th device listed by tuya_cloud_devices into *out
foreign import ccall "tuya_cloud_device_at" c_tuya_cloud_device_at :: (Ptr Cloud) -> CInt -> CString -> (Ptr CString) -> IO CInt
tuya_cloud_device_at :: (Ptr Cloud) -> Int -> String -> IO (Int, String)
tuya_cloud_device_at c i key =
  withStr key $ \c_key ->
  alloca $ \c_out ->
  do
    poke c_out nullPtr
    rv <- c_tuya_cloud_device_at c (fromIntegral i) c_key c_out
    o_out <- peek c_out >>= peekStr
    return ((fromIntegral rv), o_out)

-- | a device's thing model, as JSON text into *out
foreign import ccall "tuya_cloud_thing_model" c_tuya_cloud_thing_model :: (Ptr Cloud) -> CString -> (Ptr CString) -> IO CInt
tuya_cloud_thing_model :: (Ptr Cloud) -> String -> IO (Int, String)
tuya_cloud_thing_model c device_id =
  withStr device_id $ \c_device_id ->
  alloca $ \c_out ->
  do
    poke c_out nullPtr
    rv <- c_tuya_cloud_thing_model c c_device_id c_out
    o_out <- peek c_out >>= peekStr
    return ((fromIntegral rv), o_out)

-- | a thing model to the text of a .device file into *out
foreign import ccall "tuya_thing2dev" c_tuya_thing2dev :: (Ptr Cloud) -> CString -> CString -> CString -> (Ptr CString) -> IO CInt
tuya_thing2dev :: (Ptr Cloud) -> String -> String -> String -> IO (Int, String)
tuya_thing2dev c model_json product_id product_name =
  withStr model_json $ \c_model_json ->
  withStr product_id $ \c_product_id ->
  withStr product_name $ \c_product_name ->
  alloca $ \c_out ->
  do
    poke c_out nullPtr
    rv <- c_tuya_thing2dev c c_model_json c_product_id c_product_name c_out
    o_out <- peek c_out >>= peekStr
    return ((fromIntegral rv), o_out)

-- | why the last call failed: the code, and the words into *out
foreign import ccall "tuya_cloud_error" c_tuya_cloud_error :: (Ptr Cloud) -> (Ptr CString) -> IO CInt
tuya_cloud_error :: (Ptr Cloud) -> IO (Int, String)
tuya_cloud_error c =
  alloca $ \c_out ->
  do
    poke c_out nullPtr
    rv <- c_tuya_cloud_error c c_out
    o_out <- peek c_out >>= peekStr
    return ((fromIntegral rv), o_out)

-- | make the report of a device product, the text of its .device into *out
foreign import ccall "tuya_report_make" c_tuya_report_make :: (Ptr Cloud) -> CString -> (Ptr CString) -> IO CInt
tuya_report_make :: (Ptr Cloud) -> String -> IO (Int, String)
tuya_report_make c device_id =
  withStr device_id $ \c_device_id ->
  alloca $ \c_out ->
  do
    poke c_out nullPtr
    rv <- c_tuya_report_make c c_device_id c_out
    o_out <- peek c_out >>= peekStr
    return ((fromIntegral rv), o_out)

-- | write the report made where tuya_model_load finds it, the path into *out
foreign import ccall "tuya_report_install" c_tuya_report_install :: (Ptr Cloud) -> (Ptr CString) -> IO CInt
tuya_report_install :: (Ptr Cloud) -> IO (Int, String)
tuya_report_install c =
  alloca $ \c_out ->
  do
    poke c_out nullPtr
    rv <- c_tuya_report_install c c_out
    o_out <- peek c_out >>= peekStr
    return ((fromIntegral rv), o_out)

-- | the state of a product: TUYA_REPORT_UNASKED to TUYA_REPORT_SENT, or a negative code
foreign import ccall "tuya_report_state" c_tuya_report_state :: (Ptr Cloud) -> CString -> IO CInt
tuya_report_state :: (Ptr Cloud) -> String -> IO Int
tuya_report_state c product_id =
  withStr product_id $ \c_product_id ->
  do
    rv <- c_tuya_report_state c c_product_id
    return (fromIntegral rv)

-- | record the user's answer (1 yes, 0 no) for the report last made
foreign import ccall "tuya_report_answer" c_tuya_report_answer :: (Ptr Cloud) -> CInt -> IO CInt
tuya_report_answer :: (Ptr Cloud) -> Int -> IO Int
tuya_report_answer c yes =
  do
    rv <- c_tuya_report_answer c (fromIntegral yes)
    return (fromIntegral rv)

-- | send the kept report of a product after a yes
foreign import ccall "tuya_report_send" c_tuya_report_send :: (Ptr Cloud) -> CString -> IO CInt
tuya_report_send :: (Ptr Cloud) -> String -> IO Int
tuya_report_send c product_id =
  withStr product_id $ \c_product_id ->
  do
    rv <- c_tuya_report_send c c_product_id
    return (fromIntegral rv)

-- | the address reports go to, https://HOST/PATH (NULL or empty: the built-in one)
foreign import ccall "tuya_report_set_url" c_tuya_report_set_url :: (Ptr Cloud) -> CString -> IO CInt
tuya_report_set_url :: (Ptr Cloud) -> String -> IO Int
tuya_report_set_url c url =
  withStr url $ \c_url ->
  do
    rv <- c_tuya_report_set_url c c_url
    return (fromIntegral rv)

-- | the address reports go to, into *out (empty when there is none)
foreign import ccall "tuya_report_url" c_tuya_report_url :: (Ptr Cloud) -> (Ptr CString) -> IO CInt
tuya_report_url :: (Ptr Cloud) -> IO (Int, String)
tuya_report_url c =
  alloca $ \c_out ->
  do
    poke c_out nullPtr
    rv <- c_tuya_report_url c c_out
    o_out <- peek c_out >>= peekStr
    return ((fromIntegral rv), o_out)
