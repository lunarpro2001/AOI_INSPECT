#include "aoi.h"
#include <wincodec.h>
#include <objbase.h>
#include <string.h>

// Large strips use a paged mapping. Only the slice being decoded needs a WIC frame.
bool image_make(Image *im, int w, int h) {
    if (w < 1 || h < 1 || w > 100000 || h > 1000000 || (size_t)w * h > 1024u * 1024u * 1024u)
        return false;
    size_t bytes = (size_t)w * h;
    Image t = {.w = w, .h = h};
    if (bytes >= 32u << 20) {
        t.map = CreateFileMappingW(INVALID_HANDLE_VALUE, NULL, PAGE_READWRITE, 0, (DWORD)bytes, NULL);
        if (t.map)
            t.data = MapViewOfFile(t.map, FILE_MAP_WRITE, 0, 0, bytes);
    } else
        t.data = calloc(bytes, 1);
    if (!t.data) {
        if (t.map)
            CloseHandle(t.map);
        return false;
    }
    image_free(im);
    *im = t;
    return true;
}
void image_free(Image *im) {
    if (im->map) {
        UnmapViewOfFile(im->data);
        CloseHandle(im->map);
    } else
        free(im->data);
    free(im->small);
    *im = (Image){0};
}
int sample(const Image *im, int x, int y) {
    return (unsigned)x < (unsigned)im->w && (unsigned)y < (unsigned)im->h ? im->data[(size_t)y * im->w + x] : 0;
}
void image_stats(Image *im) {
    size_t total = (size_t)im->w * im->h;
    int step = total > 16000000 ? 4 : total > 4000000 ? 2 : 1;
    int w = im->w, h = im->h;
    memset(im->hist, 0, sizeof(im->hist));
    uint64_t sum = 0, count = 0;
    for (int y = 0; y < h; y += step)
        for (int x = 0; x < w; x += step) {
            int v = im->data[(size_t)y * w + x];
            im->hist[v]++;
            sum += v;
            count++;
        }
    im->mean = count ? (double)sum / count : 0;
    free(im->small);
    im->small = NULL;
    if (w < 2048 || h < 4)
        return;
    im->small = malloc((size_t)(w / 4) * (h / 4));
    if (im->small)
        for (int y = 0; y < h / 4; y++)
            for (int x = 0; x < w / 4; x++) {
                const u8 *p = im->data + 4 * ((size_t)y * w + x);
                im->small[y * (w / 4) + x] = (u8)((p[0] + p[2] + p[2 * w] + p[2 * w + 2] + 2) / 4);
            }
}
void row_stats(const Image *im, int y, double avg[4]) {
    int count[4] = {0};
    memset(avg, 0, sizeof(double) * 4);
    if (!im->data)
        return;
    const u8 *p = im->data + clamp(y, 0, im->h - 1) * im->w;
    for (int x = 0; x < im->w; x++) {
        int i = (x >= im->w / 2) * 2 + (x & 1);
        avg[i] += p[x];
        count[i]++;
    }
    for (int k = 0; k < 4; k++)
        avg[k] /= max_i(1, count[k]);
}

#define TRY(expr)                                                                                              \
    do {                                                                                                       \
        if (FAILED(expr))                                                                                      \
            goto done;                                                                                         \
    } while (0)
#define RELEASE(p)                                                                                             \
    do {                                                                                                       \
        if (p)                                                                                                 \
            (p)->lpVtbl->Release(p);                                                                           \
    } while (0)
