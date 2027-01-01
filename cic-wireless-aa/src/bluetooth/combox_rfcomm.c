#include "combox_rfcomm.h"

int combox_rfcomm_init(struct combox_rfcomm *bt,
                       const struct combox_rfcomm_ops *ops, void *ctx)
{
    if (!bt || !ops || !ops->supports_service || !ops->open ||
        !ops->read || !ops->write || !ops->close)
        return COMBOX_BT_EINVAL;
    bt->ops = ops;
    bt->ctx = ctx;
    bt->stream = 0;
    bt->is_open = 0;
    return COMBOX_BT_OK;
}

int combox_rfcomm_available(struct combox_rfcomm *bt)
{
    if (!bt || !bt->ops) return COMBOX_BT_EINVAL;
    return bt->ops->supports_service(bt->ctx, COMBOX_WPP_SDP_UUID)
        ? COMBOX_BT_OK : COMBOX_BT_ENOTSUP;
}

int combox_rfcomm_open_wpp(struct combox_rfcomm *bt)
{
    void *stream = 0;
    int rc;
    if (!bt || !bt->ops) return COMBOX_BT_EINVAL;
    if (bt->is_open) return COMBOX_BT_OK;
    rc = combox_rfcomm_available(bt);
    if (rc != COMBOX_BT_OK) return rc;
    rc = bt->ops->open(bt->ctx, COMBOX_WPP_SDP_UUID, &stream);
    if (rc != 0 || !stream) return COMBOX_BT_EIO;
    bt->stream = stream;
    bt->is_open = 1;
    return COMBOX_BT_OK;
}

long combox_rfcomm_read(struct combox_rfcomm *bt, uint8_t *dst, size_t capacity)
{
    if (!bt || !bt->is_open || !dst || !capacity) return COMBOX_BT_ECLOSED;
    return bt->ops->read(bt->ctx, bt->stream, dst, capacity);
}

long combox_rfcomm_write(struct combox_rfcomm *bt,
                         const uint8_t *src, size_t length)
{
    if (!bt || !bt->is_open || (!src && length)) return COMBOX_BT_ECLOSED;
    if (!length) return 0;
    return bt->ops->write(bt->ctx, bt->stream, src, length);
}

void combox_rfcomm_close(struct combox_rfcomm *bt)
{
    if (!bt || !bt->ops || !bt->is_open) return;
    bt->ops->close(bt->ctx, bt->stream);
    bt->stream = 0;
    bt->is_open = 0;
}
