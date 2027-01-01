#ifndef CIC_AA_TCP_TRANSPORT_H
#define CIC_AA_TCP_TRANSPORT_H

#include <stddef.h>
#include <stdint.h>
#include "wpp/wpp_stream.h"

/* Platform-neutral nonblocking byte-stream contract. A QNX socket backend must
 * implement these callbacks using APIs present on the actual CIC image. */
#define AA_TCP_OK 0
#define AA_TCP_AGAIN 1
#define AA_TCP_EINVAL (-1)
#define AA_TCP_EIO (-2)
#define AA_TCP_ECLOSED (-3)
#define AA_TCP_EBUSY (-4)
#define AA_TCP_IO_AGAIN (-100)

typedef long (*aa_tcp_read_fn)(void *context, uint8_t *dst, size_t capacity);
typedef long (*aa_tcp_write_fn)(void *context, const uint8_t *src, size_t length);
typedef void (*aa_tcp_close_fn)(void *context);

struct aa_tcp_ops {
    aa_tcp_read_fn read;
    aa_tcp_write_fn write;
    aa_tcp_close_fn close;
};

struct aa_tcp_transport {
    struct aa_tcp_ops ops;
    void *context;
    struct wpp_stream rx;
    uint8_t tx[WPP_HEADER_SIZE + WPP_MAX_PAYLOAD];
    size_t tx_length;
    size_t tx_offset;
    int connected;
};

int aa_tcp_transport_init(struct aa_tcp_transport *transport,
                          const struct aa_tcp_ops *ops, void *context);
/* Queue one WPP frame. A queued frame is retained across AA_TCP_AGAIN. */
int aa_tcp_transport_queue(struct aa_tcp_transport *transport,
                           uint16_t message_type,
                           const uint8_t *payload, uint16_t payload_length);
/* Flush pending bytes. Returns OK, AGAIN, or a negative error. */
int aa_tcp_transport_flush(struct aa_tcp_transport *transport);
/* Read one byte-stream chunk and dispatch all complete WPP frames. */
int aa_tcp_transport_poll(struct aa_tcp_transport *transport,
                          wpp_stream_frame_fn on_frame, void *frame_context);
void aa_tcp_transport_close(struct aa_tcp_transport *transport);

#endif
