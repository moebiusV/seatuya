{ test_pascal.pas -- the Free Pascal binding (bindings/pascal) against
  tests/fakedev: the scenario every binding's test follows.  Compiled by
  tests/bindings.sh with the binding (warnings are errors) and run with
  FAKEDEV and TMPDIR_BIND set.  Copyright (c) 2026 David Walther.  ISC
  licence: see COPYING. }
program test_pascal;

{$mode objfpc}{$H+}

uses
  SysUtils, Classes, BaseUnix, ctypes, seatuya_ffi, seatuya;

const
  Key = '0123456789abcdef';
  Dev = 'bfa1b2c3d4e5f60718293a';

var
  Failed: Integer = 0;
  Tmp: String;
  Seen: String;

procedure Check(const Name, Got, Want: String);
begin
  if Got = Want then
    WriteLn('PASS: ', Name)
  else
  begin
    WriteLn('FAIL: ', Name, ': got [', Got, '], want [', Want, ']');
    Inc(Failed);
  end;
end;

function YesNo(B: Boolean): String;
begin
  if B then Result := 'yes' else Result := 'no';
end;

{ data points as '1=false 2=-5 3=hello 4=2.5' }
function Show(const D: TDataPoints): String;
var
  I, J: Integer;
  T: TDataPoint;
  S: TDataPoints;
begin
  S := Copy(D);
  for I := 1 to High(S) do
    for J := I downto 1 do
      if S[J].Id < S[J - 1].Id then
      begin
        T := S[J]; S[J] := S[J - 1]; S[J - 1] := T;
      end;
  Result := '';
  for I := 0 to High(S) do
  begin
    if I > 0 then Result := Result + ' ';
    Result := Result + IntToStr(S[I].Id) + '=' + ValueText(S[I].Value);
  end;
end;

type
  { a running fakedev: its process and the pipe its "ready" comes on }
  TFake = record
    Pid: TPid;
    Fd: cint;
  end;

{ a fakedev, started and ready }
function Fake(const V, Log: String): TFake;
var
  Fds: TFildes;
  Args: array[0..14] of PChar;
  Strs: array[0..13] of String;
  I: Integer;
  C: Char;
