# Research notes and evidence

## Hardware identity

The exact USB ID `7392:A812` is listed for Edimax EW-7811UTC and mapped to the Realtek RTL8811AU family. The Edimax page publishes Linux driver packages and a GPL source archive. The vendor page says its supported Linux packages target specific Fedora/Ubuntu kernel ranges; that is not evidence of QNX compatibility.

## QNX/CIC toolchain

The CIC MMI project's build notes specify QNX Momentics 6.3.0 SP3, SH4 GNU tools from the `ntosh-gcc-3.3.5` family, `QNX_HOST` and `QNX_TARGET`, plus TI C6000 tools for the separate DSP decoder. The same project identifies QNX 6.3.2 / SH4 as the CIC runtime. Reuse its exact build scripts and flags once source checkout is available.

QNX's USB architecture is user-space: `io-usb` is a process and device drivers communicate with it through `libusbdi`. QNX 6.3.2 docs describe network services loaded by `io-net` using `devn-*` drivers and protocol modules. Whether the best Wi-Fi integration is a `devn` driver or a user-space WLAN stack plus lwIP must be decided after inspecting the CIC image and the existing MMI wireless implementation.

## Existing CIC Android Auto

The AAPlugin repository documents wired AA over USB AOA + TLS, video decode via the CIC's TI DM642 DSP, car audio, and iDrive input. Its README lists the CIC HIGH / SH4 / QNX 6.3.2 target. The wireless extension should preserve the existing AA session and media pipeline, replacing/abstracting only the transport.

Important compatibility caveat: the public AA README's compatibility list and the user's reported profile must be checked against the exact source revision and binary. Do not assume a profile is supported merely because a different README or branch mentions it.

## Wireless Android Auto protocol

The Open Android Auto WPP reference describes Bluetooth SDP discovery using UUID `4de17a00-52cb-11e6-bdf4-0800200c9a66`, RFCOMM WPP negotiation, Wi-Fi credential exchange, phone joining the head-unit AP, TCP connection, then TLS with the phone as server and HU as client. Once TLS is up, ordinary AA multiplexed framing is used.

WPP envelope: 2-byte big-endian payload length, 2-byte big-endian message type, then protobuf payload. The documented message IDs are 1–11; 2, 3 and 6 are deprecated, and 11 (`WifiSetupInfo`) replaces the old credential request/response. This repository implements only the envelope and message ID constants. It does not yet implement the WPP protobuf schemas, SDP records, RFCOMM, AP, TLS or AA message framing.

## Source URLs

- Edimax downloads/GPL: https://www.edimax.com/edimax/download/download/data/edimax/global/download/wireless_adapters_ac600_dual-band/ew-7811utc
- CIC AAPlugin: https://github.com/wdijahah/bmw-cic-mmi/tree/main/aa
- CIC MMI CarPlay build notes: https://github.com/ubis/bmw-cic-mmi/blob/main/cpl/README.md
- WPP reference: https://github.com/mrmees/open-android-auto/blob/main/docs/channels/wifi-projection.md
- QNX USB architecture: https://www.qnx.com/developers/docs/qnxeverywhere/com.qnx.doc.qpg/topic/driver_USB_background.html
- QNX 6.3.2 build/network notes: https://www.qnx.org/developers/docs/6.3.2/neutrino/building/building_nto.html

## Known unknowns / blockers

- Exact Edimax GPL source contents and chipset branch have not yet been extracted in this workspace.
- Exact RTL8811AU firmware blob, its load address and USB endpoint layout must be confirmed from that source and USB descriptors.
- Exact CIC `io-usb` version, USB controller driver, `libusbdi` ABI and network stack are unknown.
- Bluetooth hardware/API path for SDP and RFCOMM on this CIC is unknown. The car's Combox HFP support does not by itself prove an accessible RFCOMM data channel.
- The head-unit Wi-Fi AP mode, regulatory domain, security mode, DHCP server and routing need implementation and testing.
- The user's reported HMI profile `B1107-501-1123S (F30 Rev 76617)` must be reconciled against the exact AAPlugin source/profile table before modifying HMI.

## Combox Bluetooth decision (user requirement)

