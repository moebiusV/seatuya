/* shim.h -- the C module CSeatuya of seatuya's Swift binding: libseatuya's
   header, as installed.  Made by tools/genapi from api/seatuya.api (make api): do not edit.
   Copyright (c) 2026 David Walther.  ISC licence: see COPYING.

   A call that has an enum's name is hidden in Swift by the enum's type,
   so it is declared again here with a Swift name, NAME_of. */
#include <seatuya/seatuya.h>

enum tuya_protocol tuya_protocol(const tuya_device_t *dev)
    __attribute__((swift_name("tuya_protocol_of(_:)")));

int tuya_report_state(tuya_cloud_t *c, const char *product_id)
    __attribute__((swift_name("tuya_report_state_of(_:_:)")));
