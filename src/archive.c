#include "aoi.h"
#include <miniz.h>
#include <string.h>
#include <errno.h>
#include <stdlib.h>

static const char report_header[] = "side,pass,block,code,x,y,width,height,area";

static bool decimal(const char **cursor, int *value, char stop) {
    char *end;
    errno = 0;
    long n = strtol(*cursor, &end, 10);
    if (errno || end == *cursor || *end != stop || n < INT_MIN || n > INT_MAX)
        return false;
    *value = (int)n;
    *cursor = end + (stop != 0);
    return true;
}
static bool row_data(const char *s, int *side, Defect *d) {
    if (!decimal(&s, side, ',') || !decimal(&s, &d->p, ',') || !decimal(&s, &d->block, ','))
        return false;
    if (*s < 'a' || *s > 'n' || s[1] != ',')
        return false;
    d->rank = *s - 'a';
    s += 2;
    Box *b = &d->box;
    if (!decimal(&s, &b->x, ',') || !decimal(&s, &b->y, ',') || !decimal(&s, &b->w, ',') ||
        !decimal(&s, &b->h, ',') || !decimal(&s, &d->area, 0))
        return false;
    return (unsigned)*side < 3 && (unsigned)d->p < MAX_PASSES && d->area >= 0 && (unsigned)d->block < 10000 &&
           b->w > 0 && b->h > 0 && b->w <= 100020 && b->h <= 1000020 && b->x >= -10 && b->x < 100000 &&
           b->y >= -10 && b->y < 1000000;
}
static bool read_report(Str path, const Image *images, int passes, int expected) {
    FILE *f = _wfopen(path, L"rb");
    if (!f)
        return false;
    Results *out = &app.pending;
    memset(out, 0, sizeof(*out));
    out->side = expected < 0 ? 0 : expected;
    char s[512];
    bool ok = fgets(s, sizeof(s), f) != NULL;
    if (ok) {
        s[strcspn(s, "\r\n")] = 0;
        const char *line = !strncmp(s, "\xef\xbb\xbf", 3) ? s + 3 : s;
        ok = !strcmp(line, report_header);
    }
    bool seen[10000] = {0};
    while (ok && fgets(s, sizeof(s), f)) {
        Defect d = {0};
        int side;
        s[strcspn(s, "\r\n")] = 0;
        if (!row_data(s, &side, &d) || out->n == MAX_NG || d.p >= passes ||
            (expected >= 0 && expected != side) || (out->n && side != out->side)) {
            ok = false;
            break;
        }
        if (images) {
            const Image *im = images + d.p;
            Box b = d.box;
            if (!im->data || b.x + b.w > im->w + 10 || b.y + b.h > im->h + 10) {
                ok = false;
                break;
            }
        }
        out->side = side;
        out->blocks += !seen[d.block];
        seen[d.block] = true;
        out->items[out->n++] = d;
    }
    if (ferror(f))
        ok = false;
    if (fclose(f))
        ok = false;
    return ok;
}
static void accept_report(void) {
    app.results = app.pending;
    app.results.valid = true;
    app.rv_page = 0;
    app.selected = -1;
    app.auto_run = app.live = false;
}
bool report_io(Str file, bool save) {
    if (!save) {
        if (!read_report(file, app.loaded ? app.img : NULL, app.loaded ? image_count() : MAX_PASSES,
                         app.loaded ? app.side : -1))
            return false;
        accept_report();
        dialog_refresh();
        return true;
    }
    Path tmp;
    if (fmt(tmp, L"%ls.%lu.csvtmp", file, GetCurrentProcessId()) < 0)
        return false;
    FILE *f = _wfopen(tmp, L"wb");
    if (!f)
        return false;
    fprintf(f, "%s\r\n", report_header);
    for (int i = 0; i < app.results.n; i++) {
        Defect d = app.results.items[i];
        Box b = d.box;
        fprintf(f, "%d,%d,%d,%c,%d,%d,%d,%d,%d\r\n", app.results.side, d.p, d.block, 'a' + d.rank, b.x, b.y,
                b.w, b.h, d.area);
    }
    bool ok = !ferror(f);
    if (fclose(f))
        ok = false;
    if (ok && MoveFileExW(tmp, file, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        return true;
    DeleteFileW(tmp);
    return false;
}

static bool add_file(mz_zip_archive *zip, Str from, const char *name, int compression) {
    FILE *f = _wfopen(from, L"rb");
    if (!f)
        return false;
    _fseeki64(f, 0, SEEK_END);
    int64_t size = _ftelli64(f);
    rewind(f);
    bool ok =
        size >= 0 && mz_zip_writer_add_cfile(zip, name, f, size, NULL, NULL, 0, compression, NULL, 0, NULL, 0);
    fclose(f);
    return ok;
}
static bool write_review(Str path, const Results *r) {
    FILE *f = _wfopen(path, L"wb");
    if (!f)
        return false;
    fprintf(f, "AOI-REVIEW 1\t%d\r\n", r->ms);
    for (int i = 0; i < image_count(); i++) {
        Box demo = app.img[i].demo_area;
        if (demo.w)
            fprintf(f, "D\t%d\t%d\t%d\t%d\t%d\r\n", i, demo.x, demo.y, demo.w, demo.h);
        const Alignment *a = r->alignment + i;
        if (!a->hits)
            continue;
        fprintf(f, "A\t%d\t%d\t%d\t%d\t%d\t%.17g\t%.17g\t%.17g\t%.17g\r\n", i, a->dx, a->dy, a->hits,
                a->anchors, a->confidence, a->degrees, a->tx, a->ty);
    }
    bool ok = true;
    for (int i = 0; i < r->reads; i++) {
        const MatrixRead *m = r->codes + i;
        Box b = m->box;
        char text[CODE_LENGTH * 4];
        if (!WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, m->text, -1, text, sizeof(text), NULL, NULL) ||
            strpbrk(text, "\r\n\t")) {
            ok = false;
            break;
        }
        fprintf(f, "M\t%d\t%d\t%d\t%d\t%d\t%d\t%s\r\n", m->pass, m->customer, b.x, b.y, b.w, b.h, text);
    }
    if (ferror(f))
        ok = false;
    if (fclose(f))
        ok = false;
    return ok;
}
static bool read_review(Str path, Results *r, Image *images, int passes) {
    FILE *f = _wfopen(path, L"rb");
    if (!f)
        return false;
    char line[2048];
    int n = 0;
    bool ok = fgets(line, sizeof(line), f) && sscanf(line, "AOI-REVIEW 1\t%d %n", &r->ms, &n) == 1 &&
              !line[n] && r->ms >= 0;
    while (ok && fgets(line, sizeof(line), f)) {
        line[strcspn(line, "\r\n")] = 0;
        n = 0;
        if (line[0] == 'D') {
            int p;
            Box b;
            if (sscanf(line, "D\t%d\t%d\t%d\t%d\t%d%n", &p, &b.x, &b.y, &b.w, &b.h, &n) != 5 || !n || line[n] ||
                p < 0 || p >= passes || images[p].demo_area.w || b.x < 0 || b.y < 0 || b.w < 1 || b.h < 1 ||
                b.x > images[p].w - b.w || b.y > images[p].h - b.h ||
                !((images[p].w == 1024 && images[p].h == 6144) ||
                  (images[p].w == 6144 && images[p].h == 1024))) {
                ok = false;
                break;
            }
            images[p].demo_area = b;
        } else if (line[0] == 'A') {
            Alignment a = {0};
            int pass;
            if (sscanf(line, "A\t%d\t%d\t%d\t%d\t%d\t%lf\t%lf\t%lf\t%lf%n", &pass, &a.dx, &a.dy, &a.hits,
                       &a.anchors, &a.confidence, &a.degrees, &a.tx, &a.ty, &n) != 9 ||
                !n || line[n] || pass < 0 || pass >= passes || r->alignment[pass].hits || a.hits < 1 ||
                a.anchors < a.hits || a.anchors > 32 || a.dx < -128 || a.dx > 128 || a.dy < -128 ||
                a.dy > 128 || !isfinite(a.confidence) || a.confidence < 0 || a.confidence > 1.00001 ||
                !isfinite(a.degrees) || fabs(a.degrees) >= 90 || !isfinite(a.tx) || !isfinite(a.ty) ||
                fabs(a.tx) > 2000000 || fabs(a.ty) > 2000000) {
                ok = false;
                break;
            }
            a.cosine = cos(a.degrees * M_PI / 180.);
            a.sine = sin(a.degrees * M_PI / 180.);
            r->alignment[pass] = a;
        } else if (line[0] == 'M' && r->reads < MAX_CODES) {
            int p, customer;
            Box b;
            if (sscanf(line, "M\t%d\t%d\t%d\t%d\t%d\t%d%n", &p, &customer, &b.x, &b.y, &b.w, &b.h, &n) != 6 ||
                !n || line[n] != '\t' || !line[n + 1] || p < 0 || p >= passes || (unsigned)customer > 1 ||
                b.x < 0 || b.y < 0 || b.w < 1 || b.h < 1 || b.x > images[p].w - b.w ||
                b.y > images[p].h - b.h) {
                ok = false;
                break;
            }
            MatrixRead *m = r->codes + r->reads++;
            m->pass = p;
            m->customer = customer;
            m->box = b;
            ok = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, line + n + 1, -1, m->text, CODE_LENGTH) > 1;
        } else
            ok = false;
    }
    if (ferror(f))
        ok = false;
    fclose(f);
    return ok;
}

