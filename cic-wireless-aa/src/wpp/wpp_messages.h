#ifndef CIC_WPP_MESSAGES_H
#define CIC_WPP_MESSAGES_H

/* Message IDs documented by the Open Android Auto WPP reference.
 * Payloads are protobuf messages and are NOT serialized by this header.
 */
enum wpp_message_type {
    WPP_WIFI_START_REQUEST       = 1,  /* HU -> phone */
    WPP_WIFI_INFO_REQUEST_OLD    = 2,  /* phone -> HU; deprecated */
    WPP_WIFI_INFO_RESPONSE_OLD   = 3,  /* HU -> phone; deprecated */
    WPP_WIFI_VERSION_REQUEST     = 4,  /* HU -> phone */
    WPP_WIFI_VERSION_RESPONSE    = 5,  /* phone -> HU */
    WPP_WIFI_CONNECT_STATUS_OLD  = 6,  /* phone -> HU; deprecated */
    WPP_WIFI_START_RESPONSE     = 7,  /* HU -> phone */
    WPP_WIFI_PING_REQUEST       = 8,  /* phone -> HU */
    WPP_WIFI_PING_RESPONSE      = 9,  /* HU -> phone */
    WPP_WIFI_CONNECTION_REJECT  = 10, /* HU -> phone; TCP only */
    WPP_WIFI_SETUP_INFO         = 11  /* HU -> phone; replaces 2/3 */
};

#define WPP_BLUETOOTH_SDP_UUID "4de17a00-52cb-11e6-bdf4-0800200c9a66"

#endif
