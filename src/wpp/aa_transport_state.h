#ifndef CIC_AA_TRANSPORT_STATE_H
#define CIC_AA_TRANSPORT_STATE_H

enum aa_wireless_state {
    AA_WIRELESS_IDLE = 0,
    AA_WIRELESS_BT_PAIRED,
    AA_WIRELESS_SDP_DISCOVERED,
    AA_WIRELESS_RFCOMM_CONNECTED,
    AA_WIRELESS_WPP_NEGOTIATING,
    AA_WIRELESS_WIFI_CREDENTIALS_SENT,
    AA_WIRELESS_PHONE_ON_AP,
    AA_WIRELESS_TCP_CONNECTED,
    AA_WIRELESS_TLS_ESTABLISHED,
    AA_WIRELESS_AA_SESSION,
    AA_WIRELESS_FAILED
};

/* Pure state validation. Actual Bluetooth, Wi-Fi, TCP and TLS I/O is not here. */
int aa_wireless_transition_allowed(enum aa_wireless_state from,
                                   enum aa_wireless_state to);
const char *aa_wireless_state_name(enum aa_wireless_state state);

#endif
