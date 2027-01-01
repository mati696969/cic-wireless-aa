#ifndef CIC_WPP_STREAM_H
#define CIC_WPP_STREAM_H

#include <stddef.h>
#include <stdint.h>
#include "wpp_frame.h"

#define WPP_STREAM_CAPACITY (WPP_HEADER_SIZE + WPP_MAX_PAYLOAD)

struct wpp_stream {
    uint8_t bytes[WPP_STREAM_CAPACITY];
    size_t used;
};

typedef int (*wpp_stream_frame_fn)(void *context,
                                   const struct wpp_frame_view *frame);

void wpp_stream_init(struct wpp_stream *stream);
/*
 * Append arbitrary TCP/RFCOMM byte chunks and dispatch every complete frame.
 * Returns number of frames dispatched, or a negative value on invalid input,
 * callback failure, or an impossible buffer state. A callback view is valid
 * only until the callback returns. On callback failure, the current frame is
 * retained for caller-controlled retry; bytes after it remain buffered.
 */
int wpp_stream_feed(struct wpp_stream *stream,
                    const uint8_t *data, size_t length,
                    wpp_stream_frame_fn on_frame, void *context);

#endif
