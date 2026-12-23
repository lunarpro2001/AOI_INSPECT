#include "aoi.h"
#include <string.h>

// Lightweight Win32 Named Pipe client connecting to the original VisionWorks
// hook bridge (\\.\pipe\VisionWorksMCP) for side-by-side parity verification.
#define VW_HOOK_PIPE L"\\\\.\\pipe\\VisionWorksMCP"

static void json_escape_w(Str src, char *dst, int cap) {
    int n = 0;
    for (int i = 0; src && src[i] && n + 7 < cap; i++) {
        uint16_t ch = (uint16_t)src[i];
        if (ch == '"' || ch == '\\') {
            dst[n++] = '\\';
            dst[n++] = (char)ch;
        } else if (ch >= 32 && ch < 127) {
            dst[n++] = (char)ch;
        } else {
            n += snprintf(dst + n, cap - n, "\\u%04x", (unsigned)ch);
        }
    }
    dst[n] = 0;
}

static bool pipe_call(const char *req, char *resp, int cap) {
    if (!req || !resp || cap < 16)
        return false;
    resp[0] = 0;
    if (!WaitNamedPipeW(VW_HOOK_PIPE, 250))
        return false;
    HANDLE h = CreateFileW(VW_HOOK_PIPE, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
    if (h == INVALID_HANDLE_VALUE)
        return false;
    DWORD len = (DWORD)strlen(req), written = 0, got = 0;
    bool ok = WriteFile(h, req, len, &written, NULL) && written == len;
    if (ok) {
        int total = 0;
        while (total < cap - 1) {
            if (!ReadFile(h, resp + total, (DWORD)(cap - 1 - total), &got, NULL) || !got)
                break;
            total += (int)got;
            if (memchr(resp, '\n', (size_t)total))
                break;
        }
        resp[total] = 0;
        ok = total > 0;
    }
    CloseHandle(h);
    return ok;
}

static bool io_engine_bridge_ping(wchar_t *out_title, int cap) {
    char resp[4096];
    if (!pipe_call("{\"cmd\":\"ping\"}\n", resp, LEN(resp)))
        return false;
    if (out_title && cap > 0) {
        int n = MultiByteToWideChar(CP_UTF8, 0, resp, -1, out_title, cap);
        if (n <= 0)
            out_title[0] = 0;
    }
    return strstr(resp, "\"ok\":true") != NULL || strstr(resp, "\"ok\": true") != NULL;
}

static bool io_engine_bridge_run_parity(const Recipe *r, int side, int *out_defects, wchar_t *out_msg, int cap) {
    if (out_defects)
        *out_defects = -1;
    if (!r || !r->opened) {
        if (out_msg && cap > 0)
            swprintf(out_msg, (size_t)cap, L"No recipe opened");
        return false;
    }
    char resp[4096], req[2048], path_esc[1400];
    Path full = {0};
    if (*r->source)
        fmt(full, L"%ls%ls", r->source, r->ati_format ? L".ati" : L".rcp");
    json_escape_w(full, path_esc, LEN(path_esc));
    if (!io_engine_bridge_ping(NULL, 0)) {
        if (out_msg && cap > 0)
            swprintf(out_msg, (size_t)cap, L"VisionWorksMCP pipe offline");
        return false;
    }
    if (*full) {
        snprintf(req, LEN(req), "{\"cmd\":\"open_model\",\"path\":\"%s\"}\n", path_esc);
        pipe_call(req, resp, LEN(resp));
    }
    int cmd_side = side == 2 ? 2 : (1 - side);
    snprintf(req, LEN(req), "{\"cmd\":\"inspect\",\"side\":%d}\n", cmd_side);
    if (!pipe_call(req, resp, LEN(resp))) {
        if (out_msg && cap > 0)
            swprintf(out_msg, (size_t)cap, L"VisionWorksMCP inspect failed");
        return false;
    }
    const char *dp = strstr(resp, "\"defects\"");
    if (dp) {
        dp = strchr(dp, ':');
        if (dp && out_defects)
            *out_defects = atoi(dp + 1);
    }
    if (out_msg && cap > 0)
        MultiByteToWideChar(CP_UTF8, 0, resp, -1, out_msg, cap);
    return true;
}
void aoi_bridge_register_host(AoiHost *h) {
    h->engine_bridge_ping = io_engine_bridge_ping;
    h->engine_bridge_run_parity = io_engine_bridge_run_parity;
}
