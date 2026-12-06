{ seatuya.pas -- the idiomatic layer of seatuya's Free Pascal binding: the
  unit seatuya, over the generated raw layer seatuya_ffi.

    uses seatuya;
    var D: TDevice;
    begin
      D := TDevice.Create(DeviceId, '192.168.1.50', LocalKey, '3.5');
      try
        Dps := D.Refresh;                     // TDataPoints: Id and Value
        D.SetBool(1, True);                   // one data point
        D.Write([DataPoint(1, ValBool(True)), DataPoint(2, ValInt(500))]);
      finally
        D.Free;
      end;
      D := TDevice.FromConfig('sousvide');    // from seatuya.conf

  A failed call raises ESeatuya, whose Reason is a TReason (rTimeout,
  rConnect, rState ...) and Code the TUYA_ERR_* status.  A value is a
  TValue: its Kind says which of B, I, F and S holds it (an object or
  array comes as vkJson, its text in S).  A device is freed by Free or
  Close, and the trace is an event, OnTrace.  The raw layer stays open:
  D.Handle for any call of seatuya_ffi.

  Copyright (c) 2026 David Walther.  ISC licence: see COPYING. }
unit seatuya;

{$mode objfpc}{$H+}

interface

uses
  SysUtils, ctypes, seatuya_ffi;

