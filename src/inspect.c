#include "aoi.h"
#include <string.h>

bool measure_edges(const Image *im, Box *edge) {
    if (!im->data || im->w < 4 || im->h < 4)
        return false;
    int start = im->h / 16, end = im->h - im->h / 16;
    int lo = im->w - 1, hi = 0;
    for (int y = start; y < end; y += max_i(1, (end - start) / 96)) {
        const u8 *p = im->data + y * im->w;
        int t = (int)(im->mean * .63);
        int a = 0, b = im->w - 1;
        while (a < b && p[a] < t)
            a++;
        while (b > a && p[b] < t)
            b--;
        if (b - a > im->w / 4) {
            lo = min_i(lo, a);
            hi = max_i(hi, b);
        }
    }
    *edge = (Box){lo, 0, hi - lo + 1, im->h};
    return hi > lo;
}
static bool overlap(Box a, Box b) {
    return a.x <= b.x + b.w + 2 && b.x <= a.x + a.w + 2 && a.y <= b.y + b.h + 2 && b.y <= a.y + a.h + 2;
}
static Box unite(Box a, Box b) {
    int x = min_i(a.x, b.x), y = min_i(a.y, b.y);
    return (Box){x, y, max_i(a.x + a.w, b.x + b.w) - x, max_i(a.y + a.h, b.y + b.h) - y};
}
void record_defect(const Recipe *r, Results *out, int p, Box b, int area, int rank) {
    int block =
        clamp((r->vh - b.y - b.h / 2 - r->sin[11]) / max_i(1, r->sin[2]), 0, min_i(9999, r->sin[1] - 1));
    b.x -= 10;
    b.y -= 10;
    b.w += 20;
    b.h += 20;
    if (number(r, 195, 1955, 1))
        for (int i = out->n - 1; i >= 0; i--) {
            Defect *d = out->items + i;
            if (d->p != p || !overlap(b, d->box))
                continue;
            if (r->priority[rank] < r->priority[d->rank])
                d->rank = rank;
            d->box = unite(d->box, b);
            d->area += min_i(area, INT_MAX - d->area);
            return;
        }
    int limit = number(r, 114, 1095, MAX_NG);
    if (out->n >= (limit > 0 ? min_i(limit, MAX_NG) : MAX_NG)) {
        out->overflow = true;
        return;
    }
    bool known = false;
    for (int j = 0; j < out->n; j++)
        if (out->items[j].block == block) {
            known = true;
            break;
        }
    out->blocks += !known;
    out->items[out->n++] = (Defect){p, rank, block, area, b};
}
typedef struct {
    Box box;
    int area, bright, layer;
} Component;
typedef struct {
    int y, a, b, layer;
} Interval;
typedef struct {
    const Recipe *r;
    Image *images;
    Results *out;
    int queue, queues;
    SDL_mutex *lock;
    bool rectified, sampled;
} Task;
static void submit(Task *t, int p, Component c, Limits limit) {
    int side = t->out->side;
    if (c.area < max_i(1, limit.minimum[c.bright]))
        return;
    int rank = c.bright ? 0 : 1;
    if (side == 1)
        rank = c.bright ? 5 : (c.box.w > c.box.h * 2 ? 11 : 1);
    if (side == 2)
        rank = c.bright ? 7 : 6;
    if (c.layer == 1641)
        rank = 12;
    if (c.layer == 1039 || c.layer == 1040)
        rank = 13;
    if (c.layer == 1043 && !c.bright)
        rank = 4;
    if (t->rectified) {
        Image *im = t->images + p;
        Box b = aligned_box(c.box, t->out->alignment + p);
        int x = clamp(b.x, 0, im->w), y = clamp(b.y, 0, im->h);
        c.box = (Box){x, y, min_i(im->w, b.x + b.w) - x, min_i(im->h, b.y + b.h) - y};
        if (c.box.w <= 0 || c.box.h <= 0)
            return;
    }
    SDL_LockMutex(t->lock);
    record_defect(t->r, t->out, p, c.box, c.area, rank);
    SDL_UnlockMutex(t->lock);
}
static int queue_for(const Recipe *r, int side, int layer) {
    int idx = 0;
    if (layer >= 1041 && layer <= 1044)
        idx = layer - 1041;
    else if (layer >= 1046 && layer <= 1049)
        idx = 4 + layer - 1046;
    else if (layer == 1053)
        idx = 8;
    else if (layer == 2347 || layer == 2348)
        idx = layer - 2338;
    else if (layer == 1040)
        idx = 3;
    if (side == 1)
        return !!r->threads[min_i(idx, 8)];
    return !!r->threads[9 + idx];
}
static int compare_line(const void *a, const void *b) {
    const Interval *i = a, *j = b;
    if (i->layer != j->layer)
        return i->layer < j->layer ? -1 : 1;
    return i->y == j->y ? i->a - j->a : i->y - j->y;
}
static bool collect(Task *t, int p, Interval **lines, size_t *count, bool *restricted) {
    const Masks *m = &t->r->masks;
    int side = t->out->side;
    size_t cap = 0;
    for (int i = 0; i < m->n; i++) {
        const Object *o = m->obj + i;
        if (o->removed || o->bank != bank_for(side, p) || o->mode != 2)
            continue;
        *restricted = true;
        if (o->disabled || !layer_enabled(t->r, side, o->layer))
            continue;
        if (queue_for(t->r, side, o->layer) % t->queues != t->queue)
            continue;
        int rows = o->nspan ? o->nspan : max_i(0, o->box.h - 4);
        if (*count + rows > 16000000)
            return false;
        if (*count + rows > cap) {
            cap = (*count + rows) * 3 / 2 + 256;
            Interval *next = realloc(*lines, sizeof(Interval) * cap);
            if (!next)
                return false;
            *lines = next;
        }
        for (int k = 0; k < rows; k++) {
            Span s = o->nspan ? m->spans[o->span + k]
                              : (Span){o->box.x + 2, o->box.x + o->box.w - 3, o->box.y + 2 + k};
            const Alignment *a = t->out->alignment + p;
            int dx = a->degrees ? 0 : a->dx, dy = a->degrees ? 0 : a->dy;
            (*lines)[(*count)++] = (Interval){s.y + dy, s.x0 + dx, s.x1 + dx, o->layer};
        }
    }
    if (*count)
        qsort(*lines, *count, sizeof(Interval), compare_line);
    return true;
}
// Retain only runs from adjacent rows. Merge
// labels via 8-connected neighbours, never by an object's bounding box.
typedef struct {
    int begin, end, id;
} Run;
typedef struct {
    Component c;
    int parent, packed;
} Label;
typedef struct {
    Run *previous, *current;
    Label *nodes, *packed;
    int old_count, count, used, cursor;
    bool sampled;
} Sweep;
static int root(Label *labels, int i) {
    while (i != labels[i].parent) {
        labels[i].parent = labels[labels[i].parent].parent;
        i = labels[i].parent;
    }
    return i;
}
static void add_run(Sweep *s, int x0, int x1, int y, int bright, int layer) {
    int id = s->used++;
    Label *v = s->nodes;
    v[id] = (Label){{{x0, y, x1 - x0, 1}, x1 - x0, bright, layer}, id, -1};
    s->current[s->count++] = (Run){x0, x1, id};
    while (s->cursor < s->old_count && s->previous[s->cursor].end < x0)
        s->cursor++;
    for (int k = s->cursor; k < s->old_count && s->previous[k].begin <= x1; k++) {
        int other = root(v, s->previous[k].id);
        if (other == id || v[other].c.bright != bright)
            continue;
        v[id].c.box = unite(v[id].c.box, v[other].c.box);
        v[id].c.area += v[other].c.area;
        v[other].parent = id;
    }
}
static void end_row(Sweep *s, Task *t, int p, Limits l) {
    int n = 0;
    for (int i = 0; i < s->count; i++) {
        Run *run = s->current + i;
        Label *v = s->nodes + root(s->nodes, run->id);
        if (v->packed < 0) {
            v->packed = n;
            s->packed[n] = (Label){v->c, n, -1};
            n++;
        }
        run->id = v->packed;
    }
    for (int i = 0; i < s->used; i++) {
        Label *v = s->nodes + i;
        if (v->parent == i && v->packed < 0)
            submit(t, p, v->c, l);
    }
    Run *prev = s->previous;
    s->previous = s->current;
    s->current = prev;
    Label *nodes = s->nodes;
    s->nodes = s->packed;
    s->packed = nodes;
    s->old_count = s->count;
    s->count = s->cursor = 0;
    s->used = n;
}
static void pixels(Sweep *s, const u8 *row, int a, int b, int y, int layer, Limits l) {
    if (a < b)
        s->sampled = true;
    for (int x = a; x < b;) {
        int value = row[x], bright = value >= l.high;
        if (!bright && value > l.dark) {
            x++;
            continue;
        }
        int begin = x++;
        while (x < b && (bright ? row[x] >= l.high : row[x] <= l.dark))
            x++;
        add_run(s, begin, x, y, bright, layer);
    }
}
// Read only covered runs in reference order. Rotated sampling needs one
// scratch row per worker, even for a full-resolution 8192 x 61440 strip.
static void rotated_pixels(Sweep *s, const Image *im, const Alignment *a, u8 *scratch, int x0, int x1, int y,
                           int layer, Limits l) {
    int start = x0;
    double u = a->cosine * x0 - a->sine * y + a->tx, v = a->sine * x0 + a->cosine * y + a->ty;
    for (int x = x0; x < x1; x++, u += a->cosine, v += a->sine) {
        int mx = (int)floor(u + .5), my = (int)floor(v + .5);
        if ((unsigned)mx >= (unsigned)im->w || (unsigned)my >= (unsigned)im->h) {
            if (start < x)
                pixels(s, scratch, start, x, y, layer, l);
            start = x + 1;
        } else
            scratch[x] = im->data[(size_t)my * im->w + mx];
    }
    if (start < x1)
        pixels(s, scratch, start, x1, y, layer, l);
}
// Process one layer at a time. Overlapping masks in different layers retain
// their own tolerances even when both are assigned to the same worker.
static bool scan(Task *t, int p) {
    const Recipe *r = t->r;
    Image *im = &t->images[p];
    int w = im->w, h = im->h, side = t->out->side;
    if (!layer_enabled(r, side, 0))
        return true;
    Interval *lines = NULL;
    size_t n = 0, index = 0;
    bool restricted = false;
    if (!collect(t, p, &lines, &n, &restricted)) {
        free(lines);
        return false;
    }
    if ((restricted && !n) || (!restricted && queue_for(r, side, 0) % t->queues != t->queue)) {
        free(lines);
        return true;
    }
    Run *runs = malloc(2 * w * sizeof(Run));
    Label *labels = malloc(4 * w * sizeof(Label));
    t->rectified = restricted && t->out->alignment[p].degrees != 0;
    u8 *scratch = t->rectified ? malloc(w) : NULL;
    if (!runs || !labels || (t->rectified && !scratch)) {
        free(scratch);
        free(labels);
        free(runs);
        free(lines);
        return false;
    }
    bool stopped = false;
    do {
        int layer = restricted ? lines[index].layer : 0;
        Box region = im->demo_area;
        Limits l = thresholds(r, side, layer, region.w != 0);
        if (!region.w)
            region = (Box){0, 0, w, h};
        Sweep s = {runs, runs + w, labels, labels + 2 * w};
        int last = -1;
        int y = restricted ? max_i(0, lines[index].y) : region.y;
        int end = restricted ? h : region.y + region.h;
        while (y < end) {
            if (SDL_AtomicGet(&app.cancel)) {
                stopped = true;
                break;
            }
            if (!(y % 32)) {
                SDL_LockMutex(t->lock);
                stopped = t->out->overflow;
                SDL_UnlockMutex(t->lock);
                if (stopped)
                    break;
            }
            const u8 *row = im->data + (size_t)y * w;
            if (restricted) {
                while (index < n && lines[index].layer == layer && lines[index].y < y)
                    index++;
                if (index >= n || lines[index].layer != layer || lines[index].y >= h)
                    break;
                y = lines[index].y;
                row = im->data + (size_t)y * w;
                if (y != last + 1 && s.used)
                    end_row(&s, t, p, l);
                while (index < n && lines[index].layer == layer && lines[index].y == y) {
                    Interval line = lines[index++];
                    while (index < n && lines[index].layer == layer && lines[index].y == y &&
                           lines[index].a <= line.b + 1) {
                        line.b = max_i(line.b, lines[index].b);
                        index++;
                    }
                    int x0 = max_i(0, line.a), x1 = min_i(w, line.b + 1);
                    if (t->rectified)
                        rotated_pixels(&s, im, t->out->alignment + p, scratch, x0, x1, y, layer, l);
                    else
                        pixels(&s, row, x0, x1, y, layer, l);
                }
            } else
                pixels(&s, row, region.x, region.x + region.w, y, layer, l);
            end_row(&s, t, p, l);
            last = y++;
        }
        t->sampled |= s.sampled;
        if (!stopped && s.used)
            end_row(&s, t, p, l);
        while (index < n && lines[index].layer == layer)
            index++;
    } while (!stopped && index < n);
    free(scratch);
    free(labels);
    free(runs);
    free(lines);
    return true;
}
static int run_queue(void *data) {
    Task *t = data;
    for (int p = 0; p < t->r->passes; p++)
        if (!scan(t, p))
            return -1;
    return 0;
}
static int order(const void *a, const void *b) {
    const Defect *x = a, *y = b;
    if (x->p != y->p)
        return x->p - y->p;
    if (x->box.y != y->box.y)
        return x->box.y - y->box.y;
    if (x->box.x != y->box.x)
        return x->box.x - y->box.x;
    if (x->rank != y->rank)
        return x->rank - y->rank;
    if (x->box.w != y->box.w)
        return x->box.w - y->box.w;
    return x->box.h - y->box.h;
}
typedef struct {
    int x, y, index;
} RejectCell;
static int cell_order(const void *a, const void *b) {
    const RejectCell *x = a, *y = b;
    return x->y != y->y ? x->y - y->y : x->x - y->x;
}
// DLG 195 uses the adjacent "Cell with" (1086) and "Cell height"
// (1159) fields. Assign compact block ids after deduplication so that
// thread scheduling cannot change the CSV or reviewer's cell numbering.
static void regroup(const Recipe *r, const Image *images, Results *out) {
    if (!out->n || !number(r, 195, 1022, 0))
        return;
    int w = max_i(10, number(r, 195, 1086, 256)), h = max_i(10, number(r, 195, 1159, 256));
    RejectCell cells[MAX_NG];
    int starts[MAX_PASSES] = {0};
    for (int i = 1; i < r->passes; i++)
        starts[i] = starts[i - 1] + images[i - 1].w;
    for (int i = 0; i < out->n; i++) {
        const Defect *d = out->items + i;
        int cx = starts[d->p] + d->box.x + d->box.w / 2, cy = d->box.y + d->box.h / 2;
        cells[i] = (RejectCell){cx && cy ? cx / w : 0, cx && cy ? cy / h : 0, i};
    }
    qsort(cells, out->n, sizeof(*cells), cell_order);
    out->blocks = 0;
    for (int i = 0; i < out->n; i++) {
        if (!i || cell_order(cells + i, cells + i - 1))
            out->blocks++;
        out->items[cells[i].index].block = out->blocks - 1;
    }
}
// ---- DeepWhiteBox 7-mode baseline mean & real ATI Unit-Grid Die-to-Die detector ----
static int cmp_u8_asc(const void *a, const void *b) {
    return (int)(*(const u8 *)a) - (int)(*(const u8 *)b);
}
static int aois_span_mean_7mode(const u8 *vals, int n, int mode, int fixed_ref) {
    if (n <= 0)
        return clamp(fixed_ref, 0, 255);
    if (mode == 6)
        return clamp(fixed_ref, 0, 255);
    if (mode == 0) {
        int64_t sum = 0;
        for (int i = 0; i < n; i++)
            sum += vals[i];
        return (int)(sum / n);
    }
    if (mode == 2) {
        int half = n / 2;
        if (!half)
            return vals[0];
        int64_t sl = 0, sr = 0;
        for (int i = 0; i < half; i++)
            sl += vals[i];
        for (int i = half; i < n; i++)
            sr += vals[i];
        return (int)lround(0.5 * ((double)sl / half + (double)sr / (n - half)));
    }
    u8 tmp[256];
    int cn = min_i(n, 256);
    for (int i = 0; i < cn; i++)
        tmp[i] = cn == n ? vals[i] : vals[(int)((int64_t)i * n / cn)];
    qsort(tmp, (size_t)cn, 1, cmp_u8_asc);
    int lo = clamp((int)(cn * 0.3), 0, cn - 1);
    int hi = clamp((int)(cn * 0.7), lo, cn - 1);
    if (mode == 1) {
        int64_t s = 0;
        for (int i = lo; i <= hi; i++)
            s += tmp[i];
        return (int)(s / max_i(1, hi - lo + 1));
    }
    if (mode == 3)
        return (int)lround(0.3 * tmp[lo] + 0.7 * tmp[hi]);
    if (mode == 4)
        return (int)lround(0.7 * tmp[lo] + 0.3 * tmp[hi]);
    int p10 = tmp[clamp(cn / 10, 0, cn - 1)], p90 = tmp[clamp((cn * 9) / 10, 0, cn - 1)];
    return clamp(tmp[cn / 2], p10, p90);
}

