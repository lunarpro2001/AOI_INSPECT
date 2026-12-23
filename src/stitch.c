#include "aoi.h"
#include <float.h>

// Positive dy means that the right camera starts lower on the top-down canvas.
double seam_search(const Image *a, const Image *b, int *dx, int *dy, int radius) {
    if (!a->data || !b->data || a->w - *dx < 64 || *dx < 0)
        return -1;
    int bx = *dx, by = *dy, xstep = max_i(4, (a->w - bx) / 256), ystep = max_i(4, a->h / 256);
    double best = DBL_MAX;
    int distance = INT_MAX;
    for (int y = by - radius; y <= by + radius; y++)
        for (int x = max_i(0, bx - radius); x <= bx + radius; x++) {
            int overlap = min_i(a->w - x, b->w);
            if (overlap < 32)
                continue;
            int64_t sum = 0, n = 0;
            for (int row = max_i(0, y); row < min_i(a->h, b->h + y); row += ystep) {
                const u8 *left = a->data + row * a->w + x, *right = b->data + (row - y) * b->w;
                for (int col = 0; col < overlap; col += xstep) {
                    sum += abs(left[col] - right[col]);
                    n++;
                }
            }
            int dist = abs(x - bx) + abs(y - by);
            if (n && ((double)sum / n < best || ((double)sum / n == best && dist < distance))) {
                best = (double)sum / n;
                distance = dist;
                *dx = x;
                *dy = y;
            }
        }
    return best == DBL_MAX ? -1 : best;
}
static int block_mean(const Image *im, int x, int y, int step) {
    if (step == 1)
        return im->data[y * im->w + x];
    int sum = 0;
    for (int j = 0; j < step; j++)
        for (int i = 0; i < step; i++)
            sum += im->data[(y + j) * im->w + x + i];
    return sum / (step * step);
}
bool stitched_image(const Recipe *r, const Image *images, Image *dst, int div, bool equalize) {
    if (r->passes < 1 || r->passes > MAX_PASSES || div < 1 || div > 32)
        return false;
    int width = 0, h = images[0].h / div;
    for (int i = 0; i < r->passes; i++) {
        if (!images[i].data || r->dx[i] < 0)
            return false;
        width = max_i(width, r->dx[i] / div + images[i].w / div);
    }
    Image out = {0};
    if (!image_make(&out, width, h))
        return false;
    for (int p = 0; p < r->passes; p++) {
        const Image *im = images + p;
        int w = im->w / div, ox = r->dx[p] / div, oy = r->dy[p] / div;
        int overlap = p ? clamp((r->dx[p - 1] + images[p - 1].w) / div - ox, 0, w) : 0;
        int half = min_i(16, overlap / 4), left = overlap / 2 - half, right = overlap / 2 + half, bias = 0;
        if (equalize && overlap > 8) {
            int64_t sum = 0, n = 0;
            int mid = min_i(10 * 2048 / div, h / 2);
            for (int y = mid; y < min_i(h, mid + 2048 / div); y += 2)
                for (int x = 4; x < overlap - 4; x += 4) {
                    int a = sample(&out, ox + x, y), b = sample(im, x * div, (y - oy) * div);
                    if (a > 16 && b > 16) {
                        sum += a - b;
                        n++;
                    }
                }
            if (n >= 200)
                bias = clamp((int)(sum / n), -20, 20);
        }
        for (int y = max_i(0, -oy); y < min_i(h - oy, im->h / div); y++) {
            u8 *row = out.data + (y + oy) * width + ox;
            for (int x = left; x < w; x++) {
                int v = clamp(block_mean(im, x * div, y * div, div) + bias, 0, 255);
                if (x < right)
                    v = (row[x] * (right - x) + v * (x - left)) / (right - left);
                row[x] = (u8)v;
            }
        }
    }
    image_stats(&out);
    image_free(dst);
    *dst = out;
    return true;
}
