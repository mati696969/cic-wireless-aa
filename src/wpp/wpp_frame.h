#ifndef CIC_WPP_FRAME_H
#define CIC_WPP_FRAME_H
#include <stddef.h>
#include <stdint.h>

#define WPP_HEADER_SIZE 4u
#define WPP_MAX_PAYLOAD 65535u

struct wpp_frame_view {
    uint16_t message_type;
    const uint8_t *payload;
    uint16_t payload_length;
};

/* Encodes only the WPP envelope. Payload must already be a serialized protobuf. */
int wpp_frame_encode(uint16_t message_type,
                     const uint8_t *payload, uint16_t payload_length,
                     uint8_t *out, size_t out_capacity, size_t *out_length);

/* Decodes one complete frame. Returns 1=frame, 0=need more bytes, -1=invalid. */
int wpp_frame_decode(const uint8_t *input, size_t input_length,
                     struct wpp_frame_view *view, size_t *consumed);

#endif
