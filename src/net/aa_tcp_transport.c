#include "aa_tcp_transport.h"

int aa_tcp_transport_init(struct aa_tcp_transport *t,
                          const struct aa_tcp_ops *ops, void *context)
{
    if (!t || !ops || !ops->read || !ops->write || !ops->close)
        return AA_TCP_EINVAL;
    t->ops = *ops;
    t->context = context;
    t->tx_length = 0;
    t->tx_offset = 0;
    t->connected = 1;
    wpp_stream_init(&t->rx);
    return AA_TCP_OK;
}

int aa_tcp_transport_queue(struct aa_tcp_transport *t,
                           uint16_t type, const uint8_t *payload,
                           uint16_t payload_length)
{
    size_t written = 0;
    int rc;
    if (!t || !t->connected) return AA_TCP_ECLOSED;
    if (t->tx_offset < t->tx_length) return AA_TCP_EBUSY;
    rc = wpp_frame_encode(type, payload, payload_length, t->tx,
                          sizeof(t->tx), &written);
    if (rc != 0) return AA_TCP_EINVAL;
    t->tx_length = written;
    t->tx_offset = 0;
    return AA_TCP_OK;
}

int aa_tcp_transport_flush(struct aa_tcp_transport *t)
{
    if (!t || !t->connected) return AA_TCP_ECLOSED;
    while (t->tx_offset < t->tx_length) {
        long n = t->ops.write(t->context, t->tx + t->tx_offset,
                              t->tx_length - t->tx_offset);
        if (n == 0 || n == AA_TCP_IO_AGAIN) return AA_TCP_AGAIN;
        if (n < 0 || (size_t)n > t->tx_length - t->tx_offset) {
            t->connected = 0;
            return AA_TCP_EIO;
        }
        t->tx_offset += (size_t)n;
    }
    t->tx_length = 0;
    t->tx_offset = 0;
    return AA_TCP_OK;
}

int aa_tcp_transport_poll(struct aa_tcp_transport *t,
                          wpp_stream_frame_fn on_frame, void *frame_context)
{
    uint8_t chunk[1024];
    long n;
    int rc;
    if (!t || !t->connected || !on_frame) return AA_TCP_EINVAL;
    n = t->ops.read(t->context, chunk, sizeof(chunk));
    if (n == AA_TCP_IO_AGAIN) return AA_TCP_AGAIN;
    if (n == 0) {
        t->connected = 0;
        return AA_TCP_ECLOSED;
    }
    if (n < 0 || (size_t)n > sizeof(chunk)) return AA_TCP_EIO;
    rc = wpp_stream_feed(&t->rx, chunk, (size_t)n, on_frame, frame_context);
    return rc < 0 ? AA_TCP_EIO : rc;
}

void aa_tcp_transport_close(struct aa_tcp_transport *t)
{
    if (!t || !t->connected) return;
    t->connected = 0;
    t->ops.close(t->context);
    t->tx_length = 0;
    t->tx_offset = 0;
}
