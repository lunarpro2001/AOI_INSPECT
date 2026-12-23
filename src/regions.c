#include "aoi.h"
#include <string.h>

// Offline measurements for tools whose controls and units are known but
// whose equipment-specific classifier is absent from the clean-room spec.
static int gv_slot(const Recipe *r, int side) {
    int gv = side == 1 && r->gv[1] ? r->gv[1] : r->gv[0];
    int configured = number(r, 286, 1149, 0);
    return side == 0 && configured > 0 ? clamp(configured, 1, 255) : gv;
}

// A section qualifies when it contains a single uninterrupted run of the
// requested width. Multiple small specks cannot pass as one wide trace.
static void continuity(const Recipe *r, const Image *im, int p, Results *out, const Object *o, Box b, int ref) {
    bool across_y = (b.w >= b.h) != o->reversed;
    int sections = across_y ? b.w : b.h, depth = across_y ? b.h : b.w;
    int ratio = o->mode == 6 ? 100 : clamp(o->arg[0], 1, 100);
    int width = o->mode == 6 ? 1 : max_i(1, o->arg[1]);
    bool dark = o->mode == 12 || (o->mode == 9 && (o->layer == 1160 || o->layer == 1162));
    if (o->mode == 9 && o->layer == 1161 && r->gv[1])
        ref = r->gv[1];
    int passed = 0, longest = 0, start = 0, gap = 0;
    for (int line = 0; line < sections; line++) {
        if (SDL_AtomicGet(&app.cancel))
            return;
        int run = 0;
        const u8 *base = im->data + (size_t)(b.y + (across_y ? 0 : line)) * im->w + b.x + (across_y ? line : 0);
        int stride = across_y ? im->w : 1;
        for (int k = 0; k < depth; k++) {
            run = ((base[(size_t)k * stride] < ref) == dark) ? run + 1 : 0;
            if (run >= width)
                break;
        }
        if (run >= width) {
            passed++;
            gap = 0;
        } else if (++gap > longest) {
            longest = gap;
            start = line - gap + 1;
        }
    }
    if (passed * 100LL >= sections * (int64_t)ratio)
        return;
    Box defect = across_y ? (Box){b.x + start, b.y, longest, b.h} : (Box){b.x, b.y + start, b.w, longest};
    record_defect(r, out, p, defect,
                  (int64_t)(sections - passed) * width > INT_MAX ? INT_MAX
                                                                 : (int)((int64_t)(sections - passed) * width),
                  o->mode == 6    ? 6
                  : o->mode == 12 ? 8
                                  : 7);
}

typedef struct {
    int count;
    Box box;
} Coverage;
static Coverage extent(const Image *im, Box b, int ref) {
    int x0 = b.w, y0 = b.h, x1 = -1, y1 = -1, n = 0;
    for (int y = 0; y < b.h; y++) {
        if (SDL_AtomicGet(&app.cancel))
            return (Coverage){0};
        const u8 *row = im->data + (size_t)(b.y + y) * im->w + b.x;
        for (int x = 0; x < b.w; x++) {
            if (row[x] >= ref)
                continue;
            n++;
            x0 = min_i(x0, x);
            x1 = max_i(x1, x);
            y0 = min_i(y0, y);
            y1 = y;
        }
    }
    if (!n)
        return (Coverage){0};
    return (Coverage){n, {b.x + x0, b.y + y0, x1 - x0 + 1, y1 - y0 + 1}};
}
bool measure_slot(const Recipe *r, const Image *im, int side, Box b, int *width, int *height) {
    if (!im->data || b.x < 0 || b.y < 0 || b.w < 1 || b.h < 1 || b.x > im->w - b.w || b.y > im->h - b.h)
        return false;
    Coverage c = extent(im, b, gv_slot(r, side));
    if (!c.count)
        return false;
    *width = c.box.w;
    *height = c.box.h;
    return true;
}
static void slot(const Recipe *r, const Image *im, int p, Results *out, const Object *o, Box b) {
    int side = out->side, tol = side == 1 ? 169 : 286;
    Coverage c = extent(im, b, gv_slot(r, side));
    int level = clamp(number(r, side == 1 ? 164 : 287, 1133, 1), 1, 100);
    bool present = c.count > 0 && c.count * 100LL >= (int64_t)c.box.w * c.box.h * level;
    bool absent = (o->options & REGION_ABSENT) != 0;
    if (present == absent) {
        record_defect(r, out, p, b, c.count, absent ? 10 : 8);
        return;
    }
    if (!present)
        return;
    int shift = number(r, tol, 1150, 0);
    double dx = c.box.x - b.x + (c.box.w - b.w) * .5, dy = c.box.y - b.y + (c.box.h - b.h) * .5;
    if (shift > 0 && hypot(dx, dy) > shift) {
        record_defect(r, out, p, c.box, c.count, 9);
        return;
    }
    if (o->options & REGION_DIMENSION) {
        int tolerance = clamp(number(r, tol, 2206, 0), 0, 100);
        if (o->arg[0] <= 0 || o->arg[1] <= 0 ||
            llabs((int64_t)c.box.w - o->arg[0]) * 100 > o->arg[0] * (int64_t)tolerance ||
            llabs((int64_t)c.box.h - o->arg[1]) * 100 > o->arg[1] * (int64_t)tolerance)
            record_defect(r, out, p, b, c.count, 7);
    }
}

