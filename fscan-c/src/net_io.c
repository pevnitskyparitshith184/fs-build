#include "fscan.h"

#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <poll.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

int fscan_tcp_dialog(const char *ip_str, uint16_t port, int timeout_ms, const void *sendbuf, size_t sendlen,
                     char *recvbuf, size_t recvlen) {
    if (!recvbuf || recvlen < 2) {
        return -1;
    }
    recvbuf[0] = '\0';

    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        return -1;
    }

    int flags = fcntl(fd, F_GETFL, 0);
    if (flags >= 0) {
        (void)fcntl(fd, F_SETFL, flags | O_NONBLOCK);
    }

    struct sockaddr_in sa;
    memset(&sa, 0, sizeof(sa));
    sa.sin_family = AF_INET;
    sa.sin_port = htons(port);
    if (inet_pton(AF_INET, ip_str, &sa.sin_addr) != 1) {
        close(fd);
        return -1;
    }

    if (connect(fd, (struct sockaddr *)&sa, sizeof(sa)) != 0 && errno != EINPROGRESS) {
        close(fd);
        return -1;
    }

    struct pollfd pfd = {.fd = fd, .events = POLLOUT};
    if (poll(&pfd, 1, timeout_ms) <= 0) {
        close(fd);
        return -1;
    }
    int so_error = 0;
    socklen_t slen = sizeof(so_error);
    getsockopt(fd, SOL_SOCKET, SO_ERROR, &so_error, &slen);
    if (so_error != 0) {
        close(fd);
        return -1;
    }

    if (sendbuf && sendlen > 0) {
        ssize_t sent = send(fd, sendbuf, sendlen, 0);
        if (sent < 0) {
            close(fd);
            return -1;
        }
    }

    pfd.events = POLLIN;
    if (poll(&pfd, 1, timeout_ms) <= 0) {
        close(fd);
        return 0;
    }

    ssize_t n = recv(fd, recvbuf, recvlen - 1, 0);
    close(fd);
    if (n <= 0) {
        return 0;
    }
    recvbuf[n] = '\0';
    return (int)n;
}