static bool write_snapshot(mz_zip_archive *zip, Str scratch) {
    int passes = image_count();
    if (!app.loaded || passes > MAX_PASSES || passes < 1)
        return false;
    char meta[80];
    int n = snprintf(meta, sizeof(meta), "AOI-IMAGE 3 %d %d %d %d\r\n", passes, app.side, app.results.valid,
                     app.results.overflow);
    if (!mz_zip_writer_add_mem(zip, "aoi.txt", meta, n, MZ_BEST_SPEED))
        return false;
    for (int i = 0; i < passes; i++) {
        char name[32];
        snprintf(name, sizeof(name), "channel%d.png", i);
        Image *img = app.img + i;
        if (!image_save(img, (Box){0, 0, img->w, img->h}, scratch) || !add_file(zip, scratch, name, 0))
            return false;
    }
    return report_io(scratch, true) && add_file(zip, scratch, "defects.csv", MZ_BEST_SPEED) &&
           write_review(scratch, &app.results) && add_file(zip, scratch, "review.tsv", MZ_BEST_SPEED);
}
// Never use an archive entry path as a local destination. Only known names
// are streamed into a private scratch file with a per-entry size limit.
static bool extract(mz_zip_archive *zip, const char *name, Str scratch, size_t limit) {
    int i = mz_zip_reader_locate_file(zip, name, NULL, 0);
    mz_zip_archive_file_stat z;
    if (i < 0 || !mz_zip_reader_file_stat(zip, i, &z) || z.m_uncomp_size > limit || z.m_is_encrypted)
        return false;
    FILE *f = _wfopen(scratch, L"wb");
    if (!f)
        return false;
    bool ok = mz_zip_reader_extract_to_cfile(zip, i, f, 0);
    if (fclose(f))
        ok = false;
    return ok;
}
static bool read_snapshot(mz_zip_archive *zip, Str scratch) {
    char meta[80] = {0};
    int passes, side, valid = 1, overflow = 0, version, used = 0;
    if (!mz_zip_reader_extract_file_to_mem(zip, "aoi.txt", meta, sizeof(meta) - 1, 0) ||
        sscanf(meta, "AOI-IMAGE %d", &version) != 1 || version < 1 || version > 3 ||
        (version == 1 ? sscanf(meta, "AOI-IMAGE 1 %d %d %n", &passes, &side, &used) != 2
                      : sscanf(meta, "AOI-IMAGE %d %d %d %d %d %n", &version, &passes, &side, &valid, &overflow,
                               &used) != 5) ||
        !used || meta[used] || (unsigned)valid > 1 || (unsigned)overflow > 1 || passes < 1 ||
        passes > MAX_PASSES || side < 0 || side > 2 ||
        mz_zip_reader_get_num_files(zip) > MAX_PASSES + (version == 3 ? 3 : 2))
        return false;
    Image images[MAX_PASSES] = {0};
    bool ok = false;
    for (int i = 0; i < passes; i++) {
        char name[32];
        snprintf(name, sizeof(name), "channel%d.png", i);
        if (!extract(zip, name, scratch, 1100u << 20) || !image_load(images + i, scratch))
            goto done;
    }
    if (!extract(zip, "defects.csv", scratch, 2u << 20) || !read_report(scratch, images, passes, side))
        goto done;
    if (version == 3 && (!extract(zip, "review.tsv", scratch, 128u << 10) ||
                         !read_review(scratch, &app.pending, images, passes)))
        goto done;
    accept_report();
    app.review_passes = passes;
    app.results.valid = valid || app.results.n;
    app.results.overflow = !!overflow;
    app.results.side = side;
    app.side = side;
    app.loaded = true;
    app.auto_run = app.live = false;
    app.frame_seq++;
    for (int i = 0; i < MAX_PASSES; i++) {
        image_free(app.img + i);
        app.img[i] = images[i];
        images[i] = (Image){0};
    }
    V = (View){.zoom = 1, .modifying = -1};
    for (Dialog *d = app.dialogs; d; d = d->next)
        if (d->canvas)
            d->view = V;
    dialog_refresh();
    ok = true;
done:
    for (int i = 0; i < MAX_PASSES; i++)
        image_free(images + i);
    return ok;
}
bool archive_io(Str path, bool save) {
    Str ext = wcsrchr(path, L'.');
    if (ext && !_wcsicmp(ext, L".csv"))
        return (!save || app.results.valid) && report_io(path, save);
    if (!ext || _wcsicmp(ext, L".zip"))
        return false;
    Path scratch, tmp;
    fmt(scratch, L"%ls\\Temp\\AOI-%lu-%llu.png", app.work, GetCurrentProcessId(), GetTickCount64());
    if (fmt(tmp, L"%ls.%lu.tmp", path, GetCurrentProcessId()) < 0)
        return false;
    FILE *f = _wfopen(save ? tmp : path, save ? L"w+b" : L"rb");
    if (!f)
        return false;
    mz_zip_archive zip = {0};
    bool ok = false;
    if (save) {
        if (mz_zip_writer_init_cfile(&zip, f, 0)) {
            ok = write_snapshot(&zip, scratch) && mz_zip_writer_finalize_archive(&zip);
            if (!mz_zip_writer_end(&zip))
                ok = false;
        }
    } else if (mz_zip_reader_init_cfile(&zip, f, 0, 0)) {
        ok = read_snapshot(&zip, scratch);
        mz_zip_reader_end(&zip);
    }
    if (fclose(f))
        ok = false;
    DeleteFileW(scratch);
    if (save) {
        if (ok)
            ok = MoveFileExW(tmp, path, MOVEFILE_REPLACE_EXISTING);
        if (!ok)
            DeleteFileW(tmp);
    }
    return ok;
}
