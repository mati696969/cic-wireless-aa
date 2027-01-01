#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "common/usb_identity.h"
#include "rtl8811au/usb_probe.h"
#include "bluetooth/combox_rfcomm.h"
#include "wpp/wpp_frame.h"
#include "wpp/wpp_stream.h"
#include "wpp/aa_transport_state.h"
#include "net/aa_tcp_transport.h"

struct mock_combox {
    int service_supported;
    int opened;
    int closed;
    uint8_t last_write[16];
    size_t last_write_len;
};

static int mock_supports(void *ctx, const char *uuid)
{
    struct mock_combox *m = (struct mock_combox *)ctx;
    assert(strcmp(uuid, COMBOX_WPP_SDP_UUID) == 0);
    return m->service_supported;
}
static int mock_open(void *ctx, const char *uuid, void **stream)
{
    struct mock_combox *m = (struct mock_combox *)ctx;
    assert(strcmp(uuid, COMBOX_WPP_SDP_UUID) == 0);
    m->opened++;
    *stream = m;
    return 0;
}
static long mock_read(void *ctx, void *stream, uint8_t *dst, size_t cap)
{
    (void)ctx; (void)stream; (void)dst; (void)cap;
    return 0;
}
static long mock_write(void *ctx, void *stream, const uint8_t *src, size_t len)
{
    struct mock_combox *m = (struct mock_combox *)ctx;
    (void)stream;
    if (len > sizeof(m->last_write)) return -1;
    memcpy(m->last_write, src, len);
    m->last_write_len = len;
    return (long)len;
}
static void mock_close(void *ctx, void *stream)
{
    struct mock_combox *m = (struct mock_combox *)ctx;
    (void)stream;
    m->closed++;
}


struct mock_tcp {
    uint8_t input[128]; size_t input_len; size_t input_offset;
    uint8_t output[128]; size_t output_len; size_t max_write;
    int block_once; int closed;
};
static long tcp_read(void *ctx, uint8_t *dst, size_t cap)
{
    struct mock_tcp *m = (struct mock_tcp *)ctx;
    size_t left = m->input_len - m->input_offset;
    size_t n = left < cap ? left : cap;
    if (!n) return 0;
    memcpy(dst, m->input + m->input_offset, n);
    m->input_offset += n;
    return (long)n;
}
static long tcp_write(void *ctx, const uint8_t *src, size_t len)
{
    struct mock_tcp *m = (struct mock_tcp *)ctx;
    size_t n = len < m->max_write ? len : m->max_write;
    if (m->block_once) { m->block_once = 0; return 0; }
    if (m->output_len + n > sizeof(m->output)) return -1;
    memcpy(m->output + m->output_len, src, n);
    m->output_len += n;
    return (long)n;
}
static void tcp_close(void *ctx)
{
    ((struct mock_tcp *)ctx)->closed++;
}

struct frame_capture { int count; uint16_t last_type; uint16_t last_length; uint8_t last_byte; };
static int capture_frame(void *ctx, const struct wpp_frame_view *frame)
{
    struct frame_capture *c = (struct frame_capture *)ctx;
    c->count++;
    c->last_type = frame->message_type;
    c->last_length = frame->payload_length;
    c->last_byte = frame->payload_length ? frame->payload[frame->payload_length - 1] : 0;
    return 0;
}

