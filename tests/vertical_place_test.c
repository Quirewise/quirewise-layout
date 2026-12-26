#include "quirewise/layout/layout.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static int failures, checks;
#define CHECK(c) do { checks++; if (!(c)) { failures++; fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #c); } } while (0)
static int near(double a, double b) { return fabs(a - b) < 1e-12; }
static QwlMatrix ident(void) { QwlMatrix m = {1,0,0,1,0,0}; return m; }
int main(void) {
    QwlVerticalState state;
    QwlVerticalPlacement out;
    QwLayoutVerticalMetric metric = {-1000.0, 400.0, 850.0, 0, QWL_VERTICAL_SOURCE_W2_ARRAY};
    memset(&state, 0, sizeof(state));
    state.ctm = ident(); state.text_matrix = ident();
    state.font_size = 10.0; state.horizontal_scale = 100.0;
    qwl_vertical_place(&state, 1000.0, 0, &metric, NULL);
    qwl_vertical_place(NULL, 1000.0, 0, &metric, &out);
    CHECK(out.placement.matrix.a == 1.0 && out.placement.matrix.d == 1.0);
    CHECK(out.placement.baseline.dx == 0.0 && out.placement.baseline.dy == -1.0);
    CHECK(out.direction == QWL_DIRECTION_TTB && out.w1y_1000 == 0.0 && out.vertical_origin.x == 0.0);
    qwl_vertical_place(&state, 1000.0, 0, NULL, &out);
    CHECK(out.direction == QWL_DIRECTION_TTB && out.placement.advance_text == 0.0);

    /* Upright 10pt vertical glyph: outline origin is shifted by -L*v/1000. */
    qwl_vertical_place(&state, 1000.0, 0, &metric, &out);
    CHECK(near(out.placement.matrix.a, 10.0) && near(out.placement.matrix.d, 10.0));
    CHECK(near(out.placement.matrix.e, -4.0) && near(out.placement.matrix.f, -8.5));
    CHECK(near(out.horizontal_origin.x, -4.0) && near(out.horizontal_origin.y, -8.5));
    CHECK(near(out.vertical_origin.x, 0.0) && near(out.vertical_origin.y, 0.0));
    CHECK(near(out.placement.origin.x, -4.0) && near(out.placement.origin.y, -8.5));
    CHECK(near(out.placement.advance_text, -10.0) && near(out.placement.advance_em, -1.0));
    CHECK(near(out.placement.advance.dx, 0.0) && near(out.placement.advance.dy, -10.0));
    CHECK(near(out.placement.baseline.dx, 0.0) && near(out.placement.baseline.dy, -1.0));
    CHECK(out.direction == QWL_DIRECTION_TTB);
    CHECK(near(out.placement.selection_quad.corner[0].x, -5.0) && near(out.placement.selection_quad.corner[0].y, 0.0));
    CHECK(near(out.placement.selection_quad.corner[1].y, -10.0) && near(out.placement.selection_quad.corner[2].x, 5.0));
    CHECK(near(out.placement.selection_quad.corner[3].x, 5.0) && near(out.placement.selection_quad.corner[3].y, 0.0));
    CHECK(near(out.w0_1000, 1000.0) && near(out.w1y_1000, -1000.0) && near(out.v1x_1000, 400.0) && near(out.v1y_1000, 850.0));

    /* Positive vertical advance selects BTT; italic/skew CTM exercises affine path. */
    metric.w1y = 1000.0;
    qwl_vertical_place(&state, 1000.0, 0, &metric, &out);
    CHECK(out.direction == QWL_DIRECTION_BTT && near(out.placement.advance_text, 10.0));
    CHECK(near(out.placement.selection_quad.corner[1].y, 10.0) && near(out.placement.advance.dy, 10.0));
    state.ctm.b = 0.5; state.ctm.c = -0.25; state.horizontal_scale = 50.0; state.rise = 3.0;
    qwl_vertical_place(&state, 600.0, 0, &metric, &out);
    CHECK(!near(out.placement.baseline.dx, 0.0) && near(out.placement.advance_em, out.placement.advance_text / 10.0));
    CHECK(near(out.placement.matrix.e, out.horizontal_origin.x) && near(out.vertical_origin.x, -0.75) && near(out.vertical_origin.y, 3.0));

    /* Spacing applies only to vertical advance; zero em cell width falls back to 1000. */
    memset(&state, 0, sizeof(state));
    state.ctm = ident(); state.text_matrix = ident(); state.font_size = 10.0; state.horizontal_scale = 100.0;
    metric.w1y = -1000.0; state.char_spacing = 2.0; state.word_spacing = 5.0;
    qwl_vertical_place(&state, 0.0, 1, &metric, &out);
    CHECK(near(out.placement.advance_text, -3.0) && near(out.placement.advance_em, -0.3));
    CHECK(out.direction == QWL_DIRECTION_TTB && near(out.placement.up.dx, 10.0));
    state.word_spacing = 10.0;
    qwl_vertical_place(&state, 0.0, 1, &metric, &out);
    CHECK(near(out.placement.advance_text, 2.0) && out.direction == QWL_DIRECTION_BTT);
    qwl_vertical_place(&state, -50.0, 0, &metric, &out);
    CHECK(near(out.placement.up.dx, 0.5) && near(out.placement.advance_text, -8.0));

    /* Zero font size keeps advance_em zero; degenerate text matrix falls back to CTM then -Y. */
    state.font_size = 0.0; state.char_spacing = 0.0; state.word_spacing = 0.0;
    metric.w1y = -1000.0;
    qwl_vertical_place(&state, 1000.0, 0, &metric, &out);
    CHECK(out.placement.advance_text == 0.0 && out.placement.advance_em == 0.0);
    memset(&state.text_matrix, 0, sizeof(state.text_matrix));
    state.ctm = ident();
    qwl_vertical_place(&state, 1000.0, 0, &metric, &out);
    CHECK(near(out.placement.baseline.dx, 0.0) && near(out.placement.baseline.dy, -1.0));
    memset(&state.ctm, 0, sizeof(state.ctm));
    qwl_vertical_place(&state, 1000.0, 0, &metric, &out);
    CHECK(out.placement.baseline.dx == 0.0 && out.placement.baseline.dy == -1.0);
    {
        QwlVerticalState rs = {0}, fin;
        QwlVerticalPlacement run[3];
        QwLayoutVerticalMetric rm[3] = {
            {-1000.0, 0.0, -1000.0, 0, QWL_VERTICAL_SOURCE_NONE},
            {-500.0, 0.0, -1000.0, 0, QWL_VERTICAL_SOURCE_NONE},
            {0.0, 0.0, -1000.0, 0, QWL_VERTICAL_SOURCE_NONE}
        };
        const double widths[3] = {500.0, 0.0, 0.0};
        const unsigned char words[3] = {0u, 1u, 0u};
        rs.ctm.a = rs.ctm.d = 1.0; rs.text_matrix.a = rs.text_matrix.d = 1.0;
        rs.font_size = 10.0; rs.char_spacing = 1.0; rs.word_spacing = 2.0;
        CHECK(qwl_vertical_place_run(&rs, widths, words, rm, 3u, &fin, run) == 3u);
        CHECK(near(run[0].placement.advance_text, -9.0) &&
              near(run[1].placement.advance_text, -2.0) &&
              near(run[2].placement.advance_text, 1.0));
        CHECK(near(fin.text_matrix.e, 0.0) && near(fin.text_matrix.f, -10.0));
        memset(&fin, 0xa5, sizeof(fin));
        CHECK(qwl_vertical_place_run(&rs, NULL, NULL, NULL, 1u, &fin, run) == 0u &&
              !(fin.text_matrix.f == fin.text_matrix.f && near(fin.text_matrix.f, -10.0)));
        CHECK(qwl_vertical_place_run(&rs, NULL, NULL, NULL, 0u, &fin, NULL) == 0u &&
              near(fin.text_matrix.f, 0.0));
    }
    if (failures) { fprintf(stderr, "vertical_place_test: %d failures/%d checks\n", failures, checks); return 1; }
    printf("vertical_place_test: %d checks passed\n", checks);
    return 0;
}
