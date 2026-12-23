#include "aoi.h"
#include <string.h>
#include <ctype.h>

static const char *keys[] = {"PSR Pattern maskII Enable",
                             "Scratch Level",
                             "Scratch Size",
                             "Scratch mask Size",
                             "Ext5 Enable",
                             "Bright Pit Level",
                             "Bright Pit Size",
                             "Pit Level",
                             "Pit Size",
                             "Discolor Level",
                             "Discolor Size",
                             "Open Level",
                             "AbsGV",
                             "AMM",
                             "RelativeSpec(RS)",
                             "AbsOpen MinGV",
                             "AbsOpen MaxGV"};
static const char *triggers[] = {"Normal", "LPR", "PSR", "Slot", "PSR ReInsp"};
// GDD 12.2.5 lays out four int32 trigger distances followed by two
// arrays of four IEEE binary32 values. The other bytes are device data.
typedef struct {
    Str suffix;
    int size, offset, row, section;
} TriggerRecord;
static const TriggerRecord records[] = {
    {L"ctt", 164, 0x6C, 0, 1}, {L"ctt_PSR", 144, 0x5C, 5, 3}, {L"ctt_ReInsp", 96, 0, 9, 4}};
static const int demo_dist[3][4] = {{8, 8, 5, 0}, {8, 0, 0, 0}, {12, 0, 0, 0}};
static const int first_row[] = {0, 0, 4, 5, 9}, row_count[] = {17, 4, 1, 4, 4};
static int field(int section, int row) {
    return section ? 8200 + row * 3 : 8100 + row;
}
int edit_flag_ext(int id) {
    return id < 8200 ? 8000 : id < 8212 ? 8001 : id < 8215 ? 8002 : id < 8227 ? 8003 : 8004;
}
static bool trigger_io(Recipe *r, Str stem, bool save) {
    _Static_assert(sizeof(float) == 4 && sizeof(int) == 4, "32-bit recipe elements");
    for (int group = 0; group < LEN(records); group++) {
        const TriggerRecord *rec = records + group;
        Path from, to;
        fmt(from, L"%ls.%ls", r->source, rec->suffix);
        fmt(to, L"%ls.%ls", stem, rec->suffix);
        bool source = *r->source && exists(from);
        bool edited = number(r, 410, 8000 + rec->section, 0) != 0;
        if (!source && r->demo < 0 && (!save || !edited))
            continue;
        u8 block[164] = {0};
        if (source) {
            size_t n;
            u8 *data = read_bytes(from, &n, sizeof(block));
            if (!data || n != (size_t)rec->size) {
                free(data);
                return false;
            }
            memcpy(block, data, n);
            free(data);
        }
        if (!save || edited || !source) {
            for (int row = 0; row < 4; row++) {
                int dist = demo_dist[group][row];
                float inner = dist ? 2.f : 0.f, outer = inner;
                u8 *at = block + rec->offset + 4 * row;
                int id = field(rec->section, rec->row + row);
                if (save) {
                    dist = number(r, 410, id, 0);
                    inner = (float)_wtof(value(r, 410, id + 1, L"0"));
                    outer = (float)_wtof(value(r, 410, id + 2, L"0"));
                    if (!isfinite(inner) || !isfinite(outer))
                        return false;
                    memcpy(at, &dist, 4);
                    memcpy(at + 16, &inner, 4);
                    memcpy(at + 32, &outer, 4);
                } else {
                    if (source) {
                        memcpy(&dist, at, 4);
                        memcpy(&inner, at + 16, 4);
                        memcpy(&outer, at + 32, 4);
                    }
                    if (!isfinite(inner) || !isfinite(outer))
                        return false;
                    wchar_t number_text[48];
                    set_number(r, 410, id, dist);
                    fmt(number_text, L"%.9g", (double)inner);
                    set_value(r, 410, id + 1, number_text);
                    fmt(number_text, L"%.9g", (double)outer);
                    set_value(r, 410, id + 2, number_text);
                }
            }
        }
        if (save && !write_bytes(to, block, (size_t)rec->size))
            return false;
    }
    return true;
}
void trigger_defaults(Recipe *r) {
    trigger_io(r, L"", false);
}