int main(void)
{
    const struct cic_usb_identity *id = cic_usb_lookup(0x7392, 0xA812);
    uint8_t payload[] = { 0x08, 0x01, 0x12, 0x02, 0x41, 0x42 };
    uint8_t buffer[32];
    size_t written = 0, consumed = 0;
    struct wpp_frame_view view;
    struct wpp_stream stream;
    struct frame_capture capture;
    uint8_t joined[64];
    size_t joined_len = 0;
    struct rtl8811au_usb_layout layout;
    const uint8_t usb_cfg[] = {
        9,2,32,0,1,1,0,0x80,50,
        9,4,0,0,2,0xff,0xff,0xff,0,
        7,5,0x81,2,0x00,0x02,0,
        7,5,0x02,2,0x00,0x02,0
    };
    struct mock_combox mock;
    struct combox_rfcomm bt;
    struct aa_tcp_transport tcp;
    struct mock_tcp net;
    const struct aa_tcp_ops tcp_ops = { tcp_read, tcp_write, tcp_close };
    const struct combox_rfcomm_ops bt_ops = {
        mock_supports, mock_open, mock_read, mock_write, mock_close
    };
    const uint8_t bt_payload[] = { 0x10, 0x20, 0x30 };
    assert(id != 0);
    assert(strcmp(id->product, "Edimax EW-7811UTC") == 0);
    assert(cic_usb_lookup(0x7392, 0xA811) == 0);
    assert(rtl8811au_parse_config(0x7392, 0xA812, usb_cfg, sizeof(usb_cfg), &layout) == 0);
    assert(layout.interface_number == 0 && layout.bulk_in_address == 0x81);
    assert(layout.bulk_out_address == 0x02 && layout.bulk_in_max_packet == 512);
    assert(rtl8811au_parse_config(0x7392, 0xA811, usb_cfg, sizeof(usb_cfg), &layout) == -1);
    assert(rtl8811au_parse_config(0x7392, 0xA812, usb_cfg, sizeof(usb_cfg) - 1, &layout) == -2);
    {
        uint8_t malformed[] = { 9, 2, 9, 0, 1, 1, 0, 0x80, 50 };
        assert(rtl8811au_parse_config(0x7392, 0xA812, malformed, sizeof(malformed), &layout) == -3);
        malformed[0] = 1;
        assert(rtl8811au_parse_config(0x7392, 0xA812, malformed, sizeof(malformed), &layout) == -2);
    }
    assert(wpp_frame_encode(4, payload, (uint16_t)sizeof(payload), buffer,
                            sizeof(buffer), &written) == 0);
    assert(written == sizeof(payload) + 4);
    assert(buffer[0] == 0 && buffer[1] == sizeof(payload));
    assert(buffer[2] == 0 && buffer[3] == 4);
    assert(wpp_frame_decode(buffer, 3, &view, &consumed) == 0);
    assert(wpp_frame_decode(buffer, written, &view, &consumed) == 1);
    assert(view.message_type == 4 && view.payload_length == sizeof(payload));
    assert(memcmp(view.payload, payload, sizeof(payload)) == 0);
    assert(consumed == written);
    assert(wpp_frame_decode(buffer, written - 1, &view, &consumed) == 0);
    assert(consumed == 0);
    assert(wpp_frame_encode(4, payload, (uint16_t)sizeof(payload), buffer,
                            sizeof(payload) + 3, &written) == -1);
    assert(wpp_frame_encode(4, 0, 0, buffer, sizeof(buffer), &written) == 0);
    assert(written == WPP_HEADER_SIZE);
    assert(wpp_frame_decode(buffer, written, &view, &consumed) == 1);
    assert(view.payload_length == 0 && view.message_type == 4);

    /* Stream parser: fragmented header/body and coalesced frames. */
    memset(&capture, 0, sizeof(capture));
    wpp_stream_init(&stream);
    assert(wpp_frame_encode(8, payload, (uint16_t)sizeof(payload), joined,
                            sizeof(joined), &joined_len) == 0);
    assert(wpp_stream_feed(&stream, joined, 1, capture_frame, &capture) == 0);
    assert(wpp_stream_feed(&stream, joined + 1, 4, capture_frame, &capture) == 0);
    assert(wpp_stream_feed(&stream, joined + 5, joined_len - 5,
                           capture_frame, &capture) == 1);
    assert(capture.count == 1 && capture.last_type == 8);
    assert(capture.last_length == sizeof(payload) && capture.last_byte == 0x42);
    {
        uint8_t second[32]; size_t second_len = 0;
        assert(wpp_frame_encode(9, 0, 0, second, sizeof(second), &second_len) == 0);
        memcpy(joined + joined_len, second, second_len);
        assert(wpp_stream_feed(&stream, joined, joined_len + second_len,
                               capture_frame, &capture) == 2);
        assert(capture.count == 3 && capture.last_type == 9);
        assert(stream.used == 0);
    }
    assert(wpp_stream_feed(&stream, 0, 0, capture_frame, &capture) == 0);
    assert(aa_wireless_transition_allowed(AA_WIRELESS_IDLE, AA_WIRELESS_BT_PAIRED));
    assert(!aa_wireless_transition_allowed(AA_WIRELESS_IDLE, AA_WIRELESS_AA_SESSION));
    assert(aa_wireless_transition_allowed(AA_WIRELESS_AA_SESSION, AA_WIRELESS_IDLE));
    assert(aa_wireless_transition_allowed(AA_WIRELESS_TCP_CONNECTED, AA_WIRELESS_FAILED));
    assert(!aa_wireless_transition_allowed(AA_WIRELESS_IDLE, AA_WIRELESS_FAILED));
    assert(strcmp(aa_wireless_state_name(AA_WIRELESS_TLS_ESTABLISHED), "tls-established") == 0);
    assert(strcmp(aa_wireless_state_name((enum aa_wireless_state)99), "unknown") == 0);
    memset(&mock, 0, sizeof(mock));
    assert(combox_rfcomm_init(0, &bt_ops, &mock) == COMBOX_BT_EINVAL);
    assert(combox_rfcomm_init(&bt, &bt_ops, &mock) == COMBOX_BT_OK);
    assert(combox_rfcomm_available(&bt) == COMBOX_BT_ENOTSUP);
    assert(combox_rfcomm_open_wpp(&bt) == COMBOX_BT_ENOTSUP);
    assert(mock.opened == 0); /* never silently fall back to another BT radio */
    mock.service_supported = 1;
    assert(combox_rfcomm_available(&bt) == COMBOX_BT_OK);
    assert(combox_rfcomm_open_wpp(&bt) == COMBOX_BT_OK);
    assert(combox_rfcomm_open_wpp(&bt) == COMBOX_BT_OK);
    assert(mock.opened == 1);
    assert(combox_rfcomm_write(&bt, bt_payload, sizeof(bt_payload)) == 3);
    assert(mock.last_write_len == 3);
    assert(memcmp(mock.last_write, bt_payload, 3) == 0);
    combox_rfcomm_close(&bt);
    assert(mock.closed == 1);
    assert(combox_rfcomm_write(&bt, bt_payload, sizeof(bt_payload)) == COMBOX_BT_ECLOSED);
    /* TCP adapter: partial writes survive would-block; RX uses WPP stream parser. */
    memset(&net, 0, sizeof(net));
    net.max_write = 2;
    net.block_once = 1;
    assert(aa_tcp_transport_init(&tcp, &tcp_ops, &net) == AA_TCP_OK);
    assert(aa_tcp_transport_queue(&tcp, 0x22, payload, (uint16_t)sizeof(payload)) == AA_TCP_OK);
    assert(aa_tcp_transport_queue(&tcp, 0x23, payload, (uint16_t)sizeof(payload)) == AA_TCP_EBUSY);
    assert(aa_tcp_transport_flush(&tcp) == AA_TCP_AGAIN);
    while (tcp.tx_offset < tcp.tx_length)
        assert(aa_tcp_transport_flush(&tcp) == AA_TCP_OK);
    assert(net.output_len == sizeof(payload) + WPP_HEADER_SIZE);
    assert(wpp_frame_decode(net.output, net.output_len, &view, &consumed) == 1);
    assert(view.message_type == 0x22 && consumed == net.output_len);
    memcpy(net.input, net.output, net.output_len);
    net.input_len = net.output_len;
    memset(&capture, 0, sizeof(capture));
    assert(aa_tcp_transport_poll(&tcp, capture_frame, &capture) == 1);
    assert(capture.count == 1 && capture.last_type == 0x22);
    aa_tcp_transport_close(&tcp);
    assert(net.closed == 1);
    assert(aa_tcp_transport_poll(&tcp, capture_frame, &capture) == AA_TCP_EINVAL);

    puts("core tests: OK");
    return 0;
}
