# QNX 6.3 / SH-4 cross-build

The project now has a cross-build path based on `ubis/qnx6-sh4-toolchain`:

- target triple: `sh-unknown-nto-qnx6.3.0`
- little-endian SH-4, compiler configured for SH-4A/M4 class CPU
- GCC 13.5.0 and binutils 2.42, supplied as a Docker image
- QNX-style sysroot and link stubs, including `libsocket` and `libusbdi`

Run from the repository root:

```sh
./scripts/build-qnx-sh4.sh
```

The result is a static archive of the portable protocol code plus a small QNX/POSIX
socket-descriptor adapter. This is a cross-compile milestone, **not** a loadable
`devn` network driver and not proof that the code runs on the CIC image.

## Important gaps

1. The toolchain README says QNX 6.3.0, while the CIC image/version and its ABI still
   need confirmation on the actual head unit.
2. The sysroot is a reconstructed/minimal sysroot with headers, startup code, linker
   scripts and link stubs. It is not a full vendor Momentics SDK.
3. `sys/usbdi.h` and `libusbdi` availability alone do not provide a complete USB
   driver implementation. The actual USBDI API surface and CIC USB host stack must
   be validated against the target image and hardware.
4. No RTL8811AU firmware, Realtek HAL, USB control-transfer implementation, network
   driver registration, `io-net` integration, Wi-Fi AP or TLS session is included.
5. The QNX socket adapter expects an already-connected descriptor. It does not open,
   configure, or secure a socket itself. Nonblocking EAGAIN/EINTR is mapped to the
   transport's retry status.

Do not load anything into the car's CIC until it has been built, inspected and tested
on a spare bench unit with a recovery path.