typedef struct {
    int dx, dy;
} UnitOff;

static int compute_ati_unit_grid(const Recipe *r, int pass, const Image *im, UnitOff *out, int cap) {
    int col_p = r->sin[5], row_p = r->sin[6];
    int blocks = max_i(1, r->sin[1]), blk_p = r->sin[2];
    int rows = r->sin[52 + pass] > 0 ? r->sin[52 + pass] : r->sin[4];
    int cols = r->sin[64 + pass] > 0 ? r->sin[64 + pass] : 1;
    if (col_p <= 0 || row_p <= 0 || rows <= 0 || cols <= 0) {
        if (cap > 0)
            out[0] = (UnitOff){0, 0};
        return cap > 0 ? 1 : 0;
    }
    int n = 0;
    for (int bi = 0; bi < blocks && n < cap; bi++) {
        for (int ry = 0; ry < rows && n < cap; ry++) {
            int dy = bi * blk_p + ry * row_p;
            if (r->sin[11] + dy + row_p > im->h)
                continue;
            for (int cx = 0; cx < cols && n < cap; cx++) {
                int dx = cx * col_p;
                if (r->sin[10] + dx + col_p > im->w)
                    continue;
                out[n++] = (UnitOff){dx, dy};
            }
        }
    }
    if (!n && cap > 0) {
        out[0] = (UnitOff){0, 0};
        return 1;
    }
    return n;
}

