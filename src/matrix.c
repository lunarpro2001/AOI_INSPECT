#include "aoi.h"
#include <dmtx.h>
#include <string.h>

// Use the image pitch directly. The caller owns the pixels, including
// when the decoder borrows a subrectangle from a mapped full strip.
bool read_matrix(const Image *im, Box b, wchar_t out[CODE_LENGTH]) {
    *out = 0;
    if (!im->data || b.x < 0 || b.y < 0 || b.w < 10 || b.h < 10 || b.x > im->w - b.w || b.y > im->h - b.h)
        return false;
    int scale = max_i(1, (max_i(b.w, b.h) + 2047) / 2048);
    if (min_i(b.w, b.h) / scale < 10)
        return false;
    DmtxImage *input = dmtxImageCreate(im->data + (size_t)b.y * im->w + b.x, b.w, b.h, DmtxPack8bppK);
    if (!input)
        return false;
    dmtxImageSetProp(input, DmtxPropRowPadBytes, im->w - b.w);
    DmtxDecode *reader = dmtxDecodeCreate(input, scale);
    if (reader) {
        DmtxTime until = dmtxTimeAdd(dmtxTimeNow(), 200);
        dmtxDecodeSetProp(reader, DmtxPropScanGap, 2);
        while (!SDL_AtomicGet(&app.cancel) && !dmtxTimeExceeded(until)) {
            DmtxRegion *region = dmtxRegionFindNext(reader, &until);
            if (!region)
                break;
            DmtxMessage *msg = dmtxDecodeMatrixRegion(reader, region, DmtxUndefined);
            dmtxRegionDestroy(&region);
            if (!msg)
                continue;
            // Display text only. Do not allow control characters to insert
            // rows into operation history or native result lists.
            int n = msg->outputIdx;
            if (n > 0 && (size_t)n <= msg->outputSize && n < CODE_LENGTH * 4) {
                int chars = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, (char *)msg->output, n, out,
                                                CODE_LENGTH - 1);
                if (!chars)
                    chars = MultiByteToWideChar(28591, 0, (char *)msg->output, n, out, CODE_LENGTH - 1);
                out[chars] = 0;
                for (int i = 0; i < chars; i++)
                    if (out[i] < 32 || out[i] == 127)
                        out[i] = L'·';
            }
            dmtxMessageDestroy(&msg);
            if (*out)
                break;
        }
        dmtxDecodeDestroy(&reader);
    }
    dmtxImageDestroy(&input);
    return *out != 0;
}

// The printed mark is generated before the deterministic camera noise.
// It must be found and decoded from pixel data just like an imported mark.
void draw_demo_code(Image *im, int model, int side) {
    DmtxEncode *enc = dmtxEncodeCreate();
    if (!enc)
        return;
    dmtxEncodeSetProp(enc, DmtxPropModuleSize, 7);
    dmtxEncodeSetProp(enc, DmtxPropMarginSize, 15);
    dmtxEncodeSetProp(enc, DmtxPropPixelPacking, DmtxPack8bppK);
    unsigned char text[32];
    int n = snprintf((char *)text, sizeof(text), "LOT%02d-%s", model + 1,
                     side == 0   ? "PAD"
                     : side == 1 ? "PSR"
                                 : "RE");
    if (dmtxEncodeDataMatrix(enc, n, text) == DmtxPass) {
        DmtxImage *img = enc->image;
        int x0 = (im->w - img->width) / 2, y0 = 270 - img->height / 2;
        if (x0 >= 0 && y0 >= 0 && y0 + img->height <= im->h) {
            for (int y = 0; y < img->height; y++) {
                const u8 *src = img->pxl + y * img->rowSizeBytes;
                u8 *dst = im->data + (size_t)(y + y0) * im->w + x0;
                for (int x = 0; x < img->width; x++)
                    dst[x] = src[x] ? 204 : 36;
            }
        }
    }
    dmtxEncodeDestroy(&enc);
}
