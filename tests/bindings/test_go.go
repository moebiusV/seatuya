// test_go.go -- the Go binding (bindings/go) against tests/fakedev: the
// scenario every binding's test follows.  Built by tests/bindings.sh in a
// module of its own that points seatuya at bindings/go, and run with
// FAKEDEV and TMPDIR_BIND set.  Copyright (c) 2026 David Walther.  ISC
// licence: see COPYING.
package main

import (
	"bufio"
	"errors"
	"fmt"
	"os"
	"os/exec"
	"path/filepath"
	"reflect"
	"strings"

	"seatuya"
	"seatuya/raw"
)

const (
	key = "0123456789abcdef"
	dev = "bfa1b2c3d4e5f60718293a"
)

var (
	tmp    = os.Getenv("TMPDIR_BIND")
	failed int
)

func check(name string, got, want any) {
	if reflect.DeepEqual(got, want) {
		fmt.Println("PASS: " + name)
	} else {
		fmt.Printf("FAIL: %s: got %#v, want %#v\n", name, got, want)
		failed++
	}
}

func fake(version, log string) *exec.Cmd {
	c := exec.Command(os.Getenv("FAKEDEV"), "-v", version, "-k", key, "-i", dev, "-l", log, "-t", "60",
		"-s", `{"1":false,"2":-5,"3":"hello","4":2.5}`)
	out, _ := c.StdoutPipe()
	c.Stderr = os.Stderr
	if err := c.Start(); err != nil {
		panic(err)
	}
	bufio.NewReader(out).ReadString('\n') // "ready"
	return c
}

func stop(c *exec.Cmd) {
	c.Process.Kill()
	c.Wait()
}

func controls(log string) []string {
	b, _ := os.ReadFile(log)
	var r []string
	for _, l := range strings.Split(string(b), "\n") {
		if strings.Contains(l, " CONTROL ") {
			r = append(r, strings.TrimSpace(l[strings.IndexByte(l, ' ')+1:]))
		}
	}
	return r
}

func code(err error) int {
	var e *seatuya.Error
	if errors.As(err, &e) {
		return e.Code
	}
	return 0
}

func must(err error) {
	if err != nil {
		panic(err)
	}
}

func main() {
	if tmp == "" {
		tmp = "."
	}
	check("version", seatuya.Version(), "0.2.0")
	check("enum", []int{int(raw.ErrTimeout), int(raw.ProtocolV35)}, []int{-6, 3})
	_, err := seatuya.Open(dev, "127.0.0.1", key, "9.9")
	check("a bad version", code(err), raw.TUYA_ERR_INVAL)

	for _, v := range []string{"3.3", "3.5"} {
		log := filepath.Join(tmp, "fake-go-"+v+".log")
		_, err := seatuya.Open(dev, "127.0.0.1", key, v)
		check(v+" refused", code(err), raw.TUYA_ERR_CONNECT)

		f := fake(v, log)
		d, err := seatuya.Open(dev, "127.0.0.1", key, v)
		must(err)
		check(v+" established", d.IsEstablished(), true)
		check(v+" DeviceID", d.DeviceID(), dev)
		dps, err := d.Refresh()
		check(v+" refresh", dps, map[int]any{1: false, 2: -5, 3: "hello", 4: 2.5})
		got, ok := d.Get(3)
		check(v+" Get(3)", []any{got, ok}, []any{"hello", true})
		must(d.Set(1, true))
		must(d.Write(map[int]any{2: 450, 3: "world"}))
		dps, _ = d.Refresh()
		check(v+" after the writes", dps, map[int]any{1: true, 2: 450, 3: "world", 4: 2.5})
		var seen []string
		d.Trace(func(sent bool, frame []byte) { seen = append(seen, fmt.Sprint(sent, len(frame) > 20)) })
		must(d.Ping())
		d.Trace(nil)
		check(v+" trace: the heartbeat out, its answer in", seen, []string{"true true", "false true"})
		fr, err := d.FrameBuild(raw.TUYA_CMD_DP_QUERY, nil)
		must(err)
		_, err = d.SendRaw(fr)
		must(err)
		in, err := d.RecvFrame(30)
		must(err)
		must(d.FrameDecode(in))
		got, _ = d.Get(3)
		check(v+" frames by hand", got, "world")
		d.Close()
		d.Close()

		// v1's functions, on the same fake
		old, err := seatuya.Create(dev, "127.0.0.1", key, v)
		must(err)
		check(v+" v1 IsConnected", old.IsConnected(), true)
		check(v+" v1 status", strings.Contains(old.Status(), `"world"`), true)
		old.TurnOff(1)
		old.SetValue(2, 7)
		check(v+" v1 Protocol", old.Protocol() == seatuya.Protocol(map[string]int{"3.3": 1, "3.5": 3}[v]), true)
		old.Destroy()
		stop(f)
		check(v+" the device received", controls(log),
			[]string{"CONTROL 1=true", `CONTROL 2=450 3="world"`, "CONTROL 1=false", "CONTROL 2=7"})
	}

	// the handshake a step at a time, through the raw layer
	{
		f := fake("3.5", filepath.Join(tmp, "fake-go-hs.log"))
		rc, h := raw.New(raw.TUYA_PROTO_V35)
		check("hs new", rc, 0)
		raw.SetCredentials(h, dev, key)
		check("hs connect_tcp", raw.ConnectTcp(h, "127.0.0.1", 0), 0)
		check("hs session_begin", raw.SessionBegin(h), 0)
		buf := make([]byte, 4096)
		n := raw.RecvFrame(h, buf, 0)
		check("hs answer", n > 0, true)
		check("hs session_end", raw.SessionEnd(h, buf[:max(n, 0)]), 0)
		check("hs established", raw.Session(h), raw.TUYA_SESSION_ESTABLISHED)
		raw.Free(h)
		stop(f)
	}

	// seatuya.conf
	{
		conf := filepath.Join(tmp, "seatuya-go.conf")
		os.WriteFile(conf, []byte("[kitchen]\ndevice_id = \""+dev+"\"\nlocal_key = \""+key+
			"\"\nip = \"127.0.0.1\"\nversion = \"3.3\"\n"), 0o600)
		f := fake("3.3", filepath.Join(tmp, "fake-go-conf.log"))
		d, err := seatuya.FromConfig("kitchen", conf)
		must(err)
		dps, _ := d.Refresh()
		check("conf: FromConfig", dps[3], "hello")
		d.Close()
		stop(f)
		_, err = seatuya.LoadConfig(filepath.Join(tmp, "absent.conf"))
		check("conf: absent", err != nil, true)
	}

	fmt.Printf("%d failed\n", failed)
	if failed > 0 {
		os.Exit(1)
	}
}
