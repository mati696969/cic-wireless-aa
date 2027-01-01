#include <stdio.h>
#include <stdint.h>
#include <unistd.h>
#include <sys/utsname.h>

static void check_path(const char *path)
{
    printf("path %-20s %s\n", path, access(path, F_OK) == 0 ? "present" : "absent");
}

int main(void)
{
    struct utsname u;
    const uint16_t endian_probe = 1;

    puts("CIC Wireless AA - read-only platform probe");
    puts("No files are modified; no services are started.");
    printf("pointer_size=%u long_size=%u endian=%s\n",
           (unsigned)sizeof(void *), (unsigned)sizeof(long),
           (*(const uint8_t *)&endian_probe) ? "little" : "big");

    if (uname(&u) == 0) {
        printf("sysname=%s\n", u.sysname);
        printf("nodename=%s\n", u.nodename);
        printf("release=%s\n", u.release);
        printf("version=%s\n", u.version);
        printf("machine=%s\n", u.machine);
    } else {
        puts("uname=unavailable");
    }

    check_path("/dev/usb");
    check_path("/dev/io-net");
    check_path("/dev/io-pkt");
    check_path("/dev/bt");
    check_path("/dev/ser1");
    return 0;
}
