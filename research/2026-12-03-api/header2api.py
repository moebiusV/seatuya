#!/usr/bin/env python3
# header2api.py -- made the first api/seatuya.api from v1's include/seatuya.h
# (2026-12-03).  Run once; from then on api/seatuya.api is the source and
# the header is generated from it by tools/genapi.  Kept as research.
#     python3 header2api.py include/seatuya.h > api/seatuya.api
import re, sys

SUMMARY = {
 'tuya_version': 'the library\'s version, "0.1.0"',
 'tuya_create': 'a handle for a device, connected and its session negotiated',
 'tuya_alloc': 'a handle for a device that speaks VERSION, not connected',
 'tuya_destroy': 'disconnect and free the handle',
 'tuya_set_credentials': 'set the device id and local key',
 'tuya_get_device_id': 'the device id set',
 'tuya_get_local_key': 'the local key set',
 'tuya_get_ip': 'the address connected to',
 'tuya_connect': 'connect to the device at HOSTNAME, port 6668',
 'tuya_disconnect': 'close the connection',
 'tuya_is_connected': 'whether it is connected',
 'tuya_reconnect': 'connect again, and negotiate the session again in 3.4 and 3.5',
 'tuya_set_retry_limit': 'how many times a round trip retries',
 'tuya_set_retry_delay': 'the milliseconds between retries',
 'tuya_get_retry_limit': 'how many times a round trip retries',
 'tuya_get_retry_delay': 'the milliseconds between retries',
 'tuya_negotiate_session': 'negotiate the session key (3.4 and 3.5; nothing to do in 3.1 and 3.3)',
 'tuya_negotiate_session_start': 'send the first message of the negotiation',
 'tuya_negotiate_session_finalize': 'finish the negotiation with the device\'s answer',
 'tuya_get_protocol': 'the protocol version',
 'tuya_get_session_state': 'the state of the session',
 'tuya_get_socket_state': 'the state of the connection',
 'tuya_get_last_error': 'the last error of the connection, an errno value',
 'tuya_set_async_mode': 'make receives return at once when nothing is waiting',
 'tuya_is_socket_readable': 'whether something is waiting to be read',
 'tuya_is_socket_writable': 'whether the connection can be written',
 'tuya_set_session_ready': 'mark the session ready (async use, 3.4 and 3.5)',
 'tuya_build_message': 'a frame for CMD carrying PAYLOAD, into BUF',
 'tuya_decode_message': 'the payload of the frames in BUF',
 'tuya_generate_payload': 'the JSON payload of CMD for a device',
 'tuya_send': 'send bytes as they are',
 'tuya_receive': 'receive bytes as they come',
 'tuya_set_device22': 'poll the data points named (device22 mode), or stop with NULL',
 'tuya_is_device22': 'whether device22 mode is on',
 'tuya_set_value_bool': 'set data point DP to a boolean',
 'tuya_set_value_int': 'set data point DP to an integer',
 'tuya_set_value_string': 'set data point DP to a string',
 'tuya_set_value_float': 'set data point DP to a number',
 'tuya_turn_on': 'set the switch data point to true',
 'tuya_turn_off': 'set the switch data point to false',
 'tuya_status': 'the device\'s data points',
 'tuya_heartbeat': 'send a heartbeat',
 'tuya_free_string': 'free a string the library returned to the caller',
 'tuya_conf_load': 'read seatuya.conf at PATH',
 'tuya_conf_load_tinytuya': 'read tinytuya.json at PATH',
 'tuya_conf_error': 'why the file was not read, or NULL',
 'tuya_conf_get': 'the value of KEY in [TABLE]',
 'tuya_conf_free': 'free the handle',
}
HANDLE = {'tuya_get_device_id', 'tuya_get_local_key', 'tuya_get_ip',
          'tuya_conf_error', 'tuya_conf_get'}
NEW = {'tuya_create': 'tuya_destroy', 'tuya_alloc': 'tuya_destroy',
       'tuya_conf_load': 'tuya_conf_free', 'tuya_conf_load_tinytuya': 'tuya_conf_free'}