static bool decode(Str path, Image *out, int row, int *width, int *height) {
    IWICImagingFactory *fac = NULL;
    IWICBitmapDecoder *dec = NULL;
    IWICBitmapFrameDecode *frame = NULL;
    IWICFormatConverter *c = NULL;
    IWICStream *stream = NULL;
    UINT w = 0, h = 0;
    bool ok = false;
    TRY(CoCreateInstance(&CLSID_WICImagingFactory, NULL, CLSCTX_INPROC_SERVER, &IID_IWICImagingFactory,
                         (void **)&fac));
    TRY(IWICImagingFactory_CreateStream(fac, &stream));
    TRY(IWICStream_InitializeFromFilename(stream, path, GENERIC_READ));
    TRY(IWICImagingFactory_CreateDecoderFromStream(fac, (IStream *)stream, NULL, WICDecodeMetadataCacheOnDemand,
                                                   &dec));
    TRY(IWICBitmapDecoder_GetFrame(dec, 0, &frame));
    TRY(IWICBitmapFrameDecode_GetSize(frame, &w, &h));
    if (!w || !h || w > 100000 || h > 1000000 || (uint64_t)w * h > (1u << 30))
        goto done;
    if (!out) {
        *width = w;
        *height = h;
        ok = true;
        goto done;
    }
    if (row < 0) {
        if (!image_make(out, w, h))
            goto done;
        row = 0;
    }
    if (w != (unsigned)out->w || row + (int)h > out->h)
        goto done;
    TRY(IWICImagingFactory_CreateFormatConverter(fac, &c));
    TRY(IWICFormatConverter_Initialize(c, (IWICBitmapSource *)frame, &GUID_WICPixelFormat8bppGray,
                                       WICBitmapDitherTypeNone, NULL, 0, WICBitmapPaletteTypeCustom));
    TRY(IWICFormatConverter_CopyPixels(c, NULL, w, w * h, out->data + (size_t)row * w));
    ok = true;
done:
    RELEASE(c);
    RELEASE(frame);
    RELEASE(dec);
    RELEASE(stream);
    RELEASE(fac);
    return ok;
}
bool image_load(Image *im, Str path) {
    Image t = {0};
    if (!decode(path, &t, -1, NULL, NULL)) {
        image_free(&t);
        return false;
    }
    image_stats(&t);
    image_free(im);
    *im = t;
    return true;
}
static bool encode(Str path, u8 *pixels, int w, int h, int stride, bool color, int photo_quality) {
    IWICImagingFactory *fac = NULL;
    IWICBitmapEncoder *enc = NULL;
    IWICBitmapFrameEncode *frame = NULL;
    IPropertyBag2 *options = NULL;
    IWICStream *s = NULL;
    IWICBitmap *bitmap = NULL;
    IWICFormatConverter *conv = NULL;
    Str ext = wcsrchr(path, L'.');
    bool ok = false;
    const GUID *container = ext && !_wcsicmp(ext, L".png")   ? &GUID_ContainerFormatPng
                            : ext && !_wcsicmp(ext, L".bmp") ? &GUID_ContainerFormatBmp
                            : ext && (!_wcsicmp(ext, L".tif") || !_wcsicmp(ext, L".tiff"))
                                ? &GUID_ContainerFormatTiff
                                : &GUID_ContainerFormatJpeg;
    if (photo_quality >= 0)
        container = photo_quality ? &GUID_ContainerFormatJpeg : &GUID_ContainerFormatPng;
    WICPixelFormatGUID input = color ? GUID_WICPixelFormat32bppBGR : GUID_WICPixelFormat8bppGray,
                       format = input;
    Path tmp;
    if (fmt(tmp, L"%ls.%lu.tmp", path, GetCurrentProcessId()) < 0)
        return false;
    TRY(CoCreateInstance(&CLSID_WICImagingFactory, NULL, CLSCTX_INPROC_SERVER, &IID_IWICImagingFactory,
                         (void **)&fac));
    TRY(IWICImagingFactory_CreateStream(fac, &s));
    TRY(IWICStream_InitializeFromFilename(s, tmp, GENERIC_WRITE));
    TRY(IWICImagingFactory_CreateEncoder(fac, container, NULL, &enc));
    TRY(IWICBitmapEncoder_Initialize(enc, (IStream *)s, WICBitmapEncoderNoCache));
    TRY(IWICBitmapEncoder_CreateNewFrame(enc, &frame, photo_quality > 0 ? &options : NULL));
    if (options) {
        PROPBAG2 property = {.pstrName = L"ImageQuality"};
        VARIANT quality = {0};
        V_VT(&quality) = VT_R4;
        V_R4(&quality) = photo_quality / 100.f;
        TRY(IPropertyBag2_Write(options, 1, &property, &quality));
    }
    TRY(IWICBitmapFrameEncode_Initialize(frame, options));
    TRY(IWICBitmapFrameEncode_SetSize(frame, w, h));
    if (container == &GUID_ContainerFormatBmp)
        format = GUID_WICPixelFormat24bppBGR;
    TRY(IWICBitmapFrameEncode_SetPixelFormat(frame, &format));
    if (IsEqualGUID(&format, &input)) {
        for (int j = 0; j < h; j += 256) {
            int rows = min_i(h - j, 256);
            TRY(IWICBitmapFrameEncode_WritePixels(
                frame, rows, stride, (rows - 1) * stride + w * (color ? 4 : 1), pixels + (size_t)j * stride));
        }
    } else {
        TRY(IWICImagingFactory_CreateBitmapFromMemory(fac, w, h, &input, stride,
                                                      (h - 1) * stride + w * (color ? 4 : 1), pixels, &bitmap));
        TRY(IWICImagingFactory_CreateFormatConverter(fac, &conv));
        TRY(IWICFormatConverter_Initialize(conv, (IWICBitmapSource *)bitmap, &format, WICBitmapDitherTypeNone,
                                           NULL, 0, WICBitmapPaletteTypeCustom));
        TRY(IWICBitmapFrameEncode_WriteSource(frame, (IWICBitmapSource *)conv, NULL));
    }
    TRY(IWICBitmapFrameEncode_Commit(frame));
    TRY(IWICBitmapEncoder_Commit(enc));
    ok = true;
done:
    RELEASE(conv);
    RELEASE(bitmap);
    RELEASE(frame);
    RELEASE(options);
    RELEASE(enc);
    RELEASE(s);
    RELEASE(fac);
    if (ok && MoveFileExW(tmp, path, MOVEFILE_REPLACE_EXISTING))
        return true;
    DeleteFileW(tmp);
    return false;
}
bool save_surface(Surface *s, Str path) {
    GdiFlush();
    return encode(path, s->bits, s->w, s->h, s->w * 4, true, -1);
}
static bool within(const Image *im, Box b) {
    return im->data && b.w > 0 && b.h > 0 && b.x >= 0 && b.y >= 0 && b.x <= im->w - b.w && b.y <= im->h - b.h;
}
bool image_save(const Image *im, Box b, Str file) {
    return within(im, b) && encode(file, im->data + b.y * im->w + b.x, b.w, b.h, im->w, false, -1);
}
bool image_crop(Image *dst, const Image *src, Box b) {
    Image t = {0};
    if (!within(src, b) || !image_make(&t, b.w, b.h))
        return false;
    for (int y = 0; y < b.h; y++)
        memcpy(t.data + y * b.w, src->data + (y + b.y) * src->w + b.x, b.w);
    image_stats(&t);
    image_free(dst);
    *dst = t;
    return true;
}

