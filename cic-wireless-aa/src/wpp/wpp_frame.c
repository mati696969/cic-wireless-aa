#include "wpp_frame.h"

static uint16_t read_be16(const uint8_t *p)
{
    return (uint16_t)(((uint16_t)p[0] << 8) | (uint16_t)p[1]);
}

static void write_be16(uint8_t *p, uint16_t value)
{
    p[0] = (uint8_t)(value >> 8);
    p[1] = (uint8_t)(value & 0xffu);
}

int wpp_frame_encode(uint16_t message_type,
                     const uint8_t *payload, uint16_t payload_length,
                     uint8_t *out, size_t out_capacity, size_t *out_length)
{
    size_t needed = WPP_HEADER_SIZE + (size_t)payload_length;
    if (!out || !out_length || (payload_length && !payload)) return -1;
    if (out_capacity < needed) return -1;
    write_be16(out, payload_length);
    write_be16(out + 2, message_type);
    if (payload_length) {
        size_t i;
        for (i = 0; i < payload_length; ++i) out[WPP_HEADER_SIZE + i] = payload[i];
    }
    *out_length = needed;
    return 0;
}

int wpp_frame_decode(const uint8_t *input, size_t input_length,
                     struct wpp_frame_view *view, size_t *consumed)
{
    uint16_t payload_length;
    size_t total;
    if (!input || !view || !consumed) return -1;
    *consumed = 0;
    if (input_length < WPP_HEADER_SIZE) return 0;
    payload_length = read_be16(input);
    total = WPP_HEADER_SIZE + (size_t)payload_length;
    if (input_length < total) return 0;
    view->payload_length = payload_length;
    view->message_type = read_be16(input + 2);
    view->payload = input + WPP_HEADER_SIZE;
    *consumed = total;
    return 1;
}
