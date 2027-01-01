#include "usb_identity.h"

static const struct cic_usb_identity known_devices[] = {
    { 0x7392, 0xA812, "Edimax EW-7811UTC", "Realtek RTL8811AU" }
};

const struct cic_usb_identity *cic_usb_lookup(uint16_t vid, uint16_t pid)
{
    unsigned int i;
    for (i = 0; i < sizeof(known_devices) / sizeof(known_devices[0]); ++i) {
        if (known_devices[i].vid == vid && known_devices[i].pid == pid)
            return &known_devices[i];
    }
    return 0;
}
