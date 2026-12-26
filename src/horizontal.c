/* Horizontal text advance and glyph placement extracted from SDK layout. */
#include "quirewise/layout/layout.h"

#include <math.h>
#include <string.h>

void qwl_matrix_concat(const QwlMatrix *first, const QwlMatrix *second,
                       QwlMatrix *out) {
    QwlMatrix r;
    if (first == NULL || second == NULL || out == NULL) return;
    r.a = first->a * second->a + first->b * second->c;
    r.b = first->a * second->b + first->b * second->d;
    r.c = first->c * second->a + first->d * second->c;
    r.d = first->c * second->b + first->d * second->d;
    r.e = first->e * second->a + first->f * second->c + second->e;
    r.f = first->e * second->b + first->f * second->d + second->f;
    *out = r;
}

QwlPoint qwl_matrix_apply(const QwlMatrix *m, double x, double y) {
    QwlPoint p;
    if (m == NULL) {
        p.x = x;
        p.y = y;
        return p;
    }
    p.x = m->a * x + m->c * y + m->e;
    p.y = m->b * x + m->d * y + m->f;
    return p;
}

double qwl_text_advance_horizontal(double width_1000, int is_word_space,
                                   double font_size, double char_spacing,
                                   double word_spacing,
                                   double horizontal_scale) {
    double tx;
    if (width_1000 == 0.0 && char_spacing == 0.0 &&
        (!is_word_space || word_spacing == 0.0))
        return 0.0;
    tx = (width_1000 / 1000.0) * font_size + char_spacing;
    if (is_word_space) tx += word_spacing;
    return tx * (horizontal_scale / 100.0);
}

double qwl_text_tj_adjust_horizontal(double number, double font_size,
                                     double horizontal_scale) {
    return -(number / 1000.0) * font_size * (horizontal_scale / 100.0);
}

void qwl_horizontal_place_parts(const QwlMatrix *tm, const QwlMatrix *ctm,
                                double font_size, double horizontal_scale,
                                double rise, double advance_text,
                                double width_1000, QwlTextPlacement *out) {
    QwlMatrix c, s, m;
    double len, scale;
    if (out == NULL) return;
    memset(out, 0, sizeof(*out));
    if (tm == NULL || ctm == NULL) {
        out->baseline.dx = 1.0;
        out->matrix.a = 1.0;
        out->matrix.d = 1.0;
        return;
    }
    qwl_matrix_concat(tm, ctm, &c);
    s.a = font_size * (horizontal_scale / 100.0);
    s.b = 0.0; s.c = 0.0; s.d = font_size; s.e = 0.0; s.f = rise;
    qwl_matrix_concat(&s, &c, &m);
    out->matrix = m;
    out->origin = qwl_matrix_apply(&c, 0.0, rise);
    out->advance.dx = c.a * advance_text;
    out->advance.dy = c.b * advance_text;
    len = hypot(c.a, c.b);
    if (len > 1e-12) {
        out->baseline.dx = c.a / len;
        out->baseline.dy = c.b / len;
    } else {
        double clen = hypot(ctm->a, ctm->b);
        if (clen > 1e-12) {
            out->baseline.dx = ctm->a / clen;
            out->baseline.dy = ctm->b / clen;
        } else {
            out->baseline.dx = 1.0;
            out->baseline.dy = 0.0;
        }
    }
    out->up.dx = m.c;
    out->up.dy = m.d;
    out->selection_quad.corner[0] = out->origin;
    out->selection_quad.corner[1].x = out->origin.x + out->advance.dx;
    out->selection_quad.corner[1].y = out->origin.y + out->advance.dy;
    out->selection_quad.corner[2].x = out->selection_quad.corner[1].x + out->up.dx;
    out->selection_quad.corner[2].y = out->selection_quad.corner[1].y + out->up.dy;
    out->selection_quad.corner[3].x = out->origin.x + out->up.dx;
    out->selection_quad.corner[3].y = out->origin.y + out->up.dy;
    out->advance_text = advance_text;
    out->width_1000 = width_1000;
    scale = font_size * (horizontal_scale / 100.0);
    if (scale > 1e-12 || scale < -1e-12)
        out->advance_em = advance_text / scale;
    else
        out->advance_em = 0.0;
}