// Performs full-board Die-to-Die golden template differential inspection on unit-local
// CODE 0x0E/0x64 masks stamped across every unit in .sin, plus 7-mode baseline checks on
// full-board masks.
static void inspect_ati_board(const Recipe *r, const Image *images, int side, Results *out) {
    int b_thr = clamp(number(r, 410, 8105, 50), 18, 220);
    int d_thr = clamp(number(r, 410, 8107, 45), 18, 220);
    int s_thr = clamp(number(r, 410, 8101, 35), 18, 220);
    int min_area = max_i(4, number(r, 410, 8106, 6));
    if (side == 1) {
        b_thr = max_i(22, number(r, 169, 1079, 48));
        d_thr = max_i(22, number(r, 169, 1074, 48));
        min_area = max_i(4, number(r, 169, 1075, 8));
    }

    for (int p = 0; p < r->passes && !out->overflow; p++) {
        if (SDL_AtomicGet(&app.cancel))
            break;
        const Image *im = images + p;
        if (!im->data)
            continue;
        int bank = bank_for(side, p);
        UnitOff units[256];
        int n_units = compute_ati_unit_grid(r, p, im, units, LEN(units));
        // Sample representative golden comparison subset (up to 9 evenly spread units)
        int g_idx[9], ng = 0;
        if (n_units >= 3) {
            ng = min_i(9, n_units);
            for (int i = 0; i < ng; i++)
                g_idx[i] = (i * (n_units - 1)) / max_i(1, ng - 1);
        }

        for (int oi = 0; oi < r->masks.n && !out->overflow; oi++) {
            const Object *o = r->masks.obj + oi;
            if (o->removed || o->disabled || o->bank != bank || o->mode != 2 || o->edge_pt_cnt > 0)
                continue;
            if (o->nspan <= 0)
                continue;
            if (!layer_enabled(r, side, o->layer))
                continue;
            out->has_checks = true;

            int ob_thr = o->arg[0] > 18 && o->arg[0] < 200 ? o->arg[0] : b_thr;
            int od_thr = o->arg[0] > 18 && o->arg[0] < 200 ? o->arg[0] : d_thr;
            int step_y = o->full_board ? 4 : 1;

            if (!o->full_board && ng >= 3) {
                // Unit-local mask stamped across ALL units in this pass via Die-to-Die golden reference!
                for (int k = 0; k < o->nspan && !out->overflow; k += step_y) {
                    if (SDL_AtomicGet(&app.cancel))
                        return;
                    Span sp = r->masks.spans[o->span + k];
                    int span_w = sp.x1 - sp.x0 + 1;
                    if (span_w < 2)
                        continue;
                    int x_step = max_i(1, span_w / 128);
                    for (int ui = 0; ui < n_units && !out->overflow; ui++) {
                        int uy = sp.y + units[ui].dy;
                        int ux0 = sp.x0 + units[ui].dx;
                        if (uy < 0 || uy >= im->h || ux0 < 0 || ux0 + span_w > im->w)
                            continue;
                        const u8 *urow = im->data + (size_t)uy * im->w + ux0;
                        int hits = 0, hx0 = span_w, hx1 = 0, peak = 0, bright = 0;
                        for (int rx = 0; rx < span_w; rx += x_step) {
                            u8 samples[9];
                            for (int gi = 0; gi < ng; gi++) {
                                int gy = sp.y + units[g_idx[gi]].dy;
                                int gx = sp.x0 + units[g_idx[gi]].dx + rx;
                                samples[gi] = im->data[(size_t)clamp(gy, 0, im->h - 1) * im->w +
                                                       clamp(gx, 0, im->w - 1)];
                            }
                            int golden = aois_span_mean_7mode(samples, ng, 1, 128); // Trimmed 30/70
                            int diff = (int)urow[rx] - golden;
                            if (diff >= ob_thr || -diff >= od_thr) {
                                hits += x_step;
                                if (rx < hx0) hx0 = rx;
                                if (rx > hx1) hx1 = rx;
                                if (abs(diff) > abs(peak)) {
                                    peak = diff;
                                    bright = diff > 0;
                                }
                            }
                        }
                        if (hits >= min_area) {
                            int rank = bright ? (side == 1 ? 5 : 0)
                                              : (-peak >= s_thr && (hx1 - hx0 + 1) >= min_area * 2 ? 11 : 1);
                            record_defect(r, out, p, (Box){ux0 + hx0, uy, max_i(4, hx1 - hx0 + 1), 4}, hits,
                                          rank);
                        }
                    }
                }
            } else {
                // Full-board mask: 7-mode trimmed baseline differential inspection
                for (int k = 0; k < o->nspan && !out->overflow; k += step_y) {
                    if (SDL_AtomicGet(&app.cancel))
                        return;
                    Span sp = r->masks.spans[o->span + k];
                    if (sp.y < 0 || sp.y >= im->h)
                        continue;
                    int x0 = clamp(sp.x0, 0, im->w - 1), x1 = clamp(sp.x1, x0, im->w - 1);
                    int sw = x1 - x0 + 1;
                    if (sw < 8)
                        continue;
                    const u8 *row = im->data + (size_t)sp.y * im->w + x0;
                    int base_gv = aois_span_mean_7mode(row, sw, 1, 128);
                    int hits = 0, hx0 = sw, hx1 = 0, bright = 0;
                    for (int rx = 0; rx < sw; rx += 2) {
                        int diff = (int)row[rx] - base_gv;
                        if (diff >= ob_thr + 15 || -diff >= od_thr + 15) {
                            hits += 2;
                            if (rx < hx0) hx0 = rx;
                            if (rx > hx1) hx1 = rx;
                            bright = diff > 0;
                        }
                    }
                    if (hits >= min_area * 2) {
                        record_defect(r, out, p, (Box){x0 + hx0, sp.y, max_i(6, hx1 - hx0 + 1), 4}, hits,
                                      bright ? (side == 1 ? 5 : 0) : 1);
                    }
                }
            }
        }
    }
}