// Foreground and background are checked independently. A missing punch
// must not be hidden by the more numerous background samples.
static void punch(const Recipe *r, const Image *im, int p, Results *out, const Object *o, int ref) {
    if (!o->reference) {
        fmt(out->error, L"Channel %d: teach the Punch reference before inspection.", p);
        return;
    }
    const Alignment *a = out->alignment + p;
    int total[2] = {0}, good[2] = {0};
    Box mismatch = {0}, b = o->box;
    for (int k = 0; k < REF_N; k++) {
        int x = b.x + (2 * (k % REF_SIZE) + 1) * b.w / (2 * REF_SIZE);
        int y = b.y + (2 * (k / REF_SIZE) + 1) * b.h / (2 * REF_SIZE);
        int u, v;
        aligned_point(a, x, y, &u, &v);
        int fg = o->reference[k] < ref;
        total[fg]++;
        if ((unsigned)u < (unsigned)im->w && (unsigned)v < (unsigned)im->h && (sample(im, u, v) < ref) == fg) {
            good[fg]++;
            continue;
        }
        u = clamp(u, 0, im->w - 1);
        v = clamp(v, 0, im->h - 1);
        mismatch = !mismatch.w
                       ? (Box){u, v, 1, 1}
                       : bounds(min_i(u, mismatch.x), min_i(v, mismatch.y),
                                max_i(u, mismatch.x + mismatch.w - 1), max_i(v, mismatch.y + mismatch.h - 1));
    }
    for (int fg = 1; fg >= 0; fg--) {
        int id = (o->layer == 1160 ? 3723 : 3721) + 1 - fg;
        int configured = out->side == 1 ? number(r, 164, id, 0) : 0;
        int level = clamp(configured > 0 ? configured : o->arg[1 - fg], 0, 100);
        if (100 * good[fg] < level * total[fg]) {
            record_defect(r, out, p, mismatch, total[fg] - good[fg], fg ? 8 : 10);
            break;
        }
    }
}

