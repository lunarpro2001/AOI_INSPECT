#include "aoi.h"
#include <string.h>

// Use only an ephemeral loopback listener. The test does not touch external hardware.
bool test_link(FILE *logfile) {
    WSADATA ws;
    if (WSAStartup(MAKEWORD(2, 2), &ws))
        return false;
    bool ok = false;
    SOCKET server = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP), client = INVALID_SOCKET;
    struct sockaddr_in addr = {.sin_family = AF_INET, .sin_addr = {.S_un.S_addr = htonl(INADDR_LOOPBACK)}};
    int len = sizeof(addr);
    if (server == INVALID_SOCKET || bind(server, (struct sockaddr *)&addr, sizeof(addr)) ||
        getsockname(server, (struct sockaddr *)&addr, &len) || listen(server, 1))
        goto done;
    set_number(&R, 116, 1013, 127);
    set_number(&R, 116, 1016, 1);
    set_number(&R, 116, 1001, ntohs(addr.sin_port));
    link_open();
    WSAPOLLFD fd = {server, POLLRDNORM, 0};
    if (WSAPoll(&fd, 1, 1000) <= 0)
        goto done;
    client = accept(server, NULL, NULL);
    if (client == INVALID_SOCKET)
        goto done;
    link_poll();
    if (send(client, "1", 1, 0) != 1)
        goto done;
    link_poll();
    if (send(client, "4\r\n", 3, 0) != 3)
        goto done;
    fd = (WSAPOLLFD){client, POLLRDNORM, 0};
    for (int t = 0; t < 40; t++) {
        link_poll();
        if (WSAPoll(&fd, 1, 10) > 0)
            break;
    }
    char response[100] = {0};
    if (!(fd.revents & POLLRDNORM) || recv(client, response, 99, 0) <= 0 || strncmp(response, "36 ", 3))
        goto done;
    fprintf(logfile, "TCP loopback: split command 14, response %s", response);
    ok = true;
done:
    link_close();
    if (server != INVALID_SOCKET)
        closesocket(server);
    if (client != INVALID_SOCKET)
        closesocket(client);
    WSACleanup();
    return ok;
}
