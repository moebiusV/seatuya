# Haskell binding for libseatuya

GHC and libseatuya installed; nothing else, for the binding uses GHC's
own foreign function interface (`foreign import ccall`) and GHC's boot
libraries (base, bytestring, containers).  Two modules, built with the
program that uses them:

```sh
ghc -i/path/to/bindings/haskell Main.hs -lseatuya
```

- **`Seatuya.FFI`, the raw layer** (`Seatuya/FFI.hs`): every call of the
  C library.  `c_tuya_new` is the C function as it is, with C types;
  `tuya_new` is its wrapper in `IO`, which takes Haskell's.  Every
  constant and every member of an enum is a pattern synonym of type `Int`
  (`TUYA_PROTO_V35`), so it can be matched in a `case`; handles are `Ptr`s
  to empty data types (`Ptr Device`, `Ptr Conf`).  It is made by
  `tools/genapi` from `api/seatuya.api` (`make api`), and `make check`
  fails when it differs from what the description makes.  In the
  wrappers an out argument is returned after the result, in a tuple; a
  buffer the call fills is given by its size and returned as a
  `ByteString`; bytes are a `ByteString`, an array a list.  A string
  argument is a `String` (UTF-8), `""` passed as NULL; a string result is
  copied, and is a `Maybe String` where the call may return NULL.  A
  callback is a `FunPtr` made with `mkTraceFn` and freed by its maker with
  `freeHaskellFunPtr` once nothing calls it.
- **`Seatuya`, the idiomatic layer** (`Seatuya.hs`, by hand): `Device`
  and `Config`, freed by `close` (or `withDevice`) and `closeConfig`, or
  by the GC; `Value` (a data point's value, by kind) in a `Map Int Value`;
  the exception `SeatuyaError`.  `trace` makes and frees its `FunPtr`s
  itself.

## Usage

```haskell
import qualified Data.Map.Strict as Map
import Seatuya

main :: IO ()
main = do
  withDevice (open deviceId "192.168.1.50" localKey "3.5") $ \d -> do
    ps <- refresh d                             -- fromList [(1,VBool True),(2,VInt 450) ...]
    set d 1 (VBool True)                        -- one data point
    write d (Map.fromList [(1, VBool True), (2, VInt 500)])   -- several, in one frame
  k <- fromConfig "sousvide" Nothing            -- from seatuya.conf
  close k
```

A failed call throws `SeatuyaError`; `errCode` is the `TUYA_ERR_*`
status.  `openWith defaultOptions {optTimeoutMs = Just 500}` opens with
options (port, timeout, whether to connect).  A data point that is an
object or array comes back as `VJson` holding its text.  The lower
layers stay open: `frameBuild`, `sendRaw`, `recvFrame`, `frameDecode` and
`trace` on the same device, and `withHandle d` for any call of
`Seatuya.FFI`.

`example.hs` is a read-only session: it opens the device `[sousvide]` of
seatuya.conf, prints its data points and closes it.

## Tests

`tests/bindings/test_haskell.hs`, run by `make check` when GHC is
installed: built with `-Wall -Werror`, it drives both layers against the
pretend device `tests/fakedev`, in protocols 3.3 and 3.5; `example.hs`
must compile too.
