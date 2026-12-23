#include "aoi.h"
#include <string.h>

// The reference is sampled at pixel centres in the teaching image. Store
// samples outside AVD so a position edit never changes a vendor mask block.
static int axis(int offset, int length, int k) {
    return offset + ((2 * k + 1) * length) / (2 * REF_SIZE);
}
bool teach_reference(Object *o, const Image *im) {
    Box b = o->box;
    if (!im->data || b.w < 5 || b.h < 5 || b.x < 0 || b.y < 0 || b.w > im->w - b.x || b.h > im->h - b.y)
        return false;
    u8 *grid = malloc(REF_N);
    if (!grid)
        return false;
    int low = 255, high = 0;
    for (int y = 0; y < REF_SIZE; y++)
        for (int x = 0; x < REF_SIZE; x++) {
            int gv = sample(im, axis(b.x, b.w, x), axis(b.y, b.h, y));
            low = min_i(low, gv);
            high = max_i(high, gv);
            grid[REF_SIZE * y + x] = (u8)gv;
        }
    if (o->mode != 19 && high - low < 12) {
        free(grid);
        return false;
    }
    free(o->reference);
    o->reference = grid;
    return true;
}
static double clamp_d(double v, double lo, double hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}
static bool locate(const Object *o, const Image *im, int radius, Alignment *hit) {
    Box b = o->box;
    int left = max_i(-radius, -b.x), right = min_i(radius, im->w - b.x - b.w);
    int top = max_i(-radius, -b.y), bottom = min_i(radius, im->h - b.y - b.h);
    if (left > right || top > bottom)
        return false;
    int offset[REF_N], sum = 0, squares = 0;
    for (int i = 0; i < REF_N; i++) {
        int a = o->reference[i];
        sum += a;
        squares += a * a;
        offset[i] = axis(0, b.w, i % REF_SIZE) + im->w * axis(0, b.h, i / REF_SIZE);
    }
    double energy = (double)squares * REF_N - (double)sum * sum;
    if (energy <= 0)
        return false;
    // Zero-mean normalized correlation is invariant to uniform gain and bias.
    double best = -1;
    int distance = INT_MAX;
    for (int dy = top; dy <= bottom; dy++) {
        if (SDL_AtomicGet(&app.cancel))
            return false;
        for (int dx = left; dx <= right; dx++) {
            const u8 *base = im->data + (size_t)(b.y + dy) * im->w + b.x + dx;
            int sum2 = 0, squares2 = 0, prod = 0;
            for (int j = 0; j < REF_N; j++) {
                int v = base[offset[j]];
                sum2 += v;
                squares2 += v * v;
                prod += v * o->reference[j];
            }
            double n = (double)squares2 * REF_N - (double)sum2 * sum2;
            if (n <= 0)
                continue;
            double score = ((double)prod * REF_N - (double)sum2 * sum) / sqrt(energy * n);
            int d = dx * dx + dy * dy;
            if (score > best + 1e-7 || (fabs(score - best) < 1e-7 && d < distance)) {
                best = score;
                distance = d;
                hit->dx = dx;
                hit->dy = dy;
                hit->confidence = score;
            }
        }
    }
    double sub_x = 0.0, sub_y = 0.0;
    if (best > -1.0 && hit->dx > left && hit->dx < right && hit->dy > top && hit->dy < bottom) {
        int bx = hit->dx, by = hit->dy;
        double sc[4] = {0};
        const int oxs[4] = {-1, 1, 0, 0}, oys[4] = {0, 0, -1, 1};
        for (int s = 0; s < 4; s++) {
            const u8 *base = im->data + (size_t)(b.y + by + oys[s]) * im->w + b.x + bx + oxs[s];
            int sum2 = 0, squares2 = 0, prod = 0;
            for (int j = 0; j < REF_N; j++) {
                int v = base[offset[j]];
                sum2 += v;
                squares2 += v * v;
                prod += v * o->reference[j];
            }
            double n = (double)squares2 * REF_N - (double)sum2 * sum2;
            sc[s] = n > 0 ? ((double)prod * REF_N - (double)sum2 * sum) / sqrt(energy * n) : best;
        }
        double denom_x = sc[0] - 2.0 * best + sc[1];
        double denom_y = sc[2] - 2.0 * best + sc[3];
        if (fabs(denom_x) > 1e-6)
            sub_x = clamp_d(0.5 * (sc[0] - sc[1]) / denom_x, -0.5, 0.5);
        if (fabs(denom_y) > 1e-6)
            sub_y = clamp_d(0.5 * (sc[2] - sc[3]) / denom_y, -0.5, 0.5);
    }
    hit->tx = (double)hit->dx + sub_x;
    hit->ty = (double)hit->dy + sub_y;
    int min_score = o->mode == 13 ? 50 : clamp(o->arg[0], 1, 100);
    return best + 1e-7 >= min_score * .01;
}
typedef struct {
    double x, y, dx, dy, quality;
} Landmark;
typedef struct {
    double c, s, tx, ty, error, quality;
    uint32_t inliers;
    int count;
} Fit;
static void consider(const Landmark *pts, int n, Fit f, Fit *best) {
    for (int i = 0; i < n; i++) {
        const Landmark *p = pts + i;
        double ex = (f.c - 1) * p->x - f.s * p->y + f.tx - p->dx;
        double ey = f.s * p->x + (f.c - 1) * p->y + f.ty - p->dy;
        if (fabs(ex) > 2.001 || fabs(ey) > 2.001)
            continue;
        f.error += ex * ex + ey * ey;
        f.quality += p->quality;
        f.count++;
        f.inliers |= UINT32_C(1) << i;
    }
    if (f.count > best->count ||
        (f.count == best->count && (f.quality > best->quality + 1e-7 ||
                                    (fabs(f.quality - best->quality) < 1e-7 && f.error < best->error - 1e-7))))
        *best = f;
}
bool align_pass(const Recipe *r, const Image *im, int bank, Alignment *out) {
    *out = (Alignment){.cosine = 1.};
    int radius = clamp(number(r, 114, 1096, 24), 0, 128);
    Landmark pts[32];
    int n = 0;
    for (int i = 0; i < r->masks.n && out->anchors < LEN(pts); i++) {
        const Object *o = &r->masks.obj[i];
        if (o->removed || o->disabled || o->bank != bank)
            continue;
        if (o->mode != 0 && o->mode != 10 && o->mode != 13)
            continue;
        Object temp_obj = *o;
        bool auto_ref = false;
        if (!temp_obj.reference) {
            if (!r->ati_format || !teach_reference(&temp_obj, im))
                continue;
            auto_ref = true;
        }
        out->anchors++;
        Alignment m = {0};
        if (locate(&temp_obj, im, radius, &m)) {
            Box b = o->box;
            pts[n++] = (Landmark){b.x + (b.w - 1) * .5, b.y + (b.h - 1) * .5, m.dx, m.dy, m.confidence};
        }
        if (auto_ref)
            free(temp_obj.reference);
    }
    if (!out->anchors)
        return true;
    // Test all translation and two-point rigid hypotheses. This is bounded
    // by 32 anchors and does not depend on random seeds or thread order.
    Fit fit = {0};
    for (int i = 0; i < n; i++) {
        Landmark a = pts[i];
        consider(pts, n, (Fit){.c = 1, .tx = a.dx, .ty = a.dy}, &fit);
        for (int j = 0; j < i; j++) {
            Landmark b = pts[j];
            double x = b.x - a.x, y = b.y - a.y, dx = x + b.dx - a.dx, dy = y + b.dy - a.dy;
            double l = hypot(x, y), len = hypot(dx, dy);
            if (l < 32 || fabs(l - len) > 4)
                continue;
            double c = (x * dx + y * dy) / (l * len), s = (x * dy - y * dx) / (l * len);
            if (c <= 0)
                continue;
            consider(
                pts, n,
                (Fit){
                    .c = c, .s = s, .tx = a.dx + (1 - c) * a.x + s * a.y, .ty = a.dy - s * a.x + (1 - c) * a.y},
                &fit);
        }
    }
    if (fit.count * 2 <= out->anchors)
        return false;
    out->hits = fit.count;
    out->confidence = fit.quality / fit.count;
    // Least squares fit of rotation around the inlier centroid. With
    // coincident markers, pure translation is the only observable motion.
    double cx = 0, cy = 0, dx = 0, dy = 0;
    for (int i = 0; i < n; i++)
        if (fit.inliers & (UINT32_C(1) << i)) {
            cx += pts[i].x;
            cy += pts[i].y;
            dx += pts[i].dx;
            dy += pts[i].dy;
        }
    cx /= fit.count;
    cy /= fit.count;
    dx /= fit.count;
    dy /= fit.count;
    double dot = 0, cross = 0, spread = 0;
    for (int i = 0; i < n; i++)
        if (fit.inliers & (UINT32_C(1) << i)) {
            double x = pts[i].x - cx, y = pts[i].y - cy;
            double u = x + pts[i].dx - dx, v = y + pts[i].dy - dy;
            spread += x * x + y * y;
            dot += x * u + y * v;
            cross += x * v - y * u;
        }
    out->dx = (int)lround(dx);
    out->dy = (int)lround(dy);
    if (spread >= 512. && dot > 0 && fabs(cross) > .00001) {
        double len = hypot(dot, cross);
        out->cosine = dot / len;
        out->sine = cross / len;
        out->degrees = atan2(cross, dot) * (180. / M_PI);
        out->tx = dx + (1 - out->cosine) * cx + out->sine * cy;
        out->ty = dy - out->sine * cx + (1 - out->cosine) * cy;
    } else {
        out->tx = out->dx;
        out->ty = out->dy;
    }
    return true;
}
static Box clipped(const Image *im, Box b, Alignment shift) {
    b = aligned_box(b, &shift);
    int x = clamp(b.x, 0, im->w), y = clamp(b.y, 0, im->h);
    return (Box){x, y, clamp(b.x + b.w - x, 0, im->w - x), clamp(b.y + b.h - y, 0, im->h - y)};
}
static int reading(const Image *im, Box b, int col, int row, bool transpose) {
    return sample(im, b.x + (transpose ? row : col), b.y + (transpose ? col : row));
}
static int crossings(const Image *im, Box b, int ref, bool transpose) {
    int w = transpose ? b.h : b.w, h = transpose ? b.w : b.h;
    int count = 0;
    for (int s = 1; s <= 3; s++) {
        int y = h * s / 4;
        int prev = reading(im, b, 0, y, transpose) >= ref;
        for (int x = 1; x < w; x++) {
            int bright = reading(im, b, x, y, transpose) >= ref;
            count += prev != bright;
            prev = bright;
        }
    }
    return count;
}

