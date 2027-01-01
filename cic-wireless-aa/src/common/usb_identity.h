#ifndef CIC_USB_IDENTITY_H
#define CIC_USB_IDENTITY_H
#include <stdint.h>

struct cic_usb_identity {
    uint16_t vid;
    uint16_t pid;
    const char *product;
    const char *chip_family;
};

/* Returns a known identity or NULL. Does not claim that a revision is identical. */
const struct cic_usb_identity *cic_usb_lookup(uint16_t vid, uint16_t pid);

#endif
