#include "fscan.h"

#include <arpa/inet.h>
#include <errno.h>
#include <netinet/ip.h>
#include <netinet/ip_icmp.h>
#include <stdio.h>
#include <poll.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

static uint16_t icmp_checksum(void *buf, int len) {
    uint32_t sum = 0;
    uint16_t *w = buf;
    while (len > 1) {
        sum += *w++;
        len -= 2;
    }
    if (len == 1) {
        sum += *(uint8_t *)w;
    }
    sum = (sum >> 16) + (sum & 0xffff);
    sum += sum >> 16;
    return (uint16_t)(~sum);
}

int fscan_icmp_alive(uint32_t host, int timeout_ms, char *proto_out, size_t proto_len) {
    if (proto_out && proto_len > 0) {
        snprintf(proto_out, proto_len, "icmp");
    }

    int sock = socket(AF_INET, SOCK_RAW, IPPROTO_ICMP);
    if (sock < 0) {
        return -1;
    }

    struct timeval tv;
    tv.tv_sec = timeout_ms / 1000;
    tv.tv_usec = (timeout_ms % 1000) * 1000;
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));

    char packet[64];
    memset(packet, 0, sizeof(packet));
    struct icmphdr *icmp = (struct icmphdr *)packet;
    icmp->type = ICMP_ECHO;
    icmp->code = 0;
    icmp->un.echo.id = (uint16_t)getpid();
    icmp->un.echo.sequence = 1;
    icmp->checksum = 0;
    icmp->checksum = icmp_checksum(icmp, 8 + 56);

    struct sockaddr_in dst;
    memset(&dst, 0, sizeof(dst));
    dst.sin_family = AF_INET;
    dst.sin_addr.s_addr = htonl(host);

    if (sendto(sock, packet, 8 + 56, 0, (struct sockaddr *)&dst, sizeof(dst)) < 0) {
        close(sock);
        return 0;
    }

    char buf[512];
    struct pollfd pfd = {.fd = sock, .events = POLLIN};
    int rc = poll(&pfd, 1, timeout_ms);
    if (rc <= 0) {
        close(sock);
        return 0;
    }

    ssize_t n = recv(sock, buf, sizeof(buf), 0);
    close(sock);
    if (n < (ssize_t)(sizeof(struct iphdr) + sizeof(struct icmphdr))) {
        return 0;
    }
    struct iphdr *ip = (struct iphdr *)buf;
    int iphdr_len = ip->ihl * 4;
    if (n < iphdr_len + (ssize_t)sizeof(struct icmphdr)) {
        return 0;
    }
    struct icmphdr *reply = (struct icmphdr *)(buf + iphdr_len);
    return reply->type == ICMP_ECHOREPLY ? 1 : 0;
}