def q(s):
    return '"' + s.replace('\\', '\\\\').replace('"', '\\"') + '"'

src = open(sys.argv[1]).read()
body = src[src.index('extern "C" {\n#endif\n') + len('extern "C" {\n#endif\n'):
           src.index('\n#ifdef __cplusplus\n}')]
out = []
out.append('''# api/seatuya.api -- seatuya's API, the one description that
# include/seatuya.h (and, to come, every language's binding) is generated
# from by tools/genapi.  Its format is seatuya.api(5), and its grammar
# grammars/seatuya.api.hbnf.  Change the API here, then run
#     make api
# and commit this file and what it remakes together.

guard = "TUYA_H"
includes = ["stdbool.h", "stddef.h", "stdint.h"]
''')
pos, prev_blank = 0, 0
lines = body.split('\n')
i = 0
def item(kind):
    out.append('\n[[item]]\nkind = "%s"' % kind)
blank = 0
while i < len(lines):
    l = lines[i]
    if l.strip() == '':
        blank += 1; i += 1; continue
    joined = (blank == 0 and len(out) > 1)
    blank = 0
    if l.startswith('/* ----') and i + 2 < len(lines) and lines[i+2].startswith('/* ----'):
        title = lines[i+1][2:-2].strip()
        item('section'); out.append('title = ' + q(title)); i += 3; continue
    if l.startswith('/*'):
        text = []
        i += 1
        while not lines[i].startswith(' */'):
            t = lines[i]
            text.append(t[3:] if t.startswith(' * ') else t[2:])
            i += 1
        i += 1
        item('comment')
        out.append("text = '''\n" + '\n'.join(text) + "'''")
        continue
    # a declaration, to its ;
    decl = l
    while not decl.rstrip().endswith(';'):
        i += 1; decl += ' ' + lines[i].strip()
    i += 1
    decl = re.sub(r'\s+', ' ', decl.strip())
    m = re.match(r'enum \{ (\w+) = (\d+) \};$', decl)
    if m:
        item('const'); out.append('name = %s\nvalue = %s' % (q(m[1]), m[2]))
        if joined: out.append('joined = true')
        continue
    m = re.match(r'typedef struct (\w+) (\w+);$', decl)
    if m:
        item('typedef'); out.append('struct = %s\nname = %s' % (q(m[1]), q(m[2])))
        if joined: out.append('joined = true')
        continue
    m = re.match(r'enum (\w+) \{ (.*) \};$', decl)
    if m:
        item('enum'); out.append('name = ' + q(m[1]))
        vals = []
        for v in [x.strip() for x in m[2].split(',')]:
            mm = re.match(r'(\w+)(?: = (\d+))?$', v)
            vals.append('  { name = %s%s },' % (q(mm[1]), ', value = ' + mm[2] if mm[2] else ''))
        out.append('values = [\n' + '\n'.join(vals) + '\n]')
        continue
    m = re.match(r'(.*?)\b(tuya_\w+)\((.*)\);$', decl)
    assert m, decl
    ret, name, args = m[1].strip(), m[2], m[3]
    item('call'); out.append('name = ' + q(name))
    out.append('returns = ' + q(ret))
    if ret == 'void': res = 'none'
    elif name == 'tuya_version': res = 'static'
    elif name in HANDLE: res = 'handle'
    elif name in NEW: res = 'new'
    elif ret == 'char *': res = 'caller'
    else: res = 'value'
    out.append('result = ' + q(res))
    if res == 'new': out.append('free = ' + q(NEW[name]))
    if res in ('handle', 'new', 'caller'): out.append('null = true')
    out.append('since = "0.1.0"')
    out.append('summary = ' + q(SUMMARY[name]))
    if args == 'void':
        out.append('args = []')
    else:
        al = []
        for a in [x.strip() for x in args.split(',')]:
            mm = re.match(r'(.*?)(\w+)$', a)
            al.append('  { type = %s, name = %s },' % (q(mm[1].strip()), q(mm[2])))
        out.append('args = [\n' + '\n'.join(al) + '\n]')
    if joined: out.append('joined = true')
print('\n'.join(out))
