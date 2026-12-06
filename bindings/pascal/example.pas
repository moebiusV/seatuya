{ example.pas -- the Free Pascal binding, read-only: the device [sousvide]
  of seatuya.conf, its data points, and nothing written.

    fpc -Mobjfpc -Fu. example.pas -Fl/usr/local/lib -k-rpath=/usr/local/lib

  Copyright (c) 2026 David Walther.  ISC licence: see COPYING. }
program example;

{$mode objfpc}{$H+}

uses
  SysUtils, seatuya;

var
  D: TDevice;
  Dps: TDataPoints;
  I: Integer;
begin
  WriteLn('seatuya ', SeatuyaVersion);
  try
    D := TDevice.FromConfig('sousvide');
    try
      WriteLn('device ', D.DeviceId, ' at ', D.Host, ', protocol ', D.Protocol);
      Dps := D.Refresh;
      for I := 0 to High(Dps) do
        WriteLn('dp ', Dps[I].Id, ' = ', ValueText(Dps[I].Value));
    finally
      D.Free;
    end;
  except
    on E: ESeatuya do
    begin
      WriteLn(ErrOutput, 'example: ', E.Message);
      Halt(1);
    end;
    on E: EConfigError do
    begin
      WriteLn(ErrOutput, 'example: ', E.Message);
      Halt(1);
    end;
  end;
end.