void qwl_horizontal_place(const QwlHorizontalState *state, double width_1000,
                          int is_word_space, QwlTextPlacement *out) {
    double tx;
    if (state == NULL || out == NULL) return;
    tx = qwl_text_advance_horizontal(width_1000, is_word_space,
                                     state->font_size, state->char_spacing,
                                     state->word_spacing,
                                     state->horizontal_scale);
    qwl_horizontal_place_parts(&state->text_matrix, &state->ctm,
                               state->font_size, state->horizontal_scale,
                               state->rise, tx, width_1000, out);
}

size_t qwl_horizontal_place_run(const QwlHorizontalState *initial,
                                const double *widths_1000,
                                const unsigned char *is_word_space,
                                size_t count, QwlHorizontalState *final_state,
                                QwlTextPlacement *out) {
    QwlHorizontalState state;
    size_t i;
    if (initial == NULL || (count > 0u && (widths_1000 == NULL || out == NULL)))
        return 0u;
    state = *initial;
    for (i = 0u; i < count; i++) {
        int word = is_word_space != NULL && is_word_space[i] != 0u;
        qwl_horizontal_place(&state, widths_1000[i], word, &out[i]);
        qwl_text_translate_matrix(&state.text_matrix, out[i].advance_text, 0.0);
    }
    if (final_state != NULL) *final_state = state;
    return count;
}

int qwl_wrap_word_breaks_line(double cursor_x, double right,
                              double word_width, double space_width,
                              int line_has_text) {
    double advance = line_has_text ? space_width : 0.0;
    return line_has_text && cursor_x + advance + word_width > right;
}

void qwl_wrap_fit_word(double cursor_x, double line_start_x, double right,
                       double word_width, double space_width,
                       int line_has_text, QwlWrapWordPosition *out) {
    double advance;
    if (out == NULL) return;
    advance = line_has_text ? space_width : 0.0;
    out->breaks_line = qwl_wrap_word_breaks_line(
        cursor_x, right, word_width, space_width, line_has_text);
    if (out->breaks_line) {
        out->advance_before = 0.0;
        out->word_x = line_start_x;
    } else {
        out->advance_before = advance;
        out->word_x = (line_has_text && advance > 0.0)
                          ? cursor_x + advance : cursor_x;
    }
    out->next_x = out->word_x + word_width;
}

double qwl_text_advance_vertical(double w1y_1000, int is_word_space,
                                 double font_size, double char_spacing,
                                 double word_spacing) {
    double ty;
    if (w1y_1000 == 0.0 && char_spacing == 0.0 &&
        (!is_word_space || word_spacing == 0.0))
        return 0.0;
    ty = (w1y_1000 / 1000.0) * font_size + char_spacing;
    if (is_word_space) ty += word_spacing;
    return ty;
}

double qwl_text_tj_adjust_vertical(double number, double font_size) {
    return -(number / 1000.0) * font_size;
}

void qwl_text_translate_matrix(QwlMatrix *text_matrix, double tx, double ty) {
    if (text_matrix == NULL) return;
    text_matrix->e += tx * text_matrix->a + ty * text_matrix->c;
    text_matrix->f += tx * text_matrix->b + ty * text_matrix->d;
}

void qwl_text_next_line_matrix(QwlMatrix *line_matrix,
                               QwlMatrix *text_matrix, double leading) {
    if (line_matrix == NULL || text_matrix == NULL) return;
    qwl_text_translate_matrix(line_matrix, 0.0, -leading);
    *text_matrix = *line_matrix;
}
