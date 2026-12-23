#include "aoi.h"
#include <string.h>

static const char *ext_keys[] = {"PSR Pattern maskII Enable",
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
static const char *ext_triggers[] = {"Normal", "LPR", "PSR", "Slot", "PSR ReInsp"};

void extension_page(Dialog *d) {
    int row = min_i(26, (d->h - 98) / 18);
    widget(d, L"STATIC", -1, L"Tolerance  (.tol_exp)", SS_LEFT, 16, 14, 244, 20);
    for (int i = 0; i < LEN(ext_keys); i++) {
        wchar_t s[100];
        fmt(s, L"%hs", ext_keys[i]);
        widget(d, L"STATIC", -1, s, SS_CENTERIMAGE, 16, 42 + i * row, 168, row);
        widget(d, L"EDIT", 8100 + i, value(&R, 410, 8100 + i, L""), ES_AUTOHSCROLL | WS_TABSTOP, 187,
               42 + i * row, 65, row - 2);
    }
    widget(d, L"STATIC", -1, L"Trigger distances and stretching", SS_LEFT, 280, 14, 370, 20);
    Str cols[] = {L"TriggerDist", L"Inner", L"Outer"};
    for (int i = 0; i < 3; i++)
        widget(d, L"STATIC", -1, cols[i], SS_CENTERIMAGE, 364 + 81 * i, 42, 77, row);
    for (int i = 0; i < 13; i++) {
        wchar_t s[100];
        if (i < 5)
            fmt(s, L"%hs", ext_triggers[i]);
        else
            fmt(s, L"%ls [%d]", i < 9 ? L"PSR" : L"ReInsp", (i - 5) % 4);
        widget(d, L"STATIC", -1, s, SS_CENTERIMAGE, 280, 42 + (1 + i) * row, 82, row);
        for (int j = 0; j < 3; j++) {
            int id = 8200 + i * 3 + j;
            widget(d, L"EDIT", id, value(&R, 410, id, L""), ES_AUTOHSCROLL | WS_TABSTOP, 364 + 81 * j,
                   42 + (1 + i) * row, 75, row - 2);
        }
    }
    widget(d, L"STATIC", -1,
           L"Blank fields keep the current defaults. Press Apply to update the working recipe, then Save to "
           L"create a sandbox copy.",
           SS_LEFT, 280, 42 + 14 * row, 334, 58);
    widget(d, L"BUTTON", 1, L"Apply", WS_TABSTOP | BS_DEFPUSHBUTTON, 414, d->h - 42, 90, 27);
    widget(d, L"BUTTON", 2, L"Cancel", WS_TABSTOP, 516, d->h - 42, 90, 27);
}
bool extension_apply(Dialog *d) {
    for (int pass = 0; pass < 2; pass++)
        for (int j = 0; j < 17 + 13 * 3; j++) {
            int id = j < 17 ? 8100 + j : 8200 + j - 17;
            wchar_t s[96];
            GetDlgItemTextW(d->hwnd, id, s, LEN(s));
            if (!*s || !wcscmp(s, value(&R, 410, id, L"")))
                continue;
            wchar_t *after;
            double v = wcstod(s, &after);
            if (*after || !isfinite(v) || fabs(v) > 1e8 || ((j < 17 || (j - 17) % 3 == 0) && floor(v) != v)) {
                SetFocus(GetDlgItem(d->hwnd, id));
                status(L"Invalid parameter at field %d.", id);
                return false;
            }
            if (pass) {
                set_value(&R, 410, id, s);
                set_number(&R, 410, edit_flag_ext(id), 1);
            }
        }
    return true;
}
