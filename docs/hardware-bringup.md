# Hardware bring-up plan (bench only)

This is a gated checklist, not a claim that the adapter or Combox currently works.

## Gate 0 — preserve a known-good baseline

- Record CIC hardware part number, software/I-level, bootloader and exact MMI build.
- Back up the current CIC storage and known-good AAPlugin files.
- Keep a spare CIC/bench harness available. Do not start with the car's only working head unit.
- Record the EW-7811UTC label, hardware revision and USB descriptors from a known-good Linux host.

## Gate 1 — collect evidence without changing the CIC

- Capture `lsusb -v` for the exact adapter and save the complete descriptor tree.
- Record VID/PID, `bcdDevice`, configuration count, interface/alternate settings, endpoint addresses/types/max packet sizes and power descriptor.
- Capture kernel driver binding and firmware filename on a supported Linux host.
- Extract the exact Edimax GPL archive; record archive checksum, source version, chipset directory, firmware files and notices.
- Do not infer firmware or register sequences from the marketing name alone.

## Gate 2 — establish the CIC ABI

- Identify the actual QNX image version and available `io-usb` / USB manager modules.
- Confirm installed headers and symbols for `libusbdi`; compile a minimal enumerator with the actual SH-4 toolchain.
- Determine whether the network stack is `io-net` or another runtime. Inspect the running image instead of assuming `io-pkt`.
- Confirm memory limits, endianness, alignment requirements and available crypto/TLS libraries.

## Gate 3 — USB enumeration only

- Implement a QNX-specific backend separately from the portable descriptor parser.
- Enumerate and match the exact VID/PID and hardware revision.
- Log configuration/interface/endpoint descriptors; do not send vendor requests yet.
- Confirm clean detach/re-attach and error handling before attempting firmware upload.

## Gate 4 — chipset initialization and network path

- Port only from the exact licensed vendor source and preserve notices.
- Implement firmware loading, power-on sequence, register initialization, TX/RX and shutdown.
- First prove stable device initialization and packet I/O on the bench.
- Only then integrate with the QNX network stack and test AP mode, channel/regulatory behavior, WPA2, DHCP and routing.

## Gate 5 — Wireless Android Auto transport

- Prove whether this exact Combox software exposes the WPP SDP UUID and a CIC-accessible RFCOMM byte stream. HFP/A2DP pairing is not proof.
- If that gate fails, stop and document the limitation; do not fake a Combox RFCOMM implementation.
- Implement the actual WPP protobuf schemas and message sequence from a protocol reference.
- Implement phone-to-head-unit Wi-Fi setup, TCP and TLS, then adapt the existing CIC AA transport boundary.
- Verify audio, microphone, input, reconnect, sleep/wake and long-duration behavior.

## Required evidence for a hardware-success claim

A report must include the exact hardware/software versions, raw descriptor dump, boot logs, driver logs, test phone/Android version, reproducible steps and results. A host CI pass or synthetic descriptor fixture is not hardware validation.

## Portable TCP transport adapter

`src/net/aa_tcp_transport.*` now provides a platform-neutral nonblocking byte-stream adapter. It owns WPP frame serialization and incremental receive parsing, while the platform backend supplies `read`, `write`, and `close` callbacks. A zero-byte write means would-block and preserves the pending frame for a later `flush`; a zero-byte read means orderly stream closure. The adapter deliberately does not create sockets, resolve addresses, configure Wi-Fi, or implement TLS. Those must be supplied by a backend verified against the exact QNX image and its available socket/TLS libraries.

The host test uses a mock socket that forces short writes and a would-block condition. This verifies buffering semantics only; it is not evidence that a CIC QNX socket backend exists or works.
