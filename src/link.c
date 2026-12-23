#include "aoi.h"
#include <ws2tcpip.h>
#include <string.h>

// The GDD specifies command numbers but not wire framing. The offline adapter
// uses one decimal command and optional arguments per CRLF-terminated line.
static struct Peer {
    SOCKET socket;
    Uint64 timeout;
    char buf[1024];
    int len;
    bool connecting;
} peers[2] = {{INVALID_SOCKET}, {INVALID_SOCKET}};
static bool started;
static void log_line(Str msg) {
    if (!number(&R, 134, 1022, 1))
        return;
    SYSTEMTIME t;
    GetLocalTime(&t);
    wchar_t row[1400];
    fmt(row, L"%04dy%02dm%02dd(%02dh%02dm%02d) - %.1100ls\r\n", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute,
        t.wSecond, msg);
    if (wcslen(app.tcp_log) + wcslen(row) >= LEN(app.tcp_log))
        *app.tcp_log = 0;
    wcscat(app.tcp_log, row);
    Dialog *d = find_dialog(134);
    if (d)
        SetDlgItemTextW(d->hwnd, 1035, app.tcp_log);
    Path file;
    fmt(file, L"%ls\\History\\TCPHistory-%04dy%02dm%02dd.txt", app.work, t.wYear, t.wMonth, t.wDay);
    FILE *f = _wfopen(file, L"ab, ccs=UTF-8");
    if (f) {
        fputws(row, f);
        fclose(f);
    }
}
static void disconnect(struct Peer *p) {
    if (p->socket != INVALID_SOCKET)
        closesocket(p->socket);
    *p = (struct Peer){.socket = INVALID_SOCKET};
}
static void io_link_close(void) {
    for (int i = 0; i < 2; i++)
        disconnect(&peers[i]);
    if (started) {
        WSACleanup();
        started = false;
    }
}
static void io_link_open(void) {
    link_close();
    WSADATA data;
    if (WSAStartup(MAKEWORD(2, 2), &data)) {
        status(L"Initialization failure of TCP socket");
        return;
    }
    started = true;
    bool any = false;
    for (int i = 0; i < 2; i++) {
        const int octet[2][4] = {{1013, 1014, 1015, 1016}, {1020, 1021, 1023, 1024}};
        int port = number(&R, 116, 1001 + i, 0);
        DWORD addr = 0;
        for (int k = 0; k < 4; k++)
            addr = (addr << 8) | clamp(number(&R, 116, octet[i][k], 0), 0, 255);
        if (!addr || port < 1 || port > 65535)
            continue;
        struct sockaddr_in target = {.sin_family = AF_INET, .sin_port = htons((u_short)port)};
        target.sin_addr.s_addr = htonl(addr);
        struct Peer *p = &peers[i];
        p->socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (p->socket == INVALID_SOCKET)
            continue;
        u_long on = 1;
        ioctlsocket(p->socket, FIONBIO, &on);
        int rc = connect(p->socket, (struct sockaddr *)&target, sizeof(target));
        if (rc && WSAGetLastError() != WSAEWOULDBLOCK) {
            disconnect(p);
            log_line(L"Client socket reconnection failed.");
            continue;
        }
        p->connecting = true;
        p->timeout = SDL_GetTicks64() + 3500;
        any = true;
    }
    status(any ? L"TCP reconnect  |  Offline text protocol"
               : L"Configure Handler or Buddy IP and port in TCP connect window.");
    log_line(app.status);
}
static bool io_link_send(int id) {
    struct Peer *p = peers;
    if (p->socket == INVALID_SOCKET || p->connecting)
        return false;
    char line[256];
    int n = snprintf(line, sizeof(line), "%d %d %d %d %d\r\n", id, app.side, app.results.n, app.results.blocks,
                     (int)app.img[V.active].mean);
    if (send(p->socket, line, n, 0) != n) {
        log_line(L"Send failed.");
        return false;
    }
    wchar_t msg[280];
    fmt(msg, L"<<-- %hs", line);
    log_line(msg);
    return true;
}
static void incoming(char *line) {
    wchar_t msg[1120];
    fmt(msg, L"-->> %hs", line);
    log_line(msg);
    int id, arg = 0;
    if (sscanf(line, "%d%d", &id, &arg) < 1)
        return;
    if (id == 1) {
        command(32932);
        link_send(1);
        return;
    }
    if (app.job)
        return;
    switch (id) {
        case 0:
            command(32931);
            link_send(0);
            break;
        case 6:
        case 62:
            if (R.demo >= 0)
                start_job(clamp(arg, 0, 2), 0);
            break;
        case 7:
            link_send(7);
            break;
        case 14:
        case 59:
        case 120:
            link_send(validate(&R, app.side) ? 101 : 36);
            break;
        case 34:
            focus_defect(arg);
            break;
        case 37:
            start_job(2, 0);
            break;
        case 54:
            start_job(clamp(arg, 0, 2), 0);
            break;
        case 56:
            open_dialog(296, 0);
            break;
        case 58: {
            Dialog *d = find_dialog(296);
            if (d)
                DestroyWindow(d->hwnd);
            break;
        }
        case 102:
            start_job(1, 1);
            break;
        case 110:
            if (arg >= 1 && arg <= 5)
                link_send(57);
            else
                link_send(32);
            break;
        default:
            log_line(L"No offline command binding.");
            break;
    }
}
static void io_link_poll(void) {
    if (!started)
        return;
    for (int i = 0; i < 2; i++) {
        struct Peer *p = peers + i;
        if (p->socket == INVALID_SOCKET)
            continue;
        if (p->connecting) {
            WSAPOLLFD fd = {p->socket, POLLWRNORM, 0};
            if (WSAPoll(&fd, 1, 0) <= 0 && SDL_GetTicks64() < p->timeout)
                continue;
            if (!(fd.revents & POLLWRNORM) || (fd.revents & (POLLERR | POLLHUP))) {
                disconnect(p);
                log_line(L"Client socket reconnection failed.");
                status(L"TCP reconnect failed.");
                continue;
            }
            p->connecting = false;
            status(i ? L"Buddy connected." : L"Handler connected.");
            log_line(app.status);
        }
        char buf[1024];
        int n = recv(p->socket, buf, sizeof(buf), 0);
        if (n < 0 && WSAGetLastError() == WSAEWOULDBLOCK)
            continue;
        if (n <= 0) {
            disconnect(p);
            log_line(L"TCP disconnected.");
            if (!i)
                app.auto_run = false;
            continue;
        }
        for (int j = 0; j < n; j++) {
            if (buf[j] == '\n') {
                p->buf[p->len] = 0;
                incoming(p->buf);
                p->len = 0;
            } else if (p->len < 1023 && buf[j] != '\r')
                p->buf[p->len++] = buf[j];
            else if (p->len >= 1023) {
                disconnect(p);
                log_line(L"Command too long.");
                break;
            }
        }
    }
}
// The layout labels edit 1695 as the multiline startup script and 1696 as
// the single command. Keep the latter transient to avoid replaying user input.
static bool io_serial_fields(Dialog *d, bool save) {
    const int ids[] = {1695, 1697, 1698};
    const Str files[] = {L"RS232.txt", L"RS232PAD.txt", L"RS232PSR.txt"};
    Path file;
    path_join(file, app.sandbox, L"RS232.ini");
    wchar_t port[16];
    if (save) {
        int32_t delay = field_int(d, 2172);
        GetDlgItemTextW(d->hwnd, 9001, port, LEN(port));
        if (delay < 0 || delay > 60000 || !write_bytes(file, &delay, 4) ||
            !WritePrivateProfileStringW(L"Serial", L"Port", port, app.settings))
            return false;
    } else {
        size_t n = 0;
        u8 *raw = read_bytes(file, &n, 4);
        int32_t delay = 0;
        if (raw && n == 4)
            memcpy(&delay, raw, 4);
        free(raw);
        set_int(d, 2172, clamp(delay, 0, 60000));
        GetPrivateProfileStringW(L"Serial", L"Port", L"COM1", port, LEN(port), app.settings);
        SetDlgItemTextW(d->hwnd, 9001, port);
    }
    for (int i = 0; i < LEN(ids); i++) {
        path_join(file, app.sandbox, files[i]);
        wchar_t text[4097];
        if (save) {
            char bytes[16392];
            GetDlgItemTextW(d->hwnd, ids[i], text, LEN(text));
            int size =
                WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, text, -1, bytes, LEN(bytes), NULL, NULL);
            if (size < 1 || !write_bytes(file, bytes, (size_t)size - 1))
                return false;
        } else if (exists(file)) {
            size_t n;
            u8 *bytes = read_bytes(file, &n, 16392);
            if (!bytes)
                return false;
            int len = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, (char *)bytes, -1, text, LEN(text));
            if (!len)
                len = MultiByteToWideChar(949, 0, (char *)bytes, -1, text, LEN(text));
            free(bytes);
            if (!len)
                return false;
            SetDlgItemTextW(d->hwnd, ids[i], text + (*text == 0xfeff));
        }
    }
    return true;
}
static void io_serial_send(Str port, Str text, int delay) {
    if (_wcsnicmp(port, L"COM", 3) || !port[3] || wcsspn(port + 3, L"0123456789") != wcslen(port + 3) ||
        !*text) {
        status(L"Com Port Error");
        return;
    }
    wchar_t path[120];
    fmt(path, L"\\\\.\\%ls", port);
    HANDLE h = CreateFileW(path, GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
    if (h == INVALID_HANDLE_VALUE) {
        status(L"Com Port Error");
        return;
    }
    DCB state = {.DCBlength = sizeof(state)};
    COMMTIMEOUTS timeout = {.WriteTotalTimeoutConstant = 500};
    if (!GetCommState(h, &state) || !SetCommTimeouts(h, &timeout)) {
        CloseHandle(h);
        status(L"Cannot Configure Communication Port");
        return;
    }
    char bytes[16392];
    int len = WideCharToMultiByte(CP_UTF8, 0, text, -1, bytes, LEN(bytes), NULL, NULL);
    bool ok = len > 1;
    int start = 0;
    for (int i = 0; ok && i < len - 1; i++)
        if (bytes[i] == '\n' || i == len - 2) {
            DWORD sent = 0, count = i - start + 1;
            ok = WriteFile(h, bytes + start, count, &sent, NULL) && sent == count;
            start = i + 1;
            if (start < len - 1)
                SDL_Delay(clamp(delay, 0, 500));
        }
    CloseHandle(h);
    status(ok ? L"Commands written to port." : L"Cannot Write to Port");
}
void aoi_link_register_host(AoiHost *h) {
    h->link_open = io_link_open;
    h->link_close = io_link_close;
    h->link_send = io_link_send;
    h->link_poll = io_link_poll;
    h->serial_fields = io_serial_fields;
    h->serial_send = io_serial_send;
}