type
  { the TUYA_ERR_* statuses }
  TReason = (rUnknown, rInval, rNoMem, rState, rResolve, rConnect, rTimeout, rIo, rProtocol,
    rCrypto, rSession, rDevice, rNoSpace, rAgain);

  { a failed call }
  ESeatuya = class(Exception)
  private
    FCode: Integer;
  public
    constructor Create(ACode: Integer; const What: String = '');
    { the TUYA_ERR_* status }
    property Code: Integer read FCode;
    { the status as a reason; rUnknown for none that is known }
    function Reason: TReason;
  end;

  { a configuration file that cannot be read }
  EConfigError = class(Exception);

  TValueKind = (vkBool, vkInt, vkFloat, vkString, vkJson);

  { a data point's value: B, I, F or S, as Kind says }
  TValue = record
    Kind: TValueKind;
    B: Boolean;
    I: LongInt;
    F: Double;
    S: String;
  end;

  TDataPoint = record
    Id: Integer;
    Value: TValue;
  end;

  TDataPoints = array of TDataPoint;

  TDevice = class;

  { called for every frame sent or received; an exception in it goes no further }
  TTraceEvent = procedure(Sender: TDevice; Sent: Boolean; const Frame: TBytes) of object;

  { one device }
  TDevice = class
  private
    FH: Ptuya_device_t;
    FOnTrace: TTraceEvent;
    function GetH: Ptuya_device_t;
    procedure Setup(const DeviceId, Host, LocalKey, Version: String; Port, TimeoutMs: Integer;
      Connect: Boolean);
    procedure SetOnTrace(AValue: TTraceEvent);
    function GetDeviceId: String;
    function GetHost: String;
    function GetProtocol: String;
    function GetSession: Integer;
    function GetConnected: Boolean;
    function GetEstablished: Boolean;
    function GetStatusJson: String;
  public
    { a device, connected to Host (Port 0: the protocol's) in protocol Version,
      unless Connect is False; TimeoutMs -1 keeps the library's }
    constructor Create(const DeviceId, Host, LocalKey: String; const Version: String = '3.3';
      Port: Integer = 0; TimeoutMs: Integer = -1; Connect: Boolean = True);
    { the device [Name] of seatuya.conf at Path ('': the usual place) }
    constructor FromConfig(const Name: String; const Path: String = '');
    destructor Destroy; override;
    { frees the device; it may be called more than once }
    procedure Close;
    function Closed: Boolean;
    { the raw handle, for seatuya_ffi's calls: the layers stay open }
    property Handle: Ptuya_device_t read GetH;
    procedure Reconnect;
    procedure Disconnect;
    property DeviceId: String read GetDeviceId;
    property Host: String read GetHost;
    { the protocol's name, '3.5' }
    property Protocol: String read GetProtocol;
    { the session's state, a TUYA_SESSION_* value }
    property Session: Integer read GetSession;
    property Connected: Boolean read GetConnected;
    property Established: Boolean read GetEstablished;
    { the data points the last exchange left }
    function Dps: TDataPoints;
    { asks the device for its data points }
    function Refresh: TDataPoints;
    { one data point's value: False when the device has none }
    function TryGet(Dp: Integer; out Value: TValue): Boolean;
    { one data point's value; ESeatuya (rInval) when the device has none }
    function Get(Dp: Integer): TValue;
    { writes data points in one frame, in the order of their numbers }
    procedure Write(const Values: array of TDataPoint);
    procedure SetBool(Dp: Integer; Value: Boolean);
    procedure SetInt(Dp: Integer; Value: LongInt);
    procedure SetFloat(Dp: Integer; Value: Double);
    procedure SetStr(Dp: Integer; const Value: String);
    { sends a heartbeat and waits for its answer }
    procedure Ping;
    { the last answer as the device sent it, or '' }
    property StatusJson: String read GetStatusJson;
    { frames and bytes (the lower layers) }
    { an encrypted frame for Cmd (a TUYA_CMD_* value), with Payload ('': the command's own) }
    function FrameBuild(Cmd: Integer; const Payload: String = ''): TBytes;
    { decrypts a received frame and keeps its data points }
    procedure FrameDecode(const Frame: TBytes);
    { sends bytes as they are; how many were sent }
    function SendRaw(const Bytes: TBytes): Integer;
    { receives one whole frame, of MinSize bytes at least }
    function RecvFrame(MinSize: Integer = 0): TBytes;
    property OnTrace: TTraceEvent read FOnTrace write SetOnTrace;
  end;

  { seatuya.conf (seatuya.conf(5)), or a tinytuya.json }
  TConfig = class
  private
    FC: Ptuya_conf_t;
  public
    { the file at Path ('': the usual place); EConfigError when it cannot be read }
    constructor Create(const Path: String = ''; Tinytuya: Boolean = False);
    destructor Destroy; override;
    { Key in [Table] ('': tinytuya.json's top level): False when there is none }
    function TryGet(const Table, Key: String; out Value: String): Boolean;
    function Get(const Table, Key: String; const Default: String = ''): String;
    { frees it; it may be called more than once }
    procedure Close;
  end;

function ValBool(B: Boolean): TValue;
function ValInt(I: LongInt): TValue;
function ValFloat(F: Double): TValue;
function ValStr(const S: String): TValue;
function ValJson(const S: String): TValue;
{ a value as text: true, 450, 2.5, hello }
function ValueText(const V: TValue): String;
function DataPoint(Id: Integer; const V: TValue): TDataPoint;
{ the value of data point Id in Dps }
function FindDp(const Dps: TDataPoints; Id: Integer; out V: TValue): Boolean;

{ the library's version, '0.2.0' }
function SeatuyaVersion: String;
{ a TUYA_ERR_* status in words: 'timed out' }
function ErrStr(Code: Integer): String;

implementation

uses
  Math;

function SeatuyaVersion: String;
begin
  Result := String(tuya_version());
end;

function ErrStr(Code: Integer): String;
begin
  Result := String(tuya_errstr(Code));
end;

{ a string for C: nil for '' }
function CStr(const S: String): PChar;
begin
  if S = '' then
    Result := nil
  else
    Result := PChar(S);
end;

{ a string from C: '' for NULL }
function FromC(P: PChar): String;
begin
  if P = nil then
    Result := ''
  else
    Result := String(P);
end;

{ Rc when it is not negative; else ESeatuya }
function Check(Rc: cint; const What: String = ''): cint;
begin
  if Rc < 0 then
    raise ESeatuya.Create(Rc, What);
  Result := Rc;
end;

{ the string a getter put into P: '' when absent; any other failure raises }
function GetStr(Rc: cint; P: PChar; const What: String): String;
begin
  if Rc <> TUYA_ERR_ABSENT then
    Check(Rc, What);
  Result := FromC(P);
end;

{ F as a JSON number that reads back as the same number, a point in every
  locale; TUYA_ERR_INVAL for NaN and infinities }
function JsonNumber(F: Double): String;
var
  Fs: TFormatSettings;
  D: Integer;
  Back: Double;
begin
  if IsNan(F) or IsInfinite(F) then
    raise ESeatuya.Create(TUYA_ERR_INVAL, 'number');
  Fs := DefaultFormatSettings;
  Fs.DecimalSeparator := '.';
  for D := 15 to 17 do
  begin
    Result := FloatToStrF(F, ffGeneral, D, 0, Fs);
    if TryStrToFloat(Result, Back, Fs) and (Back = F) then
      Break;
  end;
end;

constructor ESeatuya.Create(ACode: Integer; const What: String);
begin
  FCode := ACode;
  if What = '' then
    inherited Create(ErrStr(ACode))
  else
    inherited Create(What + ': ' + ErrStr(ACode));
end;

function ESeatuya.Reason: TReason;
begin
  case FCode of
    TUYA_ERR_INVAL: Result := rInval;
    TUYA_ERR_NOMEM: Result := rNoMem;
    TUYA_ERR_STATE: Result := rState;
    TUYA_ERR_RESOLVE: Result := rResolve;
    TUYA_ERR_CONNECT: Result := rConnect;
    TUYA_ERR_TIMEOUT: Result := rTimeout;
    TUYA_ERR_IO: Result := rIo;
    TUYA_ERR_PROTOCOL: Result := rProtocol;
    TUYA_ERR_CRYPTO: Result := rCrypto;
    TUYA_ERR_SESSION: Result := rSession;
    TUYA_ERR_DEVICE: Result := rDevice;
    TUYA_ERR_NOSPACE: Result := rNoSpace;
    TUYA_ERR_AGAIN: Result := rAgain;
  else
    Result := rUnknown;
  end;
end;

function ValBool(B: Boolean): TValue;
begin
  Result := Default(TValue);
  Result.Kind := vkBool;
  Result.B := B;
end;

function ValInt(I: LongInt): TValue;
begin
  Result := Default(TValue);
  Result.Kind := vkInt;
  Result.I := I;
end;

function ValFloat(F: Double): TValue;
begin
  Result := Default(TValue);
  Result.Kind := vkFloat;
  Result.F := F;
end;

function ValStr(const S: String): TValue;
begin
  Result := Default(TValue);
  Result.Kind := vkString;
  Result.S := S;
end;

function ValJson(const S: String): TValue;
begin
  Result := Default(TValue);
  Result.Kind := vkJson;
  Result.S := S;
end;

function ValueText(const V: TValue): String;
var
  Fs: TFormatSettings;
begin
  case V.Kind of
    vkBool: if V.B then Result := 'true' else Result := 'false';
    vkInt: Result := IntToStr(V.I);
    vkFloat:
      begin
        Fs := DefaultFormatSettings;
        Fs.DecimalSeparator := '.';
        Result := FloatToStr(V.F, Fs);
      end;
  else
    Result := V.S;
  end;
end;

function DataPoint(Id: Integer; const V: TValue): TDataPoint;
begin
  Result.Id := Id;
  Result.Value := V;
end;

function FindDp(const Dps: TDataPoints; Id: Integer; out V: TValue): Boolean;
var
  I: Integer;
begin
  V := Default(TValue);
  for I := 0 to High(Dps) do
    if Dps[I].Id = Id then
    begin
      V := Dps[I].Value;
      Exit(True);
    end;
  Result := False;
end;

{ the trace's C callback: the device is its ctx; an exception goes no further }
procedure Trampoline(ctx: Pointer; tx: cint; buf: PByte; len: cint); cdecl;
var
  D: TDevice;
  F: TBytes;
begin
  D := TDevice(ctx);
  try
    F := nil;
    if (buf <> nil) and (len > 0) then
    begin
      SetLength(F, len);
      Move(buf^, F[0], len);
    end;
    if Assigned(D.FOnTrace) then
      D.FOnTrace(D, tx <> 0, F);
  except
    { an error in the trace goes no further }
  end;
end;

{ TDevice }

procedure TDevice.Setup(const DeviceId, Host, LocalKey, Version: String; Port, TimeoutMs: Integer;
  Connect: Boolean);
begin
  Check(tuya_new(@FH, PChar(Version)), 'tuya_new "' + Version + '"');
  Check(tuya_set_credentials(FH, CStr(DeviceId), CStr(LocalKey)), 'credentials');
  if TimeoutMs >= 0 then
    Check(tuya_set_timeout(FH, TimeoutMs), 'timeout');
  if Connect then
    Check(tuya_connect(FH, PChar(Host), Port), 'connect ' + Host);
end;

constructor TDevice.Create(const DeviceId, Host, LocalKey: String; const Version: String;
  Port: Integer; TimeoutMs: Integer; Connect: Boolean);
begin
  inherited Create;
  Setup(DeviceId, Host, LocalKey, Version, Port, TimeoutMs, Connect);
end;

constructor TDevice.FromConfig(const Name: String; const Path: String);
var
  C: TConfig;
  Id, Ip, Key, Ver: String;
begin
  inherited Create;
  C := TConfig.Create(Path);
  try
    Id := C.Get(Name, 'device_id');
    Ip := C.Get(Name, 'ip');
    Key := C.Get(Name, 'local_key');
    Ver := C.Get(Name, 'version', '3.3');
  finally
    C.Free;
  end;
  if (Id = '') or (Ip = '') or (Key = '') then
    raise ESeatuya.Create(TUYA_ERR_INVAL, '[' + Name + '] lacks device_id, ip or local_key');
  Setup(Id, Ip, Key, Ver, 0, -1, True);
end;

destructor TDevice.Destroy;
begin
  Close;
  inherited Destroy;
end;

procedure TDevice.Close;
begin
  if FH <> nil then
  begin
    tuya_set_trace(FH, nil, nil);
    tuya_free(FH);
    FH := nil;
  end;
  FOnTrace := nil;
end;

function TDevice.Closed: Boolean;
begin
  Result := FH = nil;
end;

function TDevice.GetH: Ptuya_device_t;
begin
  if FH = nil then
    raise ESeatuya.Create(TUYA_ERR_STATE, 'the device is closed');
  Result := FH;
end;

procedure TDevice.Reconnect;
begin
  Check(tuya_reconnect(GetH), 'reconnect');
end;

procedure TDevice.Disconnect;
begin
  tuya_disconnect(GetH);
end;

function TDevice.GetDeviceId: String;
var
  P: PChar;
begin
  Result := GetStr(tuya_device_id(GetH, @P), P, 'device_id');
end;

function TDevice.GetHost: String;
var
  P: PChar;
begin
  Result := GetStr(tuya_host(GetH, @P), P, 'host');
end;

function TDevice.GetProtocol: String;
var
  P: PChar;
begin
  Result := GetStr(tuya_protocol_name(tuya_protocol(GetH), @P), P, 'protocol');
end;

function TDevice.GetSession: Integer;
begin
  Result := tuya_session(GetH);
end;

function TDevice.GetConnected: Boolean;
begin
  Result := tuya_fd(GetH) >= 0;
end;

function TDevice.GetEstablished: Boolean;
begin
  Result := GetSession = TUYA_SESSION_ESTABLISHED;
end;

function TDevice.GetStatusJson: String;
var
  P: PChar;
begin
  Result := GetStr(tuya_status_json(GetH, @P), P, 'status');
end;

{ the value at position I, if there is one }
function ValueAt(H: Ptuya_device_t; I: Integer; out V: TValue): Boolean;
var
  S: String;
  N: LongInt;
  X: Double;
  Fs: TFormatSettings;
  P: PChar;
begin
  Result := True;
  case tuya_dp_type_at(H, I) of
    TUYA_VAL_BOOL: V := ValBool(tuya_dp_int_at(H, I) <> 0);
    TUYA_VAL_INT: V := ValInt(tuya_dp_int_at(H, I));
    TUYA_VAL_STR: V := ValStr(GetStr(tuya_dp_str_at(H, I, @P), P, 'dp'));
    TUYA_VAL_JSON: V := ValJson(GetStr(tuya_dp_str_at(H, I, @P), P, 'dp'));
    TUYA_VAL_NUMBER:
      begin
        S := GetStr(tuya_dp_str_at(H, I, @P), P, 'dp');
        Fs := DefaultFormatSettings;
        Fs.DecimalSeparator := '.';
        if TryStrToInt(S, N) then
          V := ValInt(N)
        else if TryStrToFloat(S, X, Fs) then
          V := ValFloat(X)
        else
          V := ValJson(S);
      end;
  else
    V := Default(TValue);
    Result := False;
  end;
end;

function TDevice.Dps: TDataPoints;
var
  H: Ptuya_device_t;
  I, N: Integer;
  V: TValue;
begin
  H := GetH;
  Result := nil;
  for I := 0 to tuya_dp_count(H) - 1 do
    if ValueAt(H, I, V) then
    begin
      N := Length(Result);
      SetLength(Result, N + 1);
      Result[N] := DataPoint(tuya_dp_id_at(H, I), V);
    end;
end;

function TDevice.Refresh: TDataPoints;
begin
  Check(tuya_refresh(GetH), 'refresh');
  Result := Dps;
end;

function TDevice.TryGet(Dp: Integer; out Value: TValue): Boolean;
var
  H: Ptuya_device_t;
  I: Integer;
begin
  H := GetH;
  Value := Default(TValue);
  if (Dp < 0) or (Dp > 65535) then
    Exit(False);
  I := tuya_dp_index(H, Dp);
  Result := (I >= 0) and ValueAt(H, I, Value);
end;

function TDevice.Get(Dp: Integer): TValue;
begin
  if not TryGet(Dp, Result) then
    raise ESeatuya.Create(TUYA_ERR_INVAL, 'no data point ' + IntToStr(Dp));
end;

procedure TDevice.Write(const Values: array of TDataPoint);
var
  H: Ptuya_device_t;
  Sorted: array of TDataPoint;
  I, J: Integer;
  T: TDataPoint;
  V: TValue;
  Ok: Boolean;
  Rc: cint;
begin
  H := GetH;
  SetLength(Sorted, Length(Values));
  for I := 0 to High(Values) do
    Sorted[I] := Values[I];
  for I := 1 to High(Sorted) do    { by number, as the other bindings write }
  begin
    T := Sorted[I];
    J := I - 1;
    while (J >= 0) and (Sorted[J].Id > T.Id) do
    begin
      Sorted[J + 1] := Sorted[J];
      Dec(J);
    end;
    Sorted[J + 1] := T;
  end;
  Check(tuya_write_begin(H), 'write');
  Ok := False;
  try
    for I := 0 to High(Sorted) do
    begin
      if (Sorted[I].Id < 0) or (Sorted[I].Id > 65535) then
        raise ESeatuya.Create(TUYA_ERR_INVAL, 'dp ' + IntToStr(Sorted[I].Id));
      V := Sorted[I].Value;
      case V.Kind of
        vkBool: Rc := tuya_write_bool(H, Sorted[I].Id, Ord(V.B));
        vkInt: Rc := tuya_write_int(H, Sorted[I].Id, V.I);
        vkFloat: Rc := tuya_write_number(H, Sorted[I].Id, PChar(JsonNumber(V.F)));
      else
        Rc := tuya_write_str(H, Sorted[I].Id, PChar(V.S));
      end;
      Check(Rc, 'dp ' + IntToStr(Sorted[I].Id));
    end;
    Ok := True;
  finally
    if not Ok then
      tuya_write_abort(H);
  end;
  Check(tuya_write_commit(H), 'write');
end;

procedure TDevice.SetBool(Dp: Integer; Value: Boolean);
begin
  Write([DataPoint(Dp, ValBool(Value))]);
end;

procedure TDevice.SetInt(Dp: Integer; Value: LongInt);
begin
  Write([DataPoint(Dp, ValInt(Value))]);
end;

procedure TDevice.SetFloat(Dp: Integer; Value: Double);
begin
  Write([DataPoint(Dp, ValFloat(Value))]);
end;

procedure TDevice.SetStr(Dp: Integer; const Value: String);
begin
  Write([DataPoint(Dp, ValStr(Value))]);
end;

procedure TDevice.Ping;
begin
  Check(tuya_ping(GetH), 'ping');
end;

function TDevice.FrameBuild(Cmd: Integer; const Payload: String): TBytes;
var
  N: cint;
begin
  Result := nil;
  SetLength(Result, TUYA_MAX_FRAME);
  N := Check(tuya_frame_build(GetH, Cmd, CStr(Payload), @Result[0], Length(Result)), 'frame_build');
  SetLength(Result, N);
end;

procedure TDevice.FrameDecode(const Frame: TBytes);
begin
  Check(tuya_frame_decode(GetH, PByte(Frame), Length(Frame)), 'frame_decode');
end;

function TDevice.SendRaw(const Bytes: TBytes): Integer;
begin
  Result := Check(tuya_send(GetH, PByte(Bytes), Length(Bytes)), 'send_raw');
end;

function TDevice.RecvFrame(MinSize: Integer): TBytes;
var
  N: cint;
begin
  Result := nil;
  SetLength(Result, TUYA_MAX_FRAME);
  N := Check(tuya_recv_frame(GetH, @Result[0], Length(Result), MinSize), 'recv_frame');
  SetLength(Result, N);
end;

procedure TDevice.SetOnTrace(AValue: TTraceEvent);
var
  H: Ptuya_device_t;
begin
  H := GetH;
  FOnTrace := AValue;
  if Assigned(AValue) then
    tuya_set_trace(H, @Trampoline, Self)
  else
    tuya_set_trace(H, nil, nil);
end;

{ TConfig }

constructor TConfig.Create(const Path: String; Tinytuya: Boolean);
var
  E: String;
  P: PChar;
  Rc: cint;
begin
  inherited Create;
  FC := nil;
  if Tinytuya then
    Rc := tuya_conf_load_tinytuya(CStr(Path), @FC)
  else
    Rc := tuya_conf_load(CStr(Path), @FC);
  if FC = nil then
    raise ESeatuya.Create(TUYA_ERR_NOMEM, 'the configuration');
  P := nil;
  tuya_conf_error(FC, @P);
  E := FromC(P);
  if E <> '' then
  begin
    Close;
    raise EConfigError.Create(E);
  end;
end;

destructor TConfig.Destroy;
begin
  Close;
  inherited Destroy;
end;

procedure TConfig.Close;
begin
  if FC <> nil then
    tuya_conf_free(FC);
  FC := nil;
end;

function TConfig.TryGet(const Table, Key: String; out Value: String): Boolean;
var
  P: PChar;
begin
  Value := '';
  if FC = nil then
    Exit(False);
  P := nil;
  Result := tuya_conf_get(FC, CStr(Table), PChar(Key), @P) = TUYA_OK;
  if Result then
    Value := FromC(P);
end;

function TConfig.Get(const Table, Key: String; const Default: String): String;
begin
  if not TryGet(Table, Key, Result) then
    Result := Default;
end;

end.
