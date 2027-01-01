#include "wpp_stream.h"
#include <string.h>

void wpp_stream_init(struct wpp_stream *stream)
{
    if (stream) stream->used = 0;
}

int wpp_stream_feed(struct wpp_stream *stream,
                    const uint8_t *data, size_t length,
                    wpp_stream_frame_fn on_frame, void *context)
{
    size_t offset = 0;
    int dispatched = 0;

    if (!stream || (!data && length) || !on_frame) return -1;
    if (stream->used > sizeof(stream->bytes)) return -1;

    while (offset < length) {
        size_t room = sizeof(stream->bytes) - stream->used;
        size_t take = length - offset;
        size_t consumed = 0;
        struct wpp_frame_view frame;
        int decoded;

        if (room == 0) return -2;
        if (take > room) take = room;
        memcpy(stream->bytes + stream->used, data + offset, take);
        stream->used += take;
        offset += take;

        for (;;) {
            decoded = wpp_frame_decode(stream->bytes, stream->used,
                                       &frame, &consumed);
            if (decoded < 0) return -2;
            if (decoded == 0) break;
            if (on_frame(context, &frame) != 0) return -3;
            ++dispatched;
            stream->used -= consumed;
            if (stream->used)
                memmove(stream->bytes, stream->bytes + consumed, stream->used);
        }
    }
    return dispatched;
}
