/* Host tests for applet/source/uilogic.h */
#include <stdio.h>
#include "uilogic.h"

static size_t fit_4(size_t first, void *arg) { (void)first; (void)arg; return 4; }
static size_t fit_all(size_t first, void *arg) { (void)first; (void)arg; return 99; }
static size_t fit_none(size_t first, void *arg) { (void)first; (void)arg; return 0; }
static size_t fit_var(size_t first, void *arg) {
    (void)arg;
    static const float width[] = {6, 6, 14, 2, 2, 2, 2, 2, 2, 2};
    float x = 0;
    size_t i = first;
    for (; i < sizeof width / sizeof width[0]; i++) {
        if (i > first && x + width[i] > 30) break;
        x += width[i] + 10;
    }
    return i - first;
}
static size_t fit_wide(size_t first, void *arg) {
    (void)arg;
    static const float width[] = {40, 8, 8, 50};
    float x = 0;
    size_t i = first;
    for (; i < sizeof width / sizeof width[0]; i++) {
        if (i > first && x + width[i] > 30) break;
        x += width[i] + 10;
    }
    return i - first;
}

static int fails, total;
#define CHECK(c) do { total++; if (!(c)) { fails++; printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); } } while (0)

int main(void) {
    /* cursor: blinks 30 frames on / 32 off, hidden while the hint text is shown */
    CHECK(ui_cursor_shown(0, 0) && ui_cursor_shown(29, 0) && !ui_cursor_shown(30, 0) && !ui_cursor_shown(61, 0) && ui_cursor_shown(62, 0));
    for (unsigned f = 0; f < 130; f++) CHECK(!ui_cursor_shown(f, 1));

    /* candidate source: pred_on, reading_len, romaji_len, tap_key */
    CHECK(ui_cands_source(0, 3, 0, 0) == UI_CANDS_NONE);     /* dictionary tab off */
    CHECK(ui_cands_source(0, 3, 0, 5) == UI_CANDS_NONE);
    CHECK(ui_cands_source(1, 0, 0, 0) == UI_CANDS_NONE);     /* no reading */
    CHECK(ui_cands_source(1, 0, 0, 5) == UI_CANDS_NONE);
    CHECK(ui_cands_source(1, 0, 2, 0) == UI_CANDS_NONE);     /* romaji only ("k") */
    CHECK(ui_cands_source(1, 2, 1, 0) == UI_CANDS_NONE);     /* reading + pending romaji: unchanged behaviour */
    CHECK(ui_cands_source(1, 2, 0, 0) == UI_CANDS_LIVE);
    CHECK(ui_cands_source(1, 1, 0, 3) == UI_CANDS_PREVIEW);  /* ケータイ tap pending */
    CHECK(ui_cands_source(1, -1, 0, 0) == UI_CANDS_NONE);

    /* drawing: always after an input, then exactly when the cursor changes */
    for (unsigned t = 1; t < 1000; t++) {
        int d = ui_must_draw(t, 100);
        if (t >= 100 && t < 100 + UI_DRAW_AFTER) CHECK(d);
        if (ui_cursor_shown(t, 0) != ui_cursor_shown(t - 1, 0)) CHECK(d);
        else if (t >= 100 + UI_DRAW_AFTER) CHECK(!d);
    }

    /* boxed text area: pixels measured on the stock keyboard */
    UiBoxes b = ui_boxes(10);
    CHECK(b.rows == 1 && b.x0 == 25 && b.y0 == 11 && ui_box_x(&b, 1) == 52 && ui_round(23 * b.s) == 37);
    CHECK(ui_box_cursor(&b, 0, 0) == 25 && ui_box_cursor(&b, 10, 0) == 25 + 270 - 2 && ui_box_cursor(&b, 0, 24) == 47);
    b = ui_boxes(16);
    CHECK(b.rows == 1 && b.x0 == 24 && b.y0 == 18 && b.s == 1);
    b = ui_boxes(24);
    CHECK(b.rows == 2 && b.x0 == 24 && b.y0 == 6 && ui_box_x(&b, 21) == 109 && ui_box_y(&b, 21) == 30 && ui_box_cursor(&b, 21, 0) == 109);
    for (int n = -1; n < 70; n++) {   /* every count stays on the screen */
        b = ui_boxes(n);
        int last = b.n > 16 ? 15 : b.n - 1;
        CHECK(b.n >= 1 && b.n <= 32 && b.x0 >= 0 && ui_box_x(&b, last) + b.pitch <= 320 && b.y0 >= 0 && ui_box_y(&b, b.n - 1) + 24 * b.s < 59);
        CHECK(ui_box_cursor(&b, b.n, 0) + 2 <= 320 && ui_box_cursor(&b, b.n + 5, 0) == ui_box_cursor(&b, b.n, 0));
    }

    /* SwkbdState button slot mapping (0 = left, 1 = middle, 2 = right/confirm) */
    CHECK(ui_button_slot(1, 0) == 2);
    CHECK(ui_button_slot(2, 0) == 0 && ui_button_slot(2, 1) == 2);
    CHECK(ui_button_slot(3, 0) == 0 && ui_button_slot(3, 1) == 1 && ui_button_slot(3, 2) == 2);

    /* candidate paging: single page keeps arrows disabled; multi-page wraps in both directions */
    CHECK(!ui_cand_multipage(0, fit_all, NULL));
    CHECK(!ui_cand_multipage(3, fit_all, NULL));
    CHECK(!ui_cand_multipage(4, fit_4, NULL));
    CHECK(ui_cand_multipage(5, fit_4, NULL));
    CHECK(ui_cand_multipage(3, fit_none, NULL));
    CHECK(!ui_cand_multipage(1, fit_none, NULL));

    CHECK(ui_cand_page(0, 0, 1, fit_all, NULL) == 0 && ui_cand_page(0, 0, -1, fit_all, NULL) == 0);
    CHECK(ui_cand_page(0, 3, 1, fit_all, NULL) == 0 && ui_cand_page(0, 3, -1, fit_all, NULL) == 0);
    CHECK(ui_cand_page(0, 4, 1, fit_4, NULL) == 0 && ui_cand_page(0, 4, -1, fit_4, NULL) == 0);
    CHECK(ui_cand_page(0, 10, 1, fit_4, NULL) == 4 && ui_cand_page(4, 10, 1, fit_4, NULL) == 8 && ui_cand_page(8, 10, 1, fit_4, NULL) == 0);
    CHECK(ui_cand_page(0, 10, -1, fit_4, NULL) == 8 && ui_cand_page(8, 10, -1, fit_4, NULL) == 4 && ui_cand_page(4, 10, -1, fit_4, NULL) == 0);
    CHECK(ui_cand_page(4, 10, 0, fit_4, NULL) == 4);
    CHECK(ui_cand_page(99, 10, 1, fit_4, NULL) == 4);
    /* fit returning 0 is still guaranteed to advance by 1 */
    CHECK(ui_cand_page(0, 3, 1, fit_none, NULL) == 1 && ui_cand_page(1, 3, 1, fit_none, NULL) == 2 && ui_cand_page(2, 3, 1, fit_none, NULL) == 0);
    CHECK(ui_cand_page(0, 3, -1, fit_none, NULL) == 2 && ui_cand_page(2, 3, -1, fit_none, NULL) == 1 && ui_cand_page(1, 3, -1, fit_none, NULL) == 0);
    /* variable-width candidates: pages [0..1], [2..3], [4..6], [7..9] */
    CHECK(ui_cand_multipage(10, fit_var, NULL));
    CHECK(ui_cand_page(0, 10, 1, fit_var, NULL) == 2 && ui_cand_page(2, 10, 1, fit_var, NULL) == 4);
    CHECK(ui_cand_page(4, 10, 1, fit_var, NULL) == 7 && ui_cand_page(7, 10, 1, fit_var, NULL) == 0);
    CHECK(ui_cand_page(0, 10, -1, fit_var, NULL) == 7 && ui_cand_page(7, 10, -1, fit_var, NULL) == 4);
    CHECK(ui_cand_page(4, 10, -1, fit_var, NULL) == 2 && ui_cand_page(2, 10, -1, fit_var, NULL) == 0);
    /* ultra-wide candidates (> strip width) still occupy 1 slot on their page and wrap cleanly: [0], [1..2], [3] */
    CHECK(ui_cand_multipage(4, fit_wide, NULL));
    CHECK(fit_wide(0, NULL) == 1 && fit_wide(1, NULL) == 2 && fit_wide(3, NULL) == 1);
    CHECK(ui_cand_page(0, 4, 1, fit_wide, NULL) == 1 && ui_cand_page(1, 4, 1, fit_wide, NULL) == 3 && ui_cand_page(3, 4, 1, fit_wide, NULL) == 0);
    CHECK(ui_cand_page(0, 4, -1, fit_wide, NULL) == 3 && ui_cand_page(3, 4, -1, fit_wide, NULL) == 1 && ui_cand_page(1, 4, -1, fit_wide, NULL) == 0);

    printf("uilogic: %d/%d ok\n", total - fails, total);
    return fails != 0;
}