static int key_index(const char *line, int section) {
    const char *end = strchr(line, ':');
    if (!end)
        return -1;
    while (end > line && isspace((unsigned char)end[-1]))
        end--;
    if (!section) {
        for (int i = 0; i < LEN(keys); i++)
            if (strlen(keys[i]) == (size_t)(end - line) && !_strnicmp(keys[i], line, end - line))
                return i;
    } else {
        for (int j = 4; j >= 0; j--) {
            size_t len = strlen(triggers[j]);
            if (!_strnicmp(line, triggers[j], len) && isspace((unsigned char)line[len]) &&
                strstr(line + len, "TriggerDist"))
                return (section == 2) == (j == 4) ? (j == 4 ? 4 : j + first_row[section]) : -1;
        }
    }
    return -1;
}
static void parse_row(Recipe *r, int section, int row, const char *line) {
    const char *p = line;
    int id = field(section, row);
    for (int i = 0; i < (section ? 3 : 1); i++) {
        p = strchr(p, ':');
        if (!p)
            break;
        char *after;
        double v = strtod(++p, &after);
        if (p == after || !isfinite(v) || fabs(v) > 1e8)
            break;
        wchar_t s[64];
        fmt(s, L"%.9g", v);
        set_value(r, 410, id + i, s);
        p = after;
    }
}
static bool output_row(FILE *f, const Recipe *r, int section, int row) {
    int id = field(section, row);
    if (!section)
        return fprintf(f, "%s:%d\r\n", keys[row], number(r, 410, id, 0)) >= 0;
    return fprintf(f, "%s TriggerDist : %d\t  Inner Stretching : %.9g\tOuterStretching : %.9g\r\n",
                   triggers[row - first_row[section] + (section == 2 ? 4 : 0)], number(r, 410, id, 0),
                   _wtof(value(r, 410, id + 1, L"0")), _wtof(value(r, 410, id + 2, L"0"))) >= 0;
}
// Preserve unknown keys and comments, and keep unedited source files byte-for-byte.
bool extension_io(Recipe *r, Str stem, bool save, int only) {
    Str suffix[] = {L"tol_exp", L"ctt1", L"prm_PSR1", L"ctt_PSR1", L"ctt_ReInsp1"};
    for (int section = 0; section < LEN(suffix); section++) {
        if (only && only != (section ? 32775 : 32774))
            continue;
        Path src, dst;
        fmt(src, L"%ls.%ls", r->source, suffix[section]);
        fmt(dst, L"%ls.%ls", stem, suffix[section]);
        bool original = *r->source && exists(src);
        bool edited = number(r, 410, 8000 + section, 0);
        if (save && !edited && original) {
            if (!CopyFileW(src, dst, TRUE))
                return false;
            continue;
        }
        if (!original && (!save || (!edited && r->demo < 0)))
            continue;
        FILE *in = original ? _wfopen(src, L"rb") : NULL;
        if (original && !in)
            return false;
        FILE *out = save ? _wfopen(dst, L"wb") : NULL;
        if (save && !out) {
            if (in)
                fclose(in);
            return false;
        }
        char line[2048];
        bool seen[17] = {0};
        bool ok = true;
        while (in && fgets(line, LEN(line), in)) {
            char *p = line;
            while (*p == ' ' || *p == '\t')
                p++;
            int k = key_index(p, section);
            if (k < 0) {
                if (out && fputs(line, out) < 0)
                    ok = false;
                continue;
            }
            seen[k] = true;
            if (out)
                ok = ok && output_row(out, r, section, k);
            else
                parse_row(r, section, k, p);
        }
        if (in) {
            if (ferror(in))
                ok = false;
            fclose(in);
        }
        if (out) {
            for (int i = first_row[section]; i < first_row[section] + row_count[section]; i++)
                if (!seen[i] && value(r, 410, field(section, i), NULL))
                    ok = ok && output_row(out, r, section, i);
            if (fclose(out))
                ok = false;
        }
        if (!ok)
            return false;
    }
    return (only && only != 32775) || trigger_io(r, stem, save);
}
