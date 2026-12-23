#include "aoi.h"
#include <string.h>

static bool contains(const Image *im, Box b) {
    return im->data && b.x >= 0 && b.y >= 0 && b.w > 0 && b.h > 0 && b.x <= im->w - b.w && b.y <= im->h - b.h;
}
static void cam_view(Dialog *teach, Box roi) {
    teach->view.roi = roi;
    teach->view.roi_pass = teach->view.active;
    teach->view.ox = teach->view.oy = 0;
    teach->view.zoom = 1;
    set_int(teach, 1201, teach->cam.w);
    set_int(teach, 1202, teach->cam.h);
    dialog_refresh();
}
// GDD only defines the vendor correction file dialog. Use a separate
// versioned signature for our region/grid records and reject unknown data.
bool cam_save_correction(Dialog *teach, Str file) {
    Image *source = teach->cam.data ? &teach->cam : app.img + teach->view.active;
    Box b = teach->view.roi;
    if (!b.w)
        b = (Box){0, 0, source->w, source->h};
    int rows = field_int(teach, 1198), cols = field_int(teach, 1199);
    if (!contains(source, b) || rows < 1 || cols < 1 || rows > b.h || cols > b.w)
        return false;
    char text[240];
    int n = snprintf(text, sizeof(text), "AOI-COR 1\r\nROI %d %d %d %d\r\nGrid %d %d\r\n", b.x, b.y, b.w, b.h,
                     rows, cols);
    return n > 0 && n < LEN(text) && write_bytes(file, text, n);
}
bool cam_match(Dialog *teach, Str path, Str image, bool flip) {
    if (!teach || (!*path && !*image))
        return false;
    int rows = 1, cols = 1;
    Box b = {0};
    if (*path) {
        size_t n;
        u8 *buf = read_bytes(path, &n, 4096);
        int end = 0;
        bool ok = buf &&
                  sscanf((char *)buf, "AOI-COR 1 ROI %d %d %d %d Grid %d %d %n", &b.x, &b.y, &b.w, &b.h, &rows,
                         &cols, &end) == 6 &&
                  (size_t)end == n && rows > 0 && cols > 0 && rows <= b.h && cols <= b.w;
        free(buf);
        if (!ok)
            return false;
    }
    Image next = {0};
    Image *src = teach->cam.data ? &teach->cam : app.img + teach->view.active;
    if (*image) {
        if (!image_load(&next, image))
            return false;
    } else if (!image_crop(&next, src, (Box){0, 0, src->w, src->h}))
        return false;
    if (!*path)
        b = (Box){0, 0, next.w, next.h};
    if (!contains(&next, b) || (flip && !image_op(&next, 1221, 0, 0))) {
        image_free(&next);
        return false;
    }
    if (flip)
        b.x = next.w - b.w - b.x;
    image_free(&teach->cam);
    teach->cam = next;
    set_int(teach, 1198, rows);
    set_int(teach, 1199, cols);
    cam_view(teach, b);
    return true;
}
// Use nearest-neighbour resampling to preserve binary pattern edges.
// Local scaling fits the selected CAM patch into the requested dimensions.
bool cam_apply(Dialog *teach) {
    Image *src = &teach->cam;
    Box b = {0, 0, src->w, src->h};
    bool crop = checked(teach, 1227), local = checked(teach, 1220);
    if (crop || local) {
        b = teach->view.roi;
        if (teach->view.roi_pass != teach->view.active || !contains(src, b))
            return false;
    }
    int w = crop ? b.w : field_int(teach, 1201), h = crop ? b.h : field_int(teach, 1202);
    if (w != src->w || h != src->h || b.w != src->w || b.h != src->h) {
        Image scaled = {0};
        if (!image_make(&scaled, w, h))
            return false;
        for (int y = 0; y < h; y++) {
            int sy = b.y + (int)(((2LL * y + 1) * b.h) / (2LL * h));
            u8 *dst = scaled.data + (size_t)y * w;
            const u8 *row = src->data + (size_t)sy * src->w + b.x;
            if (b.w == w)
                memcpy(dst, row, w);
            else
                for (int x = 0; x < w; x++)
                    dst[x] = row[((2LL * x + 1) * b.w) / (2LL * w)];
        }
        image_stats(&scaled);
        image_free(src);
        *src = scaled;
    }
    cam_view(teach, (Box){0, 0, w, h});
    return true;
}
