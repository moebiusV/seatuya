//go:build ignore

// example.go -- the Go binding, read-only: go run example.go.  It opens
// the device [sousvide] of seatuya.conf (or the device TUYA_DEVICE_ID at
// TUYA_IP, with TUYA_LOCAL_KEY and TUYA_VERSION, when TUYA_IP is set),
// prints its data points and closes it.
// Copyright (c) 2026 David Walther.  ISC licence: see COPYING.
package main

import (
	"fmt"
	"os"
	"sort"

	"seatuya"
)

func main() {
	fmt.Println("seatuya version:", seatuya.Version())

	var d *seatuya.Device
	var err error
	if ip, ok := os.LookupEnv("TUYA_IP"); ok {
		d, err = seatuya.Open(os.Getenv("TUYA_DEVICE_ID"), ip, os.Getenv("TUYA_LOCAL_KEY"),
			envOr("TUYA_VERSION", "3.3"))
	} else {
		d, err = seatuya.FromConfig(envOr("TUYA_CONF_NAME", "sousvide"), "")
	}
	if err != nil {
		fmt.Fprintln(os.Stderr, "example:", err)
		os.Exit(1)
	}
	defer d.Close()

	fmt.Printf("device %s at %s, protocol %s\n", d.DeviceID(), d.Host(), d.ProtocolName())
	dps, err := d.Refresh()
	if err != nil {
		fmt.Fprintln(os.Stderr, "example:", err)
		return
	}
	ids := make([]int, 0, len(dps))
	for dp := range dps {
		ids = append(ids, dp)
	}
	sort.Ints(ids)
	for _, dp := range ids {
		fmt.Printf("dp %d: %v\n", dp, dps[dp])
	}
}

func envOr(key, fallback string) string {
	if v, ok := os.LookupEnv(key); ok {
		return v
	}
	return fallback
}
