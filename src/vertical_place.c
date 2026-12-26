/* Vertical-writing glyph placement extracted from SDK T09 layout geometry. */
#include "quirewise/layout/layout.h"

#include <math.h>
#include <string.h>

void qwl_vertical_place(const QwlVerticalState *state, double w0_1000,
                        int is_word_space,
                        const QwLayoutVerticalMetric *metric,
                        QwlVerticalPlacement *out) {
    QwlMatrix combined, scale, glyph_matrix;
    QwlPoint pen, horizontal;
    QwlVector cross;
    double ty, cell_w, len, baseline_x, baseline_y;
    if (out == NULL) return;
    memset(out, 0, sizeof(*out));
    out->placement.origin.x = 0.0;
    out->placement.origin.y = 0.0;
    out->placement.baseline.dx = 0.0;
    out->placement.baseline.dy = -1.0;
    out->placement.matrix.a = 1.0;
    out->placement.matrix.d = 1.0;
    out->direction = QWL_DIRECTION_TTB;
    if (state == NULL || metric == NULL) return;
    qwl_matrix_concat(&state->text_matrix, &state->ctm, &combined);
    scale.a = state->font_size * (state->horizontal_scale / 100.0);
    scale.b = 0.0;
    scale.c = 0.0;
    scale.d = state->font_size;
    scale.e = 0.0;
    scale.f = state->rise;
    qwl_matrix_concat(&scale, &combined, &glyph_matrix);
    pen = qwl_matrix_apply(&combined, 0.0, state->rise);
    horizontal.x = pen.x - (glyph_matrix.a * metric->v1x +
                            glyph_matrix.c * metric->v1y) / 1000.0;
    horizontal.y = pen.y - (glyph_matrix.b * metric->v1x +
                            glyph_matrix.d * metric->v1y) / 1000.0;
    out->placement.matrix = glyph_matrix;
    out->placement.matrix.e = horizontal.x;
    out->placement.matrix.f = horizontal.y;
    out->placement.origin = horizontal;
    out->horizontal_origin = horizontal;
    out->vertical_origin = pen;
    out->w0_1000 = w0_1000;
    out->w1y_1000 = metric->w1y;
    out->v1x_1000 = metric->v1x;
    out->v1y_1000 = metric->v1y;
    ty = qwl_text_advance_vertical(metric->w1y, is_word_space,
                                   state->font_size, state->char_spacing,
                                   state->word_spacing);
    out->placement.advance.dx = combined.c * ty;
    out->placement.advance.dy = combined.d * ty;
    out->placement.advance_text = ty;
    if (fabs(state->font_size) > 1e-12)
        out->placement.advance_em = ty / state->font_size;
    else
        out->placement.advance_em = 0.0;
    out->placement.width_1000 = w0_1000;
    baseline_x = -combined.c;
    baseline_y = -combined.d;
    len = hypot(baseline_x, baseline_y);
    if (len <= 1e-12) {
        baseline_x = -state->ctm.c;
        baseline_y = -state->ctm.d;
        len = hypot(baseline_x, baseline_y);
    }
    if (len > 1e-12) {
        out->placement.baseline.dx = baseline_x / len;
        out->placement.baseline.dy = baseline_y / len;
    } else {
        out->placement.baseline.dx = 0.0;
        out->placement.baseline.dy = -1.0;
    }
    out->direction = ty > 0.0 ? QWL_DIRECTION_BTT : QWL_DIRECTION_TTB;
    cell_w = fabs(w0_1000);
    if (!(cell_w > 0.0)) cell_w = 1000.0;
    cross.dx = glyph_matrix.a * (cell_w / 1000.0);
    cross.dy = glyph_matrix.b * (cell_w / 1000.0);
    out->placement.up = cross;
    out->placement.selection_quad.corner[0].x = pen.x - cross.dx * 0.5;
    out->placement.selection_quad.corner[0].y = pen.y - cross.dy * 0.5;
    out->placement.selection_quad.corner[1].x =
        out->placement.selection_quad.corner[0].x + out->placement.advance.dx;
    out->placement.selection_quad.corner[1].y =
        out->placement.selection_quad.corner[0].y + out->placement.advance.dy;
    out->placement.selection_quad.corner[2].x =
        out->placement.selection_quad.corner[1].x + cross.dx;
    out->placement.selection_quad.corner[2].y =
        out->placement.selection_quad.corner[1].y + cross.dy;
    out->placement.selection_quad.corner[3].x =
        out->placement.selection_quad.corner[0].x + cross.dx;
    out->placement.selection_quad.corner[3].y =
        out->placement.selection_quad.corner[0].y + cross.dy;
}

size_t qwl_vertical_place_run(const QwlVerticalState *initial,
                              const double *widths_1000,
                              const unsigned char *is_word_space,
                              const QwLayoutVerticalMetric *metrics,
                              size_t count, QwlVerticalState *final_state,
                              QwlVerticalPlacement *out) {
    QwlVerticalState state;
    size_t i;
    if (initial == NULL ||
        (count > 0u && (widths_1000 == NULL || out == NULL)))
        return 0u;
    state = *initial;
    for (i = 0u; i < count; i++) {
        int word = is_word_space != NULL && is_word_space[i] != 0u;
        const QwLayoutVerticalMetric *metric =
            metrics != NULL ? &metrics[i] : NULL;
        qwl_vertical_place(&state, widths_1000[i], word, metric, &out[i]);
        qwl_text_translate_matrix(&state.text_matrix, 0.0,
                                  out[i].placement.advance_text);
    }
    if (final_state != NULL) *final_state = state;
    return count;
}