static void paint(Image *im, int x, int y, int w, int h, int color) {
    x = clamp(x, 0, im->w);
    w = clamp(w, 0, im->w - x);
    for (int j = max_i(0, y); j < min_i(im->h, y + h); j++)
        memset(im->data + j * im->w + x, color, w);
}
static bool demo_image(Image *im, int model, int side, int pass, int passes) {
    if (model == 3 || !image_make(im, 1024, 6144))
        return false;
    const int left = pass ? 0 : 40, right = pass == passes - 1 ? 942 : 1024;
    im->demo_area = (Box){left, 456, right - left, 5565};
    const int cols = model == 1 ? 6 : 4, pitch = (right - left - 66) / cols;
    int base = side == 1 ? 69 : side ? 45 : 56, metal = side == 1 ? 162 : side ? 122 : 135;
    memset(im->data, side == 1 ? 28 : 19, im->w * im->h);
    paint(im, 0, 0, 1024, 145, 38);
    paint(im, 0, 146, 1024, 6, 82);
    int centers[] = {pass ? 143 : 82, pass == passes - 1 ? 932 : 903};
    for (int k = 0; k < 2; k++)
        for (int j = -58; j <= 58; j++)
            for (int i = -58; i <= 58; i++) {
                int radius = (int)sqrt(i * i + j * j);
                if (radius <= 58)
                    im->data[(j + 69) * 1024 + centers[k] + i] = radius > 53   ? 16
                                                                 : radius > 34 ? (u8)clamp(150 - i - j, 50, 246)
                                                                 : radius > 31 ? 92
                                                                               : 7;
            }
    paint(im, left, 396, right - left, 5700, base);
    paint(im, left + 6, 402, right - left - 12, 54, base + 18);
    int cross[] = {left + 65, (left + right) / 2, right - 65};
    for (int k = 0; k < 3; k++) {
        paint(im, cross[k] - 14, 427, 29, 4, 185);
        paint(im, cross[k] - 2, 415, 4, 29, 185);
    }
    for (int row = 0; row < 44; row++)
        for (int col = 0; col < cols; col++) {
            int x = left + 33 + col * pitch, y = 468 + row * 126, w = pitch - 12;
            paint(im, x, y, w, 114, base + 43);
            paint(im, x + 3, y + 3, w - 6, 108, base - 16);
            for (int k = 0; k < 6; k++) {
                int dx = x + 16 + k * (w - 42) / 5;
                paint(im, dx, y + 16, 9, 21, metal);
                paint(im, dx, y + 77, 9, 21, metal);
                paint(im, dx + 3, y + 37, 3, 40, base + 17);
            }
            paint(im, x + 22, y + 48, w - 44, 18, base + 44);
            int code = (row * cols + col + pass * 7 + side * 3 + model * 5) % 11;
            if (code == 2)
                paint(im, x + 30, y + 51, 11, 11, 2);
            if (code == 5)
                paint(im, x + w / 2, y + 25, side == 1 ? 24 : 8, side == 1 ? 5 : 11, 251);
            if (code == 9 && side == 2)
                paint(im, x + 55, y + 49, 5, 15, 1);
        }
    if (!pass)
        draw_demo_code(im, model, side);
    unsigned seed = 13 + pass * 27 + side;
    for (int i = 0; i < im->w * im->h; i++) {
        seed = 1664525u * seed + 1013904223u;
        im->data[i] = (u8)clamp(im->data[i] + (int)(seed >> 30) - 1, 0, 255);
    }
    image_stats(im);
    return true;
}
static Str tags[] = {L"pad0", L"PSR0", L"pad2"};
static bool resolve(Path dst, const Recipe *r, int side, int pass) {
    Path f;
    Str tag = tags[side];
    Path source;
    COPY(source, r->source);
    parent(source);
    Str dirs[] = {r->images, source};
    for (int i = 0; i < 2; i++) {
        Str dir = dirs[i];
        if (!*dir)
            continue;
        Str ext[] = {L"img", L"jpg", L"png", L"bmp", L"tif"};
        for (int j = 0; j < LEN(ext); j++) {
            fmt(f, L"%ls\\%ls-TeachImage_%ls-%d.%ls", dir, r->image_name, tag, pass, ext[j]);
            if (exists(f)) {
                copystr(dst, PATH_CAP, f);
                return true;
            }
        }
        fmt(f, L"%ls\\%ls-TeachImage_%ls-%d", dir, r->image_name, tag, pass);
        if (exists(f)) {
            copystr(dst, PATH_CAP, f);
            return true;
        }
        fmt(f, L"%ls\\%ls-TeachImage_%d-%d.jpg", dir, r->image_name, side, pass);
        if (exists(f)) {
            copystr(dst, PATH_CAP, f);
            return true;
        }
        fmt(f, L"%ls\\%d-%d.jpg", dir, side, pass);
        if (exists(f)) {
            copystr(dst, PATH_CAP, f);
            return true;
        }
        if (!pass) {
            fmt(f, L"%ls\\%ls_%ls.jpg", dir, r->image_name, side == 2 ? L"Open" : side_names[side]);
            if (exists(f)) {
                copystr(dst, PATH_CAP, f);
                return true;
            }
        }
    }
    return false;
}
// A gap such as .img, .img001, .img003 must not silently truncate the strip.
static bool has_later_slice(Str base, int count) {
    Path search;
    if (fmt(search, L"%ls???", base) < 0)
        return true;
    WIN32_FIND_DATAW fi;
    HANDLE dir = FindFirstFileW(search, &fi);
    if (dir == INVALID_HANDLE_VALUE)
        return GetLastError() != ERROR_FILE_NOT_FOUND;
    Str name = wcsrchr(base, L'\\');
    name = name ? name + 1 : base;
    size_t n = wcslen(name);
    bool missing = false;
    do {
        Str s = fi.cFileName;
        if ((fi.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || wcslen(s) != n + 3 || _wcsnicmp(s, name, n))
            continue;
        if (wcsspn(s + n, L"0123456789") == 3 && _wtoi(s + n) >= count) {
            missing = true;
            break;
        }
    } while (FindNextFileW(dir, &fi));
    FindClose(dir);
    return missing;
}
bool load_pass(Image *im, const Recipe *r, int side, int p) {
    if (r->demo >= 0)
        return demo_image(im, r->demo, side, p, r->passes);
    Path base;
    return resolve(base, r, side, p) && image_load_slices_oriented(im, base, r->ati_format);
}
static void flip_rows(u8 *buf, int w, int h) {
    u8 *tmp = malloc((size_t)w);
    if (!tmp)
        return;
    for (int k = 0; k < h / 2; k++) {
        u8 *a = buf + (size_t)k * w;
        u8 *b = buf + (size_t)(h - 1 - k) * w;
        memcpy(tmp, a, (size_t)w);
        memcpy(a, b, (size_t)w);
        memcpy(b, tmp, (size_t)w);
    }
    free(tmp);
}
bool image_load_slices(Image *im, Str base) {
    return image_load_slices_oriented(im, base, false);
}
bool image_load_slices_oriented(Image *im, Str base, bool flip_bottom_up) {
    if (!base || !*base || wcslen(base) + 4 > PATH_CAP)
        return false;
    Path file;
    int w = 0, h = 0, heights[200], n = 0;
    for (int j = 0; j < LEN(heights); j++) {
        if (j)
            fmt(file, L"%ls%03d", base, j);
        else
            COPY(file, base);
        if (!exists(file))
            break;
        int width;
        if (SDL_AtomicGet(&app.cancel))
            return false;
        if (!decode(file, NULL, 0, &width, heights + j) || (w && width != w) || h + heights[j] > 1000000)
            return false;
        w = width;
        h += heights[j];
        n++;
    }
    if (!n || has_later_slice(base, n))
        return false;
    Image t = {0};
    if (!image_make(&t, w, h))
        return false;
    int y = 0;
    for (int idx = 0; idx < n; idx++) {
        int j = flip_bottom_up ? (n - 1 - idx) : idx;
        if (j)
            fmt(file, L"%ls%03d", base, j);
        else
            COPY(file, base);
        if (SDL_AtomicGet(&app.cancel) || !decode(file, &t, y, NULL, NULL)) {
            image_free(&t);
            return false;
        }
        if (flip_bottom_up)
            flip_rows(t.data + (size_t)y * w, w, heights[j]);
        y += heights[j];
    }
    image_stats(&t);
    image_free(im);
    *im = t;
    return true;
}
bool image_series(const Recipe *r, Image *images, int side, Str dst) {
    int quality = number(r, 195, 1046, 1) ? clamp(number(r, 195, 1337, 92), 1, 100) : 0;
    for (int p = 0; p < r->passes; p++)
        if (!images[p].data || images[p].h > 200 * 2048)
            return false;
    if (!mkdirs(dst))
        return false;
    for (int i = 0; i < r->passes; i++) {
        Image *im = images + i;
        Path base, file;
        fmt(base, L"%ls\\%ls-TeachImage_%ls-%d.img", dst, r->name, tags[side], i);
        if (!im->data)
            return false;
        for (int y = 0; y < im->h; y += 2048) {
            if (y)
                fmt(file, L"%ls%03d", base, y / 2048);
            else
                COPY(file, base);
            if (!encode(file, im->data + (size_t)y * im->w, im->w, min_i(2048, im->h - y), im->w, false,
                        quality))
                return false;
        }
    }
    return true;
}

// IDs match DLG 360 and the CAM transform buttons. 1 / 2 are erosion / dilation.
static inline int median_three(int a, int b, int c) {
    return max_i(min_i(a, b), min_i(c, max_i(a, b)));
}
// The median of nine lies among the largest row minimum, the median
// of row medians and the smallest row maximum.
static inline int median_nine(const Image *im, int x, int y) {
    int a[3], b[3], c[3];
    for (int j = 0; j < 3; j++) {
        const u8 *p = im->data + clamp(y + j - 1, 0, im->h - 1) * im->w;
        int lo = p[max_i(0, x - 1)], mid = p[x], hi = p[min_i(im->w - 1, x + 1)];
        a[j] = min_i(lo, min_i(mid, hi));
        c[j] = max_i(lo, max_i(mid, hi));
        b[j] = lo + mid + hi - a[j] - c[j];
    }
    return median_three(max_i(a[0], max_i(a[1], a[2])), median_three(b[0], b[1], b[2]),
                        min_i(c[0], min_i(c[1], c[2])));
}
bool transform_image(const Image *im, Image *dest, int op, double param, int y) {
    if (!im->data || !isfinite(param) || fabs(param) > 1000000 || y > 1000000 || y < -1000000)
        return false;
    int w = im->w, h = im->h;
    Image t = {0};
    bool swap = op == 1225 || op == 1226;
    if (!image_make(&t, swap ? h : w, swap ? w : h))
        return false;
    double c = cos(param * M_PI / 180), s = sin(param * M_PI / 180), mx = (w - 1) * .5, my = (h - 1) * .5;
    int prior = -1;
    for (int j = 0; j < t.h; j++) {
        if (SDL_AtomicGet(&app.cancel)) {
            image_free(&t);
            return false;
        }
        if (app.job == 3 && j * 100 / t.h != prior) {
            prior = j * 100 / t.h;
            PostMessageW(app.hwnd, WM_REFRESH, prior, 0);
        }
        if (op == 1002 || op == 1224) {
            memcpy(t.data + j * w, im->data + (h - j - 1) * w, w);
            continue;
        }
        if (op == 2826 || op == 1221) {
            for (int i = 0; i < w; i++)
                t.data[j * w + i] = im->data[j * w + w - i - 1];
            continue;
        }
        if (op == 1006 && param < 5) {
            for (int i = 0; i < w; i++)
                t.data[j * w + i] = (u8)median_nine(im, i, j);
            continue;
        }
        for (int i = 0; i < t.w; i++) {
            int v = 0;
            switch (op) {
                case 2825:
                    v = sample(im, i - (int)param, j - y);
                    break;

                case 1225:
                    v = sample(im, j, i);
                    break;
                case 1226:
                    v = sample(im, w - j - 1, i);
                    break;
                case 1007:
                    v = sample(im, (int)round(mx + c * (i - mx) + s * (j - my)),
                               (int)round(my - s * (i - mx) + c * (j - my)));
                    break;
                case 1:
                case 2: {
                    const int radius = clamp((int)param / 2, 1, 3);
                    v = op == 1 ? 255 : 0;
                    for (int dy = max_i(0, j - radius); dy <= min_i(h - 1, j + radius); dy++) {
                        const u8 *p = im->data + dy * w;
                        for (int dx = max_i(0, i - radius); dx <= min_i(w - 1, i + radius); dx++)
                            v = op == 1 ? min_i(v, p[dx]) : max_i(v, p[dx]);
                    }
                    break;
                }
                case 1006: {
                    int radius = clamp((int)param / 2, 1, 3), a[49], n = 0;
                    for (int dy = -radius; dy <= radius; dy++)
                        for (int dx = -radius; dx <= radius; dx++) {
                            int p = sample(im, clamp(i + dx, 0, w - 1), clamp(j + dy, 0, h - 1)), pos = n++;
                            while (pos && a[pos - 1] > p) {
                                a[pos] = a[pos - 1];
                                pos--;
                            }
                            a[pos] = p;
                        }
                    v = a[n / 2];
                    break;
                }
                case 3:
                    v = sample(im, i, j) >= param ? 255 : 0;
                    break;
                default:
                    image_free(&t);
                    return false;
            }
            t.data[j * t.w + i] = (u8)v;
        }
    }
    Box b = im->demo_area;
    if (b.w) {
        if (op == 1002 || op == 1224)
            b.y = h - b.y - b.h;
        if (op == 2826 || op == 1221)
            b.x = w - b.x - b.w;
        if (swap)
            b = (Box){b.y, op == 1226 ? w - b.w - b.x : b.x, b.h, b.w};
        if (op == 2825) {
            b.x += (int)param;
            b.y += y;
        }
        if (op == 1007) {
            Alignment rotation = {.degrees = param,
                                  .cosine = c,
                                  .sine = s,
                                  .tx = mx - mx * c + my * s,
                                  .ty = my - mx * s - my * c};
            b = aligned_box(b, &rotation);
        }
        int left = clamp(b.x, 0, t.w), top = clamp(b.y, 0, t.h);
        int right = clamp(b.x + b.w, 0, t.w), bottom = clamp(b.y + b.h, 0, t.h);
        if (left < right && top < bottom)
            t.demo_area = (Box){left, top, right - left, bottom - top};
    }
    image_stats(&t);
    image_free(dest);
    *dest = t;
    return true;
}
bool image_op(Image *im, int op, double param, int y) {
    return transform_image(im, im, op, param, y);
}
