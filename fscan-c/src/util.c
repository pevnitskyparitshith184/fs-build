#include "fscan.h"

#include <arpa/inet.h>
#include <stdio.h>
#include <string.h>

void fscan_u32_to_str(uint32_t host, char *buf, size_t len) {
    struct in_addr a;
    a.s_addr = htonl(host);
    snprintf(buf, len, "%s", inet_ntoa(a));
}