The user requires reusing the vehicle's existing BMW Combox Bluetooth radio rather than adding a second Bluetooth dongle. The Combox is an external MOST-connected module; its Bluetooth radio is connected to its own antenna and is not a USB Bluetooth controller attached directly to CIC. BMW/Harman documentation describes the Combox Bluetooth hardware and OEM use cases including hands-free telephony and A2DP audio. The public documentation reviewed so far does not establish that stock Combox firmware can register an arbitrary third-party SDP service or expose a generic RFCOMM/SPP byte stream to CIC. Therefore the WPP transport cannot assume that pairing/HFP/A2DP automatically provides the RFCOMM channel required by Android Auto Wireless.

Implementation decision: use Combox as the only intended Bluetooth endpoint, but isolate it behind `combox_rfcomm_ops`. The application must bind this interface to a verified Combox/MOST service or a supported RFCOMM gateway. `combox_rfcomm_available()` deliberately fails closed with `COMBOX_BT_ENOTSUP` unless the actual backend confirms the Android Auto WPP SDP UUID. No USB Bluetooth dongle fallback is included. This keeps the architecture aligned with the user's requirement without fabricating a Combox API.

Evidence:
- BMW training material describes Combox Bluetooth audio via A2DP and remote control via AVRCP; it also documents multiple paired Bluetooth devices: https://5series.net/forums/attachments/f10-discussion-33/combox-info-pdf-here-107312/combox_tis-114857d1291278661#page=17
- Harman/Becker technical description identifies the Combox Bluetooth interface as its own radio/antenna connector and describes its board/connectivity: https://device.report/m/2ac2abb5f68b8220d198e42a01a25934fdd484a1106882ae297b991533d4d155
- WPP reference requires Bluetooth SDP/RFCOMM negotiation before Wi-Fi setup: https://github.com/mrmees/open-android-auto/blob/main/docs/channels/wifi-projection.md

Open engineering gate: prove whether this particular Combox software/vehicle integration exposes custom SDP + RFCOMM through a CIC-accessible MOST or internal service. If it does not, stock Combox firmware cannot be used as the WPP RFCOMM endpoint without additional firmware work; the project must not claim wireless AA works merely because HFP/A2DP pairing works.

## QNX network ABI correction and USB probe milestone (2026-12-30)

The target named in the existing CIC project is QNX Neutrino 6.3.2. The official
6.3.2 DDK documentation describes the legacy network-driver interface as
`io-net` with a `devn-*.so` module exporting `io_net_dll_entry`. It is therefore
incorrect to assume an `io-pkt` `devnp-*.so` ABI without first proving that the
CIC image actually runs `io-pkt`. QNX 6.3.2 documentation also lists `io-usb`
and USB manager modules (`devu-ehci.so`, etc.); the exact CIC USB stack and
headers still need confirmation from the target image.

A portable USB configuration-descriptor probe has been added under
`src/rtl8811au/usb_probe.*`. It validates the expected VID/PID and extracts
bulk IN/OUT endpoints from a vendor-specific interface. It is a host-tested
parser only: it does not enumerate hardware, claim an interface, upload
firmware, implement Realtek vendor requests, or register a network interface.
The descriptor layout in the unit test is synthetic and must not be treated as
the actual EW-7811UTC descriptor dump.

References:
- QNX 6.3.2 network driver loading and `devn-*`: https://www.qnx.org/developers/docs/6.3.2/neutrino/building/building_nto.html
- QNX 6.3.2 DDK `io_net_dll_entry`: https://www.qnx.com/developers/docs/6.3.2/ddk_en/network/writing.html
- QNX USB stack architecture / `libusbdi`: https://www.qnx.com/developers/docs/qnxeverywhere/com.qnx.doc.qpg/topic/driver_USB_background.html


## Incremental WPP stream parser milestone (2026-12-30)

`src/wpp/wpp_stream.*` adds a bounded byte-stream accumulator around the WPP
frame envelope decoder. It handles arbitrary read boundaries (including a
fragmented 4-byte header or payload) and dispatches multiple complete frames
received in one read. The callback receives a temporary view valid only during
the callback. This is a portable transport utility, not proof of the actual
RFCOMM/TCP framing on a target implementation; integration must be checked
against the selected WPP reference and captured protocol traffic.

The host test now covers a fragmented frame and two coalesced frames. It does
not validate protobuf payloads, encryption, or a live phone connection.
