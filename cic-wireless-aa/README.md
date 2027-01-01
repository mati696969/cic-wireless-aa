# CIC Wireless Android Auto (research scaffold)

Experimental engineering scaffold for investigating wireless Android Auto on BMW CIC HIGH (SH-4 / QNX target) using an Edimax EW-7811UTC USB Wi-Fi adapter (`7392:A812`, RTL8811AU family) and the vehicle's OEM BMW Combox as the intended Bluetooth endpoint.

> **Not a working driver. Not a flashable CIC package. Not hardware validated.** This repository currently contains portable C components and synthetic host tests only. It does not contain a QNX USB/WLAN driver, a functioning Wi-Fi stack/AP, a verified Combox RFCOMM backend, TLS, or a complete Android Auto host implementation.

## Current contents

- USB VID/PID identity matching for `7392:A812`.
- Portable USB configuration/interface/endpoint descriptor parser with synthetic fixtures.
- Generic WPP frame envelope codec and message ID constants.
- Incremental WPP stream parser for fragmented and coalesced TCP/RFCOMM reads.
- Android Auto transport state model.
- Platform-neutral nonblocking TCP adapter with partial-write buffering and incremental WPP receive parsing.
- Combox RFCOMM adapter interface that fails closed unless a verified backend is provided.
- Research notes and explicit porting gates.

## Target architecture

```text
Android phone
  |-- Bluetooth WPP negotiation --> BMW OEM Combox (backend not verified)
  `-- Wi-Fi / TCP / TLS ----------> Edimax RTL8811AU -> QNX network integration
                                                  |
                                           Android Auto session
                                                  |
                                             CIC HIGH / HMI
```

The Combox is an intended integration point, not a confirmed WPP-capable Bluetooth endpoint. Stock HFP/A2DP support does not establish that it exposes the custom SDP/RFCOMM service required by Wireless Android Auto. The project must verify this before relying on it.

## Host build and tests

Requirements: CMake 3.10+, a C99 compiler, and CTest.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

GitHub Actions runs this portable host build on pushes and pull requests. A green CI run validates only the portable code and synthetic test fixtures; it says nothing about QNX ABI compatibility or physical hardware operation.

## TCP adapter boundary

The portable TCP adapter in `src/net/aa_tcp_transport.*` accepts platform callbacks for byte-stream read/write/close. It handles partial writes, would-block on transmit, and incremental WPP receive parsing. It does not open a socket, configure Wi-Fi, or establish TLS. A first QNX/POSIX socket-descriptor adapter now exists in `src/platform/qnx6/`; it wraps an already-connected descriptor and is not yet validated on the CIC image.

## Protocol notes

The WPP frame envelope represented here is `[uint16_be payload_length][uint16_be message_type][payload]`. The payload is not a complete protobuf implementation. Wireless Android Auto requires Bluetooth service discovery/negotiation, Wi-Fi credential exchange, a Wi-Fi connection, and then the TCP/TLS projection session. Do not treat this frame codec as a complete WPP or Android Auto implementation.

## QNX cross-build

A cross-build path targets `sh-unknown-nto-qnx6.3.0` using the public Docker toolchain at [ubis/qnx6-sh4-toolchain](https://github.com/ubis/qnx6-sh4-toolchain). Run `./scripts/build-qnx-sh4.sh` to produce a static SH-4 archive. This is a compile target for portable code, not a loadable WLAN driver. The toolchain sysroot targets QNX 6.3.0; compatibility with the CIC's reported 6.3.2 runtime remains to be verified. See [docs/qnx6-sh4-port.md](docs/qnx6-sh4-port.md).

## QNX porting gates

1. Obtain and inspect the exact Edimax GPL source archive and identify the correct RTL8811AU code path, firmware, USB tables, register sequences, and license obligations.
2. Confirm the exact QNX image, USB stack/API and headers on the target CIC. The target is believed to be QNX 6.3.2 / SH-4, but the exact runtime environment must be verified.
3. Implement and test a QNX USB backend using the APIs actually present in the CIC image.
4. Port the Realtek HAL, firmware loading, MAC/BB/RF initialization, TX/RX and power management.
5. Choose and implement one network integration boundary compatible with the actual QNX image; do not assume `io-net` versus `io-pkt` without evidence.
6. Implement a complete Wi-Fi AP/security/network configuration path.
7. Verify whether the OEM Combox can expose the required WPP SDP/RFCOMM service through a supported CIC interface. If not, revise the Bluetooth architecture rather than faking support.
8. Implement WPP protobuf messages and the TCP/TLS Android Auto transport, then integrate with the existing CIC AA implementation.
9. Bench-test on a spare CIC with serial/log capture before any in-car deployment.

## Safety and scope

This is infotainment research only. Do not use it to change safety-critical vehicle systems. Keep the existing known-good CIC software intact and test modifications on a bench unit. See [SECURITY.md](SECURITY.md) and [CONTRIBUTING.md](CONTRIBUTING.md).

## License

No repository-wide license has been selected yet. Do not assume that vendor code or firmware may be redistributed. Preserve all upstream notices and review the exact GPL archive terms before importing code. Until a license is added, all rights are reserved for the original project files.

## Latest engineering increment

- USB descriptor parser now rejects inconsistent configuration lengths and malformed descriptor boundaries, and selects a complete vendor-specific interface with bulk IN/OUT endpoints.
- Host tests cover malformed/truncated descriptors, WPP short/zero-length frames, transport-state transitions, and Combox fail-closed/open/close behavior.
- `docs/hardware-bringup.md` defines the staged bench-validation plan and the evidence required before claiming hardware support.
- Optional host sanitizers: `cmake -S . -B build-asan -DCIC_ENABLE_SANITIZERS=ON`, then build and run CTest.

The QNX socket adapter and SH-4 cross-build path are scaffolding only. No RTL8811AU QNX driver or real adapter/Combox integration has been implemented or hardware-tested.
