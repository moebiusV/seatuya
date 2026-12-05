-- example.hs -- the Haskell binding, read-only: the device [sousvide] of
-- seatuya.conf, its data points, and nothing written.
--
--    ghc -i/path/to/bindings/haskell example.hs -lseatuya
--
-- Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
module Main (main) where

import Control.Exception (handle)
import Control.Monad (forM_)
import qualified Data.Map.Strict as Map
import Seatuya
import System.Exit (exitFailure)
import System.IO (hPutStrLn, stderr)

main :: IO ()
main = handle failed $ do
  version >>= putStrLn . ("seatuya " ++)
  withDevice (fromConfig "sousvide" Nothing) $ \d -> do
    i <- deviceId d
    h <- host d
    p <- protocol d
    putStrLn ("device " ++ i ++ " at " ++ h ++ ", protocol " ++ p)
    ps <- refresh d
    forM_ (Map.toAscList ps) $ \(k, v) -> putStrLn ("dp " ++ show k ++ " = " ++ valueText v)
  where
    failed :: SeatuyaError -> IO ()
    failed e = hPutStrLn stderr ("example: " ++ show e) >> exitFailure
