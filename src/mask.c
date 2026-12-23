#include "aoi.h"
#include <string.h>

// Retain the original bytes of every unedited record, including undocumented sections.
// Supports both sanitized AOI markers and real VisionWorks ATI markers.
static const char prefix27_aoi[] = "AOI INSP DATA SENTENCE CODE";
static const char prefix27_ati[] = "ATI INSP DATA SENTENCE CODE";
_Static_assert(sizeof(prefix27_aoi) == 28 && sizeof(prefix27_ati) == 28, "AVD header length");

static bool match_prefix27(const u8 *p, bool *is_ati) {
    if (!memcmp(p, prefix27_aoi, 27)) {
        if (is_ati)
            *is_ati = false;
        return true;
    }
    if (!memcmp(p, prefix27_ati, 27)) {
        if (is_ati)
            *is_ati = true;
        return true;
    }
    return false;
}
int avd_layer_to_ctl(int layer_id) {
    switch (layer_id & 0xFF) {
        case 0:  return 1041; // PSR mask
        case 1:  return 1042; // PSR ptn mask
        case 2:  return 1043; // LPR
        case 3:  return 1044; // PSR mask II
        case 4:  return 1046; // E1
        case 5:  return 1047; // E2
        case 6:  return 1048; // E3
        case 7:  return 1049; // E4
        case 8:  return 1053; // PSR ptn mask II
        case 11: return 1639; // Morpholog
        case 12: return 2347; // ExtPM1
        case 13: return 2348; // ExtPM2
        case 14: return 2629; // E5
        case 15: return 2630; // E6
        case 16: return 2631; // E7
        case 17: return 2632; // E8
        case 18: return 2633; // E9
        case 19: return 2634; // E10
        case 20: return 2635; // E11
        case 21: return 2636; // E12
        case 22: return 2832; // Morpholog Area
        case 23: return 1641; // Bump SPM
        default: return 1041;
    }
}
int ctl_to_avd_layer(int ctl_id) {
    switch (ctl_id) {
        case 1041: return 0;
        case 1042: return 1;
        case 1043: return 2;
        case 1044: return 3;
        case 1046: return 4;
        case 1047: return 5;
        case 1048: return 6;
        case 1049: return 7;
        case 1053: return 8;
        case 1639: return 11;
        case 2347: return 12;
        case 2348: return 13;
        case 2629: return 14;
        case 2630: return 15;
        case 2631: return 16;
        case 2632: return 17;
        case 2633: return 18;
        case 2634: return 19;
        case 2635: return 20;
        case 2636: return 21;
        case 2832: return 22;
        case 1641: return 23;
        default:   return ctl_id >= 0 && ctl_id <= 31 ? ctl_id : 0;
    }
}
typedef struct {
    u8 *buf;
    size_t pos, end;
    bool bad;
} Reader;
static void *take(Reader *r, size_t n) {
    if (r->bad || n > r->end - r->pos) {
        r->bad = true;
        return NULL;
    }
    void *p = r->buf + r->pos;
    r->pos += n;
    return p;
}
static int i32(Reader *r) {
    int v = 0;
    void *p = take(r, 4);
    if (p)
        memcpy(&v, p, 4);
    return v;
}
static u8 u8_rd(Reader *r) {
    u8 *p = take(r, 1);
    return p ? *p : 0;
}
static int u16_rd(const u8 *p) {
    uint16_t v;
    memcpy(&v, p, 2);
    return (int)v;
}
static size_t marker(u8 *p, size_t pos, size_t end, int tag) {
    while (pos + 128 <= end) {
        u8 *h = memchr(p + pos, 'A', end - pos - 127);
        if (!h)
            break;
        if (h[27] == tag && match_prefix27(h, NULL))
            return h - p;
        pos = (size_t)(h - p) + 1;
    }
    return end;
}
static int version(Reader *r) {
    if (r->end - r->pos < 128 || memcmp(r->buf + r->pos, "VERSION CODE", 12))
        return -1;
    u8 *p = take(r, 128);
    if (!p)
        return -1;
    int i = 12, v = 0;
    while (i < 128 && p[i] == ' ')
        i++;
    while (i < 128 && p[i] >= '0' && p[i] <= '9' && v < 1000)
        v = v * 10 + p[i++] - '0';
    return v;
}
void mask_free(Masks *m) {
    for (int i = 0; i < m->n; i++)
        free(m->obj[i].reference);
    free(m->raw);
    free(m->spans);
    free(m->edge_pts);
    free(m->obj);
    *m = (Masks){0};
}
int mask_add(Masks *m, int bank, int mode, int layer, Box b, const int *args) {
    if (m->n >= MAX_OBJECTS || bank < 0 || bank >= 3 * MAX_PASSES || mode < 0 || mode >= 20)
        return -1;
    if (m->n == m->cap) {
        int n = min_i(MAX_OBJECTS, 2 * m->cap + 32);
        Object *a = realloc(m->obj, n * sizeof(Object));
        if (!a)
            return -1;
        m->cap = n;
        m->obj = a;
    }
    Object *o = m->obj + m->n;
    *o = (Object){.box = b, .bank = bank, .mode = mode, .layer = layer, .span = m->used};
    if (args)
        memcpy(o->arg, args, sizeof(o->arg));
    return m->n++;
}
bool add_span(Masks *m, Object *o, Span span) {
    if (m->used >= 16000000 || o->span + o->nspan != m->used || span.x0 > span.x1 ||
        !inside(o->box, span.x0, span.y) || !inside(o->box, span.x1, span.y))
        return false;
    if (m->used == m->alloc) {
        int capacity = min_i(16000000, m->used + m->used / 2 + 256);
        Span *next = realloc(m->spans, sizeof(Span) * capacity);
        if (!next)
            return false;
        m->spans = next;
        m->alloc = capacity;
    }
    m->spans[m->used++] = span;
    o->nspan++;
    return true;
}
static bool point_ok(int x) {
    return x >= -1000000 && x <= 1000000;
}
static bool read_shape(Reader *r, Masks *m, Object *o, int vh) {
    bool modern = r->end - r->pos >= 128 && match_prefix27(r->buf + r->pos, NULL);
    if (modern) {
        if (r->buf[r->pos + 27] != 100)
            return false;
        take(r, 128);
        if (version(r) > 0)
            i32(r);
        if (version(r) > 1)
            i32(r);
    }
    i32(r);
    i32(r);
    int x = i32(r), y = i32(r), n = i32(r);
    if (n < 0 || n > 1000000 || !point_ok(x) || !point_ok(y) || m->used > 16000000 - n)
        return false;
    take(r, 13);
    if (!modern)
        return take(r, n * 12) != NULL;
    u8 *data = take(r, n * 6);
    if (!data)
        return false;
    if (m->used + n > m->alloc) {
        int need = min_i(16000000, 2 * (m->used + n) + 256);
        Span *a = realloc(m->spans, need * sizeof(Span));
        if (!a)
            return false;
        m->alloc = need;
        m->spans = a;
    }
    for (int k = 0; k < n; k++) {
        const u8 *p = data + 2 * k;
        int rx0 = u16_rd(p), rx1 = u16_rd(p + 2 * n), ry = u16_rd(p + 4 * n);
        int sy = m->ati_format ? (y + ry) : (vh - y - ry);
        m->spans[m->used++] = (Span){x + rx0, x + rx1, sy};
    }
    o->nspan += n;
    return true;
}
static bool push_edge_pt(Masks *m, int x, int y) {
    if (m->edge_used >= 2000000)
        return false;
    if (m->edge_used == m->edge_alloc) {
        int next = min_i(2000000, m->edge_alloc * 2 + 1024);
        POINT *p = realloc(m->edge_pts, sizeof(POINT) * next);
        if (!p)
            return false;
        m->edge_pts = p;
        m->edge_alloc = next;
    }
    m->edge_pts[m->edge_used++] = (POINT){x, y};
    return true;
}
static void decode_upos_and_edges(Masks *m, int bank, size_t bstart, size_t bend) {
    // 1) CODE 0x0C (Unit position fiducial boxes, 0x14033A6F0)
    size_t c12 = marker(m->raw, bstart, bend, 12);
    if (c12 + 128 < bend) {
        Reader r = {m->raw, c12 + 128, bend};
        version(&r);
        int cnt = i32(&r);
        if (!r.bad && cnt > 0 && cnt <= 4096) {
            for (int j = 0; j < cnt; j++) {
                i32(&r);
                i32(&r);
                int f528 = i32(&r);
                int px0 = i32(&r), py0 = i32(&r), px1 = i32(&r), py1 = i32(&r);
                int fl = u8_rd(&r);
                if (r.bad)
                    break;
                int args[3] = {50, f528, fl};
                int idx = mask_add(m, bank, 0, 0, bounds(px0, py0, px1, py1), args);
                if (idx >= 0) {
                    m->obj[idx].uid = j + 1;
                    m->obj[idx].start = 1; // owned by raw CODE 0x0C
                }
            }
        }
    }
    // 2) CODE 0x0F (Edge line polylines: alignment holes, board frame, barcode)
    size_t c15 = marker(m->raw, bstart, bend, 15);
    if (c15 + 128 < bend) {
        Reader r = {m->raw, c15 + 128, bend};
        int n_a = i32(&r), n_b = i32(&r);
        if (!r.bad && n_a == 0 && n_b > 0 && n_b <= 1024) {
            if (version(&r) >= 1)
                take(&r, 16);
            take(&r, 16);
            for (int j = 0; j < n_b && !r.bad; j++) {
                int n_pts = i32(&r);
                if (r.bad || n_pts < 0 || n_pts > 65536)
                    break;
                int pt_off = m->edge_used;
                int ex0 = INT_MAX, ey0 = INT_MAX, ex1 = INT_MIN, ey1 = INT_MIN;
                for (int k = 0; k < n_pts; k++) {
                    int px = i32(&r), py = i32(&r);
                    if (r.bad || !push_edge_pt(m, px, py)) {
                        r.bad = true;
                        break;
                    }
                    ex0 = min_i(ex0, px);
                    ey0 = min_i(ey0, py);
                    ex1 = max_i(ex1, px);
                    ey1 = max_i(ey1, py);
                }
                if (r.bad)
                    break;
                int n_seg = i32(&r);
                if (r.bad || n_seg < 0 || n_seg > 65536)
                    break;
                take(&r, (size_t)n_seg * 17);
                if (version(&r) >= 0) {
                    int na = i32(&r);
                    if (na < 0)
                        break;
                    take(&r, (size_t)na * 8);
                    int nb = i32(&r);
                    if (nb < 0)
                        break;
                    take(&r, (size_t)nb * 8);
                }
                if (version(&r) >= 1) {
                    int nc = i32(&r);
                    if (nc < 0)
                        break;
                    take(&r, (size_t)nc * 8);
                }
                if (version(&r) >= 2)
                    take(&r, 4);
                if (version(&r) >= 3)
                    take(&r, 4);
                if (!r.bad && n_pts >= 2) {
                    int idx = mask_add(m, bank, 2, 1038, bounds(ex0, ey0, ex1, ey1), NULL);
                    if (idx >= 0) {
                        Object *o = &m->obj[idx];
                        o->uid = j + 1;
                        o->edge_pt_off = pt_off;
                        o->edge_pt_cnt = n_pts;
                        o->full_board = true;
                        o->start = 1; // owned by raw CODE 0x0F
                    }
                }
            }
        }
    }
}
static bool decode(Masks *m, int vh) {
    size_t roots[10], pos = 0;
    for (int j = 0; j < 9; j++) {
        roots[j] = marker(m->raw, pos, m->length, 10);
        if (roots[j] == m->length)
            return false;
        if (j == 0)
            match_prefix27(m->raw + roots[0], &m->ati_format);
        pos = roots[j] + 128;
    }
    roots[9] = m->length;
    for (int bank = 0; bank < 9; bank++) {
        size_t end = roots[bank + 1];
        if (m->ati_format)
            decode_upos_and_edges(m, bank, roots[bank] + 128, end);
        size_t base = marker(m->raw, roots[bank] + 128, end, 14);
        if (base + 144 > end)
            return false;
        m->countpos[bank] = base + 140;
        Reader r = {m->raw, base + 140, end};
        int count = i32(&r);
        if (count < 0 || count > 10000)
            return false;
        for (int u = 0; u < count; u++) {
            size_t start = r.pos;
            int uid = version(&r) > 0 ? i32(&r) : u;
            int g[3] = {0};
            if (version(&r) > 1)
                for (int i = 0; i < 3; i++)
                    g[i] = i32(&r);
            int ns = i32(&r), np = i32(&r);
            if (ns < 0 || ns > 100000 || np < 0 || np > 4096 || r.bad)
                return false;
            int x0 = INT_MAX, y0 = INT_MAX, x1 = INT_MIN, y1 = INT_MIN;
            for (int i = 0; i < np; i++) {
                int x = i32(&r), y = i32(&r);
                if (!point_ok(x) || !point_ok(y))
                    return false;
                if (!m->ati_format)
                    y = vh - y;
                x0 = min_i(x0, x);
                x1 = max_i(x1, x);
                y0 = min_i(y0, y);
                y1 = max_i(y1, y);
            }
            int f32_a = i32(&r);
            (void)i32(&r);
            if (version(&r) > 3)
                i32(&r);
            take(&r, 16);
            if (version(&r) > 4)
                take(&r, 1);
            int layer = m->ati_format ? avd_layer_to_ctl(f32_a & 0xFF) : g[0];
            int idx = mask_add(m, bank, 2, layer, np ? bounds(x0, y0, x1, y1) : (Box){0}, g);
            if (idx < 0 || r.bad)
                return false;
            Object *o = &m->obj[idx];
            o->uid = uid;
            o->full_board = m->ati_format && ((f32_a & 0x100) != 0);
            o->start = start;
            for (int s = 0; s < ns; s++)
                if (!read_shape(&r, m, o, vh))
                    return false;
            o->end = r.pos;
        }
        m->tail[bank] = r.pos;
    }
    return true;
}
static void header(u8 *p, int tag) {
    memset(p, 0, 128);
    memcpy(p, prefix27_aoi, 27);
    p[27] = (u8)tag;
}
bool mask_load(Masks *m, Str path, int vh) {
    mask_free(m);
    if (path && exists(path))
        m->raw = read_bytes(path, &m->length, 512u << 20);
    else {
        m->length = 9 * 5428;
        m->raw = calloc(1, m->length);
        if (m->raw)
            for (int j = 0; j < 9; j++) {
                u8 *p = m->raw + 5428 * j;
                header(p, 10);
                header(p + 128, 12);
                header(p + 260, 13);
                header(p + 392, 14);
                header(p + 536, 17);
            }
    }
    if (!m->raw || !decode(m, vh)) {
        mask_free(m);
        return false;
    }
    return true;
}
// Scale interval edges, including the exclusive right edge. Scaling each
// endpoint as an inclusive coordinate would introduce pinholes on expansion.
static int map_edge(int value, int src, int len, int dst, int size) {
    int relative = clamp(value - src - 2, 0, len - 4);
    return dst + 2 + (int)(((int64_t)relative * (size - 4) + (len - 4) / 2) / (len - 4));
}
int mask_remap(Masks *m, int source, Box dest, int layer, const int *args) {
    if (source < 0 || source >= m->n || dest.w <= 0 || dest.h <= 0)
        return -1;
    Object old = m->obj[source];
    Box b = old.box;
    if (old.removed)
        return -1;
    if (old.mode == 2 && (b.w < 6 || b.h < 6 || dest.w < 6 || dest.h < 6 || dest.w > 32765 || dest.h > 32764))
        return -1;
    int params[3];
    memcpy(params, args ? args : old.arg, sizeof(params));
    int idx = mask_add(m, old.bank, old.mode, layer, dest, params);
    if (idx < 0)
        return idx;
    m->obj[idx].disabled = old.disabled;
    m->obj[idx].reversed = old.reversed;
    if (!old.nspan)
        return idx;
    Object *next = &m->obj[idx];
    int before = m->used;
    for (int i = 0; i < old.nspan; i++) {
        Span s = m->spans[old.span + i];
        int x0 = map_edge(s.x0, b.x, b.w, dest.x, dest.w);
        int x1 = map_edge(s.x1 + 1, b.x, b.w, dest.x, dest.w);
        int y0 = map_edge(s.y, b.y, b.h, dest.y, dest.h);
        int y1 = map_edge(s.y + 1, b.y, b.h, dest.y, dest.h);
        if (x0 >= x1)
            continue;
        for (int y = y1 - 1; y >= y0; y--) {
            if (next->nspan >= 1000000 || !add_span(m, next, (Span){x0, x1 - 1, y}))
                goto fail;
        }
    }
    if (next->nspan)
        return idx;
fail:
    m->used = before;
    m->n--;
    return -1;
}
bool mask_hit(const Masks *m, const Object *o, int x, int y) {
    if (o->removed || !inside(o->box, x, y))
        return false;
    if (!o->nspan)
        return o->mode != 2 || (x >= o->box.x + 2 && y >= o->box.y + 2 && x < o->box.x + o->box.w - 2 &&
                                y < o->box.y + o->box.h - 2);
    for (int i = o->span; i < o->span + o->nspan; i++) {
        Span s = m->spans[i];
        if (y == s.y && x >= s.x0 && x <= s.x1)
            return true;
    }
    return false;
}
static void ver(FILE *f, int n) {
    char v[128] = {0};
    snprintf(v, sizeof(v), "VERSION CODE %d", n);
    fwrite(v, 1, 128, f);
}
#define PUT(...)                                                                                               \
    do {                                                                                                       \
        int data[] = {__VA_ARGS__};                                                                            \
        fwrite(data, 1, sizeof(data), f);                                                                      \
    } while (0)