begin
  Strs[0] := GetEnvironmentVariable('FAKEDEV');
  Strs[1] := '-v'; Strs[2] := V;
  Strs[3] := '-k'; Strs[4] := Key;
  Strs[5] := '-i'; Strs[6] := Dev;
  Strs[7] := '-l'; Strs[8] := Log;
  Strs[9] := '-t'; Strs[10] := '60';
  Strs[11] := '-s'; Strs[12] := '{"1":false,"2":-5,"3":"hello","4":2.5}';
  Strs[13] := '';
  for I := 0 to 12 do
    Args[I] := PChar(Strs[I]);
  Args[13] := nil;
  Args[14] := nil;
  if fpPipe(Fds) <> 0 then
    Halt(2);
  Result.Pid := fpFork;
  if Result.Pid = 0 then
  begin
    fpDup2(Fds[1], 1);
    fpClose(Fds[0]);
    fpClose(Fds[1]);
    fpExecv(Args[0], @Args[0]);
    fpExit(127);
  end;
  fpClose(Fds[1]);
  Result.Fd := Fds[0];
  while (fpRead(Result.Fd, C, 1) = 1) and (C <> #10) do   { "ready" }
    ;
end;

procedure Stop(const P: TFake);
var
  St: cint;
begin
  fpKill(P.Pid, SIGTERM);
  fpWaitPid(P.Pid, St, 0);
  fpClose(P.Fd);
end;

{ the device's CONTROL lines, joined by | }
function Controls(const Log: String): String;
var
  L: TStringList;
  I, K: Integer;
begin
  Result := '';
  L := TStringList.Create;
  try
    L.LoadFromFile(Log);
    for I := 0 to L.Count - 1 do
    begin
      K := Pos(' CONTROL ', L[I]);
      if K > 0 then
      begin
        if Result <> '' then Result := Result + '|';
        Result := Result + Trim(Copy(L[I], K + 1, MaxInt));
      end;
    end;
  finally
    L.Free;
  end;
end;

{ opening Dev in V: the reason it failed }
function OpenReason(const V: String): String;
var
  D: TDevice;
begin
  Result := 'opened';
  try
    D := TDevice.Create(Dev, '127.0.0.1', Key, V, 0, 500);
    D.Free;
  except
    on E: ESeatuya do
      case E.Reason of
        rInval: Result := 'inval';
        rConnect: Result := 'connect';
      else
        Result := 'other';
      end;
  end;
end;

type
  TTracer = class
    procedure OnTrace(Sender: TDevice; Sent: Boolean; const Frame: TBytes);
  end;

procedure TTracer.OnTrace(Sender: TDevice; Sent: Boolean; const Frame: TBytes);
var
  W: String;
begin
  if Sent then W := 'out' else W := 'in';
  if Length(Frame) > 20 then W := W + ' frame';
  if Seen <> '' then Seen := Seen + ',';
  Seen := Seen + W;
end;

procedure RunProtocol(const V: String);
var
  Log: String;
  F: TFake;
  D: TDevice;
  X: TValue;
  Tr: TTracer;
  Closed: String;
begin
  Log := Tmp + '/fake-pascal-' + V + '.log';
  Check(V + ' refused', OpenReason(V), 'connect');
  F := Fake(V, Log);
  D := TDevice.Create(Dev, '127.0.0.1', Key, V);
  Tr := TTracer.Create;
  try
    Check(V + ' established', YesNo(D.Established), 'yes');
    Check(V + ' device_id', D.DeviceId, Dev);
    Check(V + ' protocol', D.Protocol, V);
    Check(V + ' refresh', Show(D.Refresh), '1=false 2=-5 3=hello 4=2.5');
    Check(V + ' get 3', ValueText(D.Get(3)), 'hello');
    Check(V + ' absent', YesNo(D.TryGet(99, X)), 'no');
    D.SetBool(1, True);
    D.Write([DataPoint(3, ValStr('world')), DataPoint(2, ValInt(450))]);
    Check(V + ' after the writes', Show(D.Refresh), '1=true 2=450 3=world 4=2.5');
    Seen := '';
    D.OnTrace := @Tr.OnTrace;
    D.Ping;
    D.OnTrace := nil;
    Check(V + ' trace: the heartbeat out, its answer in', Seen, 'out frame,in frame');
    D.SendRaw(D.FrameBuild(TUYA_CMD_DP_QUERY));
    D.FrameDecode(D.RecvFrame(30));
    Check(V + ' frames by hand', ValueText(D.Get(3)), 'world');
    Check(V + ' status_json', YesNo(Pos('"world"', D.StatusJson) > 0), 'yes');
    D.SetBool(1, False);
    D.SetInt(2, 7);
    D.Close;
    D.Close;
    Closed := 'none';
    try
      D.Ping;
    except
      on E: ESeatuya do
        if E.Reason = rState then Closed := 'state';
    end;
    Check(V + ' closed', Closed, 'state');
  finally
    Tr.Free;
    D.Free;
  end;
  Stop(F);
  Check(V + ' the device received', Controls(Log),
    'CONTROL 1=true|CONTROL 2=450 3="world"|CONTROL 1=false|CONTROL 2=7');
end;

procedure RunHandshake;
var
  F: TFake;
  H: Ptuya_device_t;
  Buf: array[0..4095] of Byte;
  N: cint;
begin
  F := Fake('3.5', Tmp + '/fake-pascal-hs.log');
  H := nil;
  Check('hs new', IntToStr(tuya_new(@H, '3.5')), '0');
  Check('hs credentials', IntToStr(tuya_set_credentials(H, Dev, Key)), '0');
  Check('hs connect_tcp', IntToStr(tuya_connect_tcp(H, '127.0.0.1', 0)), '0');
  Check('hs session_begin', IntToStr(tuya_session_begin(H)), '0');
  N := tuya_recv_frame(H, @Buf[0], SizeOf(Buf), 0);
  Check('hs answer', YesNo(N > 0), 'yes');
  if N < 0 then N := 0;
  Check('hs session_end', IntToStr(tuya_session_end(H, @Buf[0], N)), '0');
  Check('hs established', IntToStr(tuya_session(H)), IntToStr(TUYA_SESSION_ESTABLISHED));
  tuya_free(H);
  Stop(F);
end;

procedure RunConf;
var
  Conf: String;
  T: TStringList;
  F: TFake;
  D: TDevice;
  C: TConfig;
  V: String;
  R: String;
begin
  Conf := Tmp + '/seatuya-pascal.conf';
  T := TStringList.Create;
  try
    T.Add('[kitchen]');
    T.Add('device_id = "' + Dev + '"');
    T.Add('local_key = "' + Key + '"');
    T.Add('ip = "127.0.0.1"');
    T.Add('version = "3.3"');
    T.SaveToFile(Conf);
  finally
    T.Free;
  end;
  F := Fake('3.3', Tmp + '/fake-pascal-conf.log');
  D := TDevice.FromConfig('kitchen', Conf);
  try
    Check('conf: from_config', ValueText(D.Refresh[2].Value), 'hello');
  finally
    D.Free;
  end;
  Stop(F);
  C := TConfig.Create(Conf);
  Check('conf: get', C.Get('kitchen', 'version'), '3.3');
  Check('conf: absent key', YesNo(C.TryGet('kitchen', 'nothing', V)), 'no');
  C.Close;
  C.Close;
  Check('conf: closed', YesNo(C.TryGet('kitchen', 'version', V)), 'no');
  C.Free;
  R := 'loaded';
  try
    C := TConfig.Create(Tmp + '/absent.conf');
    C.Free;
  except
    on EConfigError do R := 'raised';
  end;
  Check('conf: absent file', R, 'raised');
end;

begin
  Tmp := GetEnvironmentVariable('TMPDIR_BIND');
  if Tmp = '' then Tmp := '.';
  Check('version', SeatuyaVersion, '0.2.0');
  Check('enum', IntToStr(TUYA_ERR_TIMEOUT) + IntToStr(TUYA_PROTO_V35), '-63');
  Check('errstr', ErrStr(TUYA_ERR_TIMEOUT), 'timed out');
  Check('a bad version', OpenReason('9.9'), 'inval');
  RunProtocol('3.3');
  RunProtocol('3.5');
  RunHandshake;
  RunConf;
  WriteLn(Failed, ' failed');
  if Failed > 0 then Halt(1);
end.