void inspect(const Recipe *r, Image *images, int side, Results *out) {
    Uint64 start = SDL_GetTicks64();
    memset(out, 0, sizeof(*out));
    out->side = side;
    Str err = validate(r, side);
    if (!number(r, 114, 1000, 1))
        err = L"Enable inspection in Control window > Option.";
    if (r->passes > MAX_PASSES || r->passes < 1)
        err = L"Pass count must be between 1 and 12.";
    for (int p = 0; p < min_i(MAX_PASSES, r->passes); p++)
        if (!images[p].data)
            err = L"Missing pass image.";
    if (err) {
        COPY(out->error, err);
        return;
    }
    for (int p = 0; p < r->passes; p++) {
        if (!align_pass(r, &images[p], bank_for(side, p), &out->alignment[p])) {
            fmt(out->error, L"Channel %d: position match failed. Check the taught target and Pos out distance.",
                p);
            return;
        }
        const Alignment *a = out->alignment + p;
        if (a->hits) {
            double res = _wtof(value(r, 195, 1158, L"0"));
            double move = _wtof(value(r, 195, 2150, L"0")), angle = _wtof(value(r, 195, 2151, L"0"));
            if (move > 0 && res > 0 && max_i(abs(a->dx), abs(a->dy)) * res * .001 > move) {
                fmt(out->error, L"Channel %d: Strip translation limit error (X %d, Y %d px).", p, a->dx, a->dy);
                return;
            }
            if (angle > 0 && angle < 90 && fabs(a->sine) > sin(angle * M_PI / 180.)) {
                fmt(out->error, L"Channel %d: Strip rotation limit error (%.4f degrees).", p, a->degrees);
                return;
            }
        }
        inspect_features(r, &images[p], p, out);
        if (*out->error)
            return;
    }
    if (number(r, 114, 1026, 0) && !out->reads) {
        COPY(out->error, L"Teach a 2DMatrix Barcode region on this side or disable barcode inspection.");
        return;
    }
    if (r->ati_format && r->demo < 0) {
        inspect_ati_board(r, images, side, out);
        if (!out->has_checks)
            COPY(out->error,
                 L"No active inspection area. Check mask positions and enabled layers in Control (F3).");
        if (SDL_AtomicGet(&app.cancel))
            COPY(out->error, L"Inspection cancelled.");
        qsort(out->items, out->n, sizeof(Defect), order);
        if (!*out->error)
            regroup(r, images, out);
        out->ms = (int)(SDL_GetTicks64() - start);
        out->valid = !*out->error;
        return;
    }
    SDL_mutex *m = SDL_CreateMutex();
    if (!m) {
        COPY(out->error, L"Cannot create queue lock.");
        return;
    }
    Task a = {r, images, out, 0, 2, m}, b = a;
    b.queue = 1;
    SDL_Thread *other = SDL_CreateThread(run_queue, "AOI-1", &b);
    if (!other)
        a.queues = 1;
    int e1 = run_queue(&a), e2 = 0;
    if (other)
        SDL_WaitThread(other, &e2);
    SDL_DestroyMutex(m);
    // Judge coverage only after joining both queues. Disabled layers, empty
    // masks and entirely clipped spans cannot produce a passing result.
    out->has_checks |= a.sampled || b.sampled;
    if (e1 || e2)
        COPY(out->error, L"Mask working set exceeded.");
    else if (!out->has_checks)
        COPY(out->error,
             L"No active inspection area. Check mask positions and enabled layers in Control (F3).");
    if (SDL_AtomicGet(&app.cancel))
        COPY(out->error, L"Inspection cancelled.");
    qsort(out->items, out->n, sizeof(Defect), order);
    if (!*out->error)
        regroup(r, images, out);
    out->ms = (int)(SDL_GetTicks64() - start);
    out->valid = !*out->error;
}