static bool append(FILE *f, const Masks *m, const Object *o, int uid, int vh) {
    Box b = o->box;
    if (b.w < 6 || b.h < 6 || b.h - 4 > 32760 || b.w - 5 > 32760)
        return false;
    int x = b.x, x1 = x + b.w - 1;
    int y = m->ati_format ? b.y : (vh - b.y - b.h + 1);
    int y1 = m->ati_format ? (b.y + b.h - 1) : (vh - b.y);
    int f32_a = m->ati_format ? (ctl_to_avd_layer(o->layer) | (o->full_board ? 0x100 : 0)) : 0;
    ver(f, 1);
    PUT(uid);
    ver(f, 2);
    PUT(m->ati_format ? o->arg[0] : o->layer, o->arg[1], o->arg[2], 1, 4, x, y, x, y1, x1, y1, x1, y, f32_a, 0);
    ver(f, 4);
    PUT(0, 0, 0, 0, 0);
    ver(f, 5);
    fputc(0, f);
    u8 h[128] = {0};
    memcpy(h, m->ati_format ? prefix27_ati : prefix27_aoi, 27);
    h[27] = 100;
    fwrite(h, 1, 128, f);
    ver(f, 1);
    PUT(1);
    ver(f, 2);
    int n = o->nspan ? o->nspan : b.h - 4;
    int area = 0;
    if (o->nspan)
        for (int i = 0; i < n; i++) {
            Span s = m->spans[o->span + i];
            area += s.x1 - s.x0 + 1;
        }
    else
        area = (b.w - 4) * n;
    PUT(-1, x1 - 2, y1 - 2, x + 2, y + 2, n, 0, area, 0);
    fputc(0, f);
    for (int j = 0; j < 3; j++)
        for (int i = 0; i < n; i++) {
            uint16_t a = (uint16_t)(j == 0 ? 0 : j == 1 ? b.w - 5 : i);
            if (o->nspan) {
                Span s = m->spans[o->span + i];
                int rv = j == 0 ? (s.x0 - x - 2) : j == 1 ? (s.x1 - x - 2)
                                : m->ati_format ? (s.y - y - 2) : (vh - s.y - y - 2);
                a = (uint16_t)clamp(rv, 0, 65535);
            }
            fwrite(&a, 2, 1, f);
        }
    return !ferror(f);
}
bool mask_save(Masks *m, Str path, int vh) {
    if (!m->raw)
        return false;
    Path tmp;
    fmt(tmp, L"%ls.tmp", path);
    FILE *f = _wfopen(tmp, L"wb");
    if (!f)
        return false;
    size_t pos = 0;
    bool ok = true;
    for (int j = 0; j < 9 && ok; j++) {
        int count = 0, uid = 0;
        for (int i = 0; i < m->n; i++) {
            Object *o = m->obj + i;
            if (o->bank != j || o->mode != 2 || o->edge_pt_cnt > 0)
                continue;
            if (!o->removed)
                count++;
            uid = max_i(uid, o->uid);
        }
        if (count > 10000 || uid > INT_MAX - count) {
            ok = false;
            break;
        }
        fwrite(m->raw + pos, 1, m->countpos[j] - pos, f);
        PUT(count);
        for (int i = 0; i < m->n && ok; i++) {
            Object *o = m->obj + i;
            if (o->bank != j || o->mode != 2 || o->edge_pt_cnt > 0 || o->removed)
                continue;
            if (o->start > 1)
                fwrite(m->raw + o->start, 1, o->end - o->start, f);
            else
                ok = append(f, m, o, ++uid, vh);
        }
        pos = m->tail[j];
    }
    fwrite(m->raw + pos, 1, m->length - pos, f);
    if (ferror(f))
        ok = false;
    if (fclose(f))
        ok = false;
    if (ok && MoveFileExW(tmp, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        return true;
    DeleteFileW(tmp);
    return false;
}

// Convert a hand-painted binary mask to runs in bottom-to-top file order.
// Keep the polygon border unpainted, just like a rectangular CODE 0x64 record.
int mask_bitmap(Masks *m, int bank, int layer, Box roi, const Image *im, int threshold) {
    if (!im->data || roi.w != im->w || roi.h != im->h || roi.w < 6 || roi.h < 6 || roi.w > 32765 ||
        roi.h > 32764)
        return -1;
    int before = m->used;
    for (int y = roi.h - 3; y >= 2; y--) {
        const u8 *row = im->data + y * im->w;
        int x = 2;
        while (x < roi.w - 2) {
            while (x < roi.w - 2 && row[x] < threshold)
                x++;
            int x0 = x;
            while (x < roi.w - 2 && row[x] >= threshold)
                x++;
            if (x == x0)
                continue;
            if (m->used - before >= 1000000 || m->used >= 16000000)
                goto fail;
            if (m->used >= m->alloc) {
                int n = min_i(16000000, m->alloc * 2 + 256);
                Span *p = realloc(m->spans, n * sizeof(Span));
                if (!p)
                    goto fail;
                m->spans = p;
                m->alloc = n;
            }
            m->spans[m->used++] = (Span){roi.x + x0, roi.x + x - 1, roi.y + y};
        }
    }
    if (m->used == before)
        return -1;
    int index = mask_add(m, bank, 2, layer, roi, NULL);
    if (index < 0)
        goto fail;
    m->obj[index].span = before;
    m->obj[index].nspan = m->used - before;
    return index;
fail:
    m->used = before;
    return -1;
}
