#include "aa_transport_state.h"

int aa_wireless_transition_allowed(enum aa_wireless_state from,
                                   enum aa_wireless_state to)
{
    if (to == AA_WIRELESS_FAILED && from != AA_WIRELESS_IDLE) return 1;
    switch (from) {
    case AA_WIRELESS_IDLE: return to == AA_WIRELESS_BT_PAIRED;
    case AA_WIRELESS_BT_PAIRED: return to == AA_WIRELESS_SDP_DISCOVERED;
    case AA_WIRELESS_SDP_DISCOVERED: return to == AA_WIRELESS_RFCOMM_CONNECTED;
    case AA_WIRELESS_RFCOMM_CONNECTED: return to == AA_WIRELESS_WPP_NEGOTIATING;
    case AA_WIRELESS_WPP_NEGOTIATING: return to == AA_WIRELESS_WIFI_CREDENTIALS_SENT;
    case AA_WIRELESS_WIFI_CREDENTIALS_SENT: return to == AA_WIRELESS_PHONE_ON_AP;
    case AA_WIRELESS_PHONE_ON_AP: return to == AA_WIRELESS_TCP_CONNECTED;
    case AA_WIRELESS_TCP_CONNECTED: return to == AA_WIRELESS_TLS_ESTABLISHED;
    case AA_WIRELESS_TLS_ESTABLISHED: return to == AA_WIRELESS_AA_SESSION;
    case AA_WIRELESS_AA_SESSION: return to == AA_WIRELESS_IDLE;
    case AA_WIRELESS_FAILED: return to == AA_WIRELESS_IDLE;
    default: return 0;
    }
}

const char *aa_wireless_state_name(enum aa_wireless_state state)
{
    static const char *names[] = {
        "idle", "bt-paired", "sdp-discovered", "rfcomm-connected",
        "wpp-negotiating", "wifi-credentials-sent", "phone-on-ap",
        "tcp-connected", "tls-established", "aa-session", "failed"
    };
    if ((unsigned int)state >= sizeof(names) / sizeof(names[0])) return "unknown";
    return names[state];
}
