# Build status — 2026-12-30

## Verified in this environment

- Native CMake Release configure/build: PASS.
- Native CMake Release CTest: PASS (1/1).
- Native CMake Debug + AddressSanitizer/UndefinedBehaviorSanitizer CTest: PASS (1/1).
- Release test configuration was corrected: `NDEBUG` previously removed `assert()` expressions, including test calls with side effects. The test target now compiles with `-UNDEBUG` under GCC/Clang.

## Not built / not verified

- QNX SH-4 cross-compile: NOT RUN. Neither Docker/Podman nor `qnx6-sh4-gcc` is installed in this build environment.
- No SH-4 ELF, QNX shared object, `devn` network driver, installer, or CIC flash package was produced.
- No real RTL8811AU USB enumeration, firmware upload, radio initialization, Wi-Fi AP, TLS, WPP protobuf negotiation, or Android Auto session is implemented or hardware-tested.
- Combox WPP SDP/RFCOMM support remains unverified; the adapter deliberately fails closed without a real backend.

## Deployment instruction

Do not copy or load this source package onto the CIC as firmware. It is a source-code engineering checkpoint only. The next required build environment is the QNX SH-4 toolchain, followed by ABI validation against the exact CIC image and bench hardware testing.
