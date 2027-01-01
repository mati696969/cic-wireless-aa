#ifndef CIC_RTL8811AU_USB_PROBE_H
#define CIC_RTL8811AU_USB_PROBE_H
#include <stddef.h>
#include <stdint.h>

#define RTL8811AU_VID 0x7392u
#define RTL8811AU_PID 0xA812u
#define USB_DESC_CONFIGURATION 2u
#define USB_DESC_INTERFACE 4u
#define USB_DESC_ENDPOINT 5u
#define USB_ENDPOINT_XFER_MASK 0x03u
#define USB_ENDPOINT_XFER_BULK 0x02u
#define USB_ENDPOINT_DIR_IN 0x80u

struct rtl8811au_usb_layout {
    uint8_t interface_number;
    uint8_t alternate_setting;
    uint8_t bulk_in_address;
    uint8_t bulk_out_address;
    uint16_t bulk_in_max_packet;
    uint16_t bulk_out_max_packet;
    uint8_t endpoint_count;
};

/* Parses one USB configuration descriptor blob. No hardware I/O is performed. */
int rtl8811au_parse_config(uint16_t vid, uint16_t pid,
                           const uint8_t *blob, size_t length,
                           struct rtl8811au_usb_layout *out);
#endif