// Measure the narrowest interior line and spacing on every scanline.
// The axis with more transitions is the cross-section of the lead group.
static void leads(const Recipe *r, const Image *im, int p, Results *out, const Object *o, Box b, int ref) {
    bool transpose = (crossings(im, b, ref, true) > crossings(im, b, ref, false)) != o->reversed;
    int width = transpose ? b.h : b.w, height = transpose ? b.w : b.h;
    int run[2] = {0}, longest[2] = {0}, max_width[2] = {0};
    int64_t sum[2] = {0};
    int limit = clamp(number(r, 232, 2295, 2), 0, height);
    int target[] = {o->arg[2], o->arg[1]};
    double tolerance[] = {.01 * clamp(number(r, 232, 2294, 0), 0, 100),
                          .01 * clamp(number(r, 232, 2293, 0), 0, 100)};
    if (target[0] <= 0 && target[1] <= 0)
        return;
    out->has_checks = true;
    for (int y = 0; y < height; y++) {
        if (SDL_AtomicGet(&app.cancel))
            return;
        int smallest[] = {INT_MAX, INT_MAX};
        int start = 0, bright = reading(im, b, 0, y, transpose) >= ref;
        for (int x = 1; x < width; x++) {
            int v = reading(im, b, x, y, transpose) >= ref;
            if (v == bright)
                continue;
            if (start > 0)
                smallest[bright] = min_i(smallest[bright], x - start);
            bright = v;
            start = x;
        }
        for (int c = 0; c < 2; c++) {
            int w = smallest[c] == INT_MAX ? 0 : smallest[c];
            max_width[c] = max_i(max_width[c], w);
            sum[c] += w;
            run[c] = (w < target[c] * (1. - tolerance[c])) ? run[c] + 1 : 0;
            longest[c] = max_i(longest[c], run[c]);
        }
    }
    for (int c = 0; c < 2; c++) {
        if (target[c] <= 0)
            continue;
        double average = (double)sum[c] / height;
        bool absolute = max_width[c] < target[c];
        bool consecutive = longest[c] > limit;
        bool relative = average < target[c] * (1. - tolerance[c]);
        if (absolute || consecutive || relative)
            record_defect(r, out, p, b, longest[c], c ? (!max_width[c] ? 2 : 3) : 0);
    }
}
static void hole(const Recipe *r, const Image *im, int p, Results *out, Box b, int diameter, int ref) {
    int size = 0, x0 = b.w, x1 = 0, y0 = b.h, y1 = 0;
    int64_t sx = 0, sy = 0;
    for (int y = 0; y < b.h; y++) {
        if (SDL_AtomicGet(&app.cancel))
            return;
        const u8 *row = im->data + (size_t)(b.y + y) * im->w + b.x;
        for (int x = 0; x < b.w; x++) {
            if (row[x] >= ref)
                continue;
            sx += x;
            sy += y;
            size++;
            x0 = min_i(x, x0);
            y0 = min_i(y, y0);
            x1 = max_i(x, x1);
            y1 = max_i(y, y1);
        }
    }
    if (!size || min_i(x1 - x0 + 1, y1 - y0 + 1) < max_i(1, diameter)) {
        record_defect(r, out, p, b, size, 8);
        return;
    }
    double dx = (double)sx / size - (b.w - 1) * .5, dy = (double)sy / size - (b.h - 1) * .5;
    int limit = clamp(number(r, 114, 1096, max_i(2, diameter / 4)), 0, 100000);
    if (hypot(dx, dy) > limit)
        record_defect(r, out, p, b, size, 9);
}
static void pattern(const Recipe *r, const Image *im, int p, Results *out, Box b, const Object *o) {
    int ref = clamp(o->arg[0], 1, 255);
    bool transpose = (crossings(im, b, ref, true) > crossings(im, b, ref, false)) != o->reversed;
    int w = transpose ? b.h : b.w, h = transpose ? b.w : b.h;
    int max_width = 0, run = 0, longest = 0;
    bool dark = o->options & REGION_CONFIGURED ? !!(o->options & REGION_DARK) : number(r, 5004, 1148, 0) != 0;
    for (int y = 0; y < h; y++) {
        if (SDL_AtomicGet(&app.cancel))
            return;
        int width = 0;
        bool any = false;
        for (int x = 0; x < w; x++) {
            if ((reading(im, b, x, y, transpose) < ref) == dark) {
                any = true;
                width++;
                max_width = max_i(width, max_width);
            } else
                width = 0;
        }
        run = any ? 0 : run + 1;
        longest = max_i(run, longest);
    }
    if (longest >= max_i(1, o->arg[2]))
        record_defect(r, out, p, b, longest, 6);
    else if (o->arg[1] > 0 && max_width > o->arg[1])
        record_defect(r, out, p, b, max_width, 7);
}
void inspect_features(const Recipe *r, const Image *im, int p, Results *out) {
    int ref = out->side == 1 && r->gv[1] ? r->gv[1] : r->gv[0];
    for (int i = 0; i < r->masks.n && !out->overflow; i++) {
        if (SDL_AtomicGet(&app.cancel))
            return;
        const Object *o = r->masks.obj + i;
        if (o->removed || o->disabled || o->bank != bank_for(out->side, p) || o->mode == 2)
            continue;
        Box b = clipped(im, o->box, out->alignment[p]);
        if (!b.w || !b.h) {
            if (o->mode == 15 && number(r, 114, 1026, 0)) {
                fmt(out->error, L"Channel %d: Data Matrix region outside image.", p);
                return;
            }
            continue;
        }
        switch (o->mode) {
            case 1:
            case 17:
                leads(r, im, p, out, o, b, ref);
                break;
            case 3:
            case 8:
                out->has_checks = true;
                hole(r, im, p, out, b, o->arg[0], ref);
                break;
            case 4:
                out->has_checks = true;
                pattern(r, im, p, out, b, o);
                break;
            case 6:
            case 9:
            case 12:
            case 14:
            case 16:
            case 19:
                out->has_checks = true;
                inspect_region(r, im, p, out, o, b, ref);
                if (*out->error)
                    return;
                break;
            case 15: {
                if (!number(r, 114, 1026, 0))
                    break;
                if (out->reads >= MAX_CODES) {
                    COPY(out->error, L"Too many Data Matrix regions in this inspection.");
                    return;
                }
                MatrixRead *code = out->codes + out->reads;
                code->pass = p;
                code->customer = !!o->arg[0];
                code->box = b;
                if (!read_matrix(im, b, code->text)) {
                    fmt(out->error, L"Channel %d: Data Matrix unreadable at X %d, Y %d.", p, b.x, b.y);
                    return;
                }
                if (number(r, 114, 3702, 0)) {
                    int start = clamp(number(r, 114, 3982, 0), 0, CODE_LENGTH - 1);
                    int length = clamp(number(r, 114, 3983, 0), 0, CODE_LENGTH);
                    if ((int)wcslen(code->text) <= start ||
                        (length && (int)wcslen(code->text) < start + length)) {
                        fmt(out->error, L"Channel %d: barcode lot field outside decoded text.", p);
                        return;
                    }
                    for (int prior = 0; prior < out->reads; prior++) {
                        const MatrixRead *prev = out->codes + prior;
                        if (prev->customer != code->customer)
                            continue;
                        if (wcsncmp(prev->text + start, code->text + start, length ? length : CODE_LENGTH)) {
                            fmt(out->error, L"Barcode lot mismatch between channels %d and %d.", prev->pass, p);
                            return;
                        }
                    }
                }
                out->reads++;
                out->has_checks = true;
                break;
            }
            case 11: {
                out->has_checks = true;
                int count = 0;
                for (int y = 0; y < b.h; y++) {
                    if (SDL_AtomicGet(&app.cancel))
                        return;
                    const u8 *row = im->data + (size_t)(b.y + y) * im->w + b.x;
                    for (int x = 0; x < b.w; x++)
                        count += row[x] >= ref;
                }
                if (count * 100LL < (int64_t)b.w * b.h * clamp(o->arg[0], 0, 100))
                    record_defect(r, out, p, b, b.w * b.h - count, 10);
                break;
            }
            default:
                break;
        }
    }
}