// Sliding binary square filter. Each output tile includes a halo wide
// enough for both passes, so a seam cannot split a component.
static bool binary_filter(u8 *bits, u8 *tmp, int w, int h, int radius, bool dilate) {
    if (!radius)
        return true;
    int limit = dilate ? 1 : 2 * radius + 1;
    for (int y = 0; y < h; y++) {
        if (SDL_AtomicGet(&app.cancel))
            return false;
        const u8 *src = bits + (size_t)y * w;
        u8 *dst = tmp + (size_t)y * w;
        int count = 0;
        for (int x = -radius; x < w; x++) {
            if (x + radius < w)
                count += src[x + radius];
            if (x > radius)
                count -= src[x - radius - 1];
            if (x >= 0)
                dst[x] = count >= limit;
        }
    }
    int *columns = calloc((size_t)w, sizeof(int));
    if (!columns)
        return false;
    for (int y = -radius; y < h; y++) {
        if (SDL_AtomicGet(&app.cancel)) {
            free(columns);
            return false;
        }
        const u8 *add = y + radius < h ? tmp + (size_t)(y + radius) * w : NULL;
        const u8 *drop = y > radius ? tmp + (size_t)(y - radius - 1) * w : NULL;
        u8 *dst = y >= 0 ? bits + (size_t)y * w : NULL;
        for (int x = 0; x < w; x++) {
            columns[x] += (add ? add[x] : 0) - (drop ? drop[x] : 0);
            if (dst)
                dst[x] = columns[x] >= limit;
        }
    }
    free(columns);
    return true;
}
static void contamination(const Recipe *r, const Image *im, int p, Results *out, const Object *o, Box b) {
    int threshold = clamp(o->arg[0], 0, 255);
    int erode = o->arg[1], dilate = o->arg[2];
    if ((unsigned)erode > 64 || (unsigned)dilate > 64) {
        COPY(out->error, L"Zero Paint: use an erosion/dilation radius between 0 and 64 pixels.");
        return;
    }
    bool bright =
        (o->options & REGION_CONFIGURED) ? !!(o->options & REGION_BRIGHT) : number(r, 5014, 1022, 0) != 0;
    int halo = erode + dilate, tile = min_i(b.h, max_i(1, (4 << 20) / b.w));
    size_t size = (size_t)b.w * min_i(tile + 2 * halo, b.h);
    u8 *bits = malloc(size), *tmp = halo ? malloc(size) : NULL;
    if (!bits || (halo && !tmp))
        goto fail;
    int x0 = b.w, y0 = b.h, x1 = -1, y1 = -1, count = 0;
    for (int pos = 0; pos < b.h; pos += tile) {
        if (SDL_AtomicGet(&app.cancel))
            break;
        int first = max_i(0, pos - halo), end = min_i(b.h, pos + tile), rows = min_i(b.h, end + halo) - first;
        for (int j = 0; j < rows; j++) {
            const u8 *src = im->data + (size_t)(b.y + first + j) * im->w + b.x;
            u8 *dst = bits + (size_t)j * b.w;
            for (int x = 0; x < b.w; x++)
                dst[x] = bright ? src[x] >= threshold : src[x] <= threshold;
        }
        if (!binary_filter(bits, tmp, b.w, rows, erode, false) ||
            !binary_filter(bits, tmp, b.w, rows, dilate, true))
            goto fail;
        for (int y = pos; y < end; y++) {
            const u8 *row = bits + (size_t)(y - first) * b.w;
            for (int x = 0; x < b.w; x++)
                if (row[x]) {
                    count++;
                    x0 = min_i(x0, x);
                    x1 = max_i(x1, x);
                    y0 = min_i(y0, y);
                    y1 = y;
                }
        }
    }
    if (count && !SDL_AtomicGet(&app.cancel))
        record_defect(r, out, p, (Box){b.x + x0, b.y + y0, x1 - x0 + 1, y1 - y0 + 1}, count, bright ? 5 : 1);
    free(bits);
    free(tmp);
    return;
fail:
    free(bits);
    free(tmp);
    if (!SDL_AtomicGet(&app.cancel))
        COPY(out->error, L"Zero Paint: insufficient memory for the filter.");
}
void inspect_region(const Recipe *r, const Image *im, int p, Results *out, const Object *o, Box b, int ref) {
    switch (o->mode) {
        case 6:
        case 9:
        case 12:
            continuity(r, im, p, out, o, b, ref);
            break;
        case 14:
            contamination(r, im, p, out, o, b);
            break;
        case 16:
            slot(r, im, p, out, o, b);
            break;
        case 19:
            punch(r, im, p, out, o, ref);
            break;
    }
}
int column_at(const Recipe *r, int bank, int x, int y, const Alignment *a) {
    if (a && a->hits) {
        if (a->degrees) {
            double dx = x - a->tx, dy = y - a->ty;
            x = (int)lround(dx * a->cosine + dy * a->sine);
            y = (int)lround(dy * a->cosine - dx * a->sine);
        } else {
            x -= a->dx;
            y -= a->dy;
        }
    }
    for (int i = r->masks.n - 1; i >= 0; i--) {
        const Object *o = r->masks.obj + i;
        if (o->mode != 18 || o->bank != bank || o->disabled || o->removed || !inside(o->box, x, y))
            continue;
        int n = clamp(o->arg[0], 1, min_i(1024, o->box.w));
        int col = (int)((int64_t)(x - o->box.x) * n / o->box.w);
        return o->reversed ? n - col : col + 1;
    }
    return 0;
}
