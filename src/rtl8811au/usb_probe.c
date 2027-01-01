#include "usb_probe.h"

#include <string.h>

static uint16_t le16(const uint8_t *p)
{
    return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}

int rtl8811au_parse_config(uint16_t vid, uint16_t pid,
                           const uint8_t *b, size_t n,
                           struct rtl8811au_usb_layout *out)
{
    size_t off = 0;
    size_t declared_total;
    int in_vendor_interface = 0;
    int have_found = 0;

    struct rtl8811au_usb_layout candidate;
    struct rtl8811au_usb_layout found;

    if (!b || !out || vid != RTL8811AU_VID || pid != RTL8811AU_PID)
        return -1;

    if (n < 9 || b[0] < 9 || b[1] != USB_DESC_CONFIGURATION)
        return -2;

    declared_total = le16(b + 2);

    if (declared_total < 9 || declared_total != n)
        return -2;

    memset(&candidate, 0, sizeof(candidate));
    memset(&found, 0, sizeof(found));

    while (off < n) {
        uint8_t len;
        uint8_t type;

        if (n - off < 2)
            return -2;

        len = b[off];
        type = b[off + 1];

        if (len < 2 || (size_t)len > n - off)
            return -2;

        if (type == USB_DESC_CONFIGURATION) {
            if (off != 0 || len < 9)
                return -2;
        } else if (type == USB_DESC_INTERFACE) {
            if (len < 9)
                return -2;

            if (in_vendor_interface &&
                candidate.bulk_in_address &&
                candidate.bulk_out_address &&
                !have_found) {
                found = candidate;
                have_found = 1;
            }

            in_vendor_interface = (b[off + 5] == 0xff);

            memset(&candidate, 0, sizeof(candidate));

            if (in_vendor_interface) {
                candidate.interface_number = b[off + 2];
                candidate.alternate_setting = b[off + 3];
            }
        } else if (type == USB_DESC_ENDPOINT && in_vendor_interface) {
            struct rtl8811au_usb_endpoint *ep;
            uint8_t address;
            uint8_t attributes;
            uint8_t transfer_type;
            uint16_t packet;

            if (len < 7)
                return -2;

            if (candidate.endpoint_count >= RTL8811AU_MAX_ENDPOINTS)
                return -4;

            address = b[off + 2];
            attributes = b[off + 3];
            transfer_type = attributes & USB_ENDPOINT_XFER_MASK;
            packet = (uint16_t)(le16(b + off + 4) & 0x07ffu);

            ep = &candidate.endpoints[candidate.endpoint_count];

            ep->address = address;
            ep->attributes = attributes;
            ep->transfer_type = transfer_type;
            ep->max_packet = packet;
            ep->interval = b[off + 6];

            candidate.endpoint_count++;

            if (transfer_type == USB_ENDPOINT_XFER_BULK) {
                if (address & USB_ENDPOINT_DIR_IN) {
                    if (!candidate.bulk_in_address) {
                        candidate.bulk_in_address = address;
                        candidate.bulk_in_max_packet = packet;
                    }
                } else {
                    if (!candidate.bulk_out_address) {
                        candidate.bulk_out_address = address;
                        candidate.bulk_out_max_packet = packet;
                    }
                }
            }
        }

        off += len;
    }

    if (in_vendor_interface &&
        candidate.bulk_in_address &&
        candidate.bulk_out_address &&
        !have_found) {
        found = candidate;
        have_found = 1;
    }

    if (!have_found ||
        !found.bulk_in_max_packet ||
        !found.bulk_out_max_packet)
        return -3;

    *out = found;
    return 0;
}
