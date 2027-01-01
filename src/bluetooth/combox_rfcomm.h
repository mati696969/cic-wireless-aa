#ifndef CIC_COMBOX_RFCOMM_H
#define CIC_COMBOX_RFCOMM_H

#include <stddef.h>
#include <stdint.h>

/*
 * Combox Bluetooth bridge boundary.
 *
 * The CIC application must provide these callbacks from a verified path to
 * the Combox (e.g. an existing MOST/Combox service or a supported RFCOMM
 * gateway). This module does NOT pretend that the stock Combox exposes an
 * arbitrary SPP/RFCOMM service. Its public BMW documentation confirms HFP and
 * A2DP use cases, but does not confirm custom WPP/SPP service registration.
 */
#define COMBOX_WPP_SDP_UUID "4de17a00-52cb-11e6-bdf4-0800200c9a66"

enum combox_bt_result {
    COMBOX_BT_OK = 0,
    COMBOX_BT_EINVAL = -1,
    COMBOX_BT_ENOTSUP = -2,
    COMBOX_BT_EIO = -3,
    COMBOX_BT_ECLOSED = -4
};

struct combox_rfcomm_ops {
    /* Return 1 only if the Combox path can expose/register this RFCOMM UUID. */
    int (*supports_service)(void *ctx, const char *uuid);
    /* Open an RFCOMM byte stream to the paired phone for the WPP service. */
    int (*open)(void *ctx, const char *uuid, void **stream);
    long (*read)(void *ctx, void *stream, uint8_t *dst, size_t capacity);
    long (*write)(void *ctx, void *stream, const uint8_t *src, size_t length);
    void (*close)(void *ctx, void *stream);
};

struct combox_rfcomm {
    const struct combox_rfcomm_ops *ops;
    void *ctx;
    void *stream;
    int is_open;
};

int combox_rfcomm_init(struct combox_rfcomm *bt,
                       const struct combox_rfcomm_ops *ops, void *ctx);
int combox_rfcomm_available(struct combox_rfcomm *bt);
int combox_rfcomm_open_wpp(struct combox_rfcomm *bt);
long combox_rfcomm_read(struct combox_rfcomm *bt, uint8_t *dst, size_t capacity);
long combox_rfcomm_write(struct combox_rfcomm *bt,
                         const uint8_t *src, size_t length);
void combox_rfcomm_close(struct combox_rfcomm *bt);

#endif
