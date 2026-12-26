#include "quirewise/layout/layout.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
static int failures, checks;
#define CHECK(c) do { checks++; if (!(c)) { failures++; fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #c); } } while (0)
static int near(double a, double b) { return fabs(a-b) < 1e-12; }
int main(void) {
    QwlMatrix tm = {1.1,0.2,-0.3,0.9,4.0,5.0}, ctm = {0.8,-0.1,0.15,1.2,-2.0,3.0};
    QwlHorizontalState st; QwlTextPlacement p; QwlTextPlacement q;
    CHECK(qwl_text_advance_horizontal(500,0,20,0,0,100) == 10.0);
    {
        QwlMatrix a = {1,2,3,4,5,6}, b = {7,8,9,10,11,12}, out;
        QwlPoint pt;
        qwl_matrix_concat(&a,&b,&out);
        CHECK(out.a == 25.0 && out.b == 28.0 && out.c == 57.0 && out.d == 64.0 && out.e == 100.0 && out.f == 112.0);
        qwl_matrix_concat(&out,&b,&out);
        CHECK(out.a == 427.0 && out.b == 480.0 && out.c == 975.0 &&
              out.d == 1096.0 && out.e == 1719.0 && out.f == 1932.0);
        qwl_matrix_concat(NULL,&b,&out); CHECK(out.a == 427.0);
        pt = qwl_matrix_apply(&a,2.0,-1.0);
        CHECK(pt.x == 5.0 + 3.0*(-1.0) + 2.0*1.0 && pt.y == 6.0 + 4.0*(-1.0) + 2.0*2.0);
        pt = qwl_matrix_apply(NULL,2.0,-1.0);
        CHECK(pt.x == 2.0 && pt.y == -1.0);
    }
    CHECK(qwl_text_advance_horizontal(0,0,20,0,0,100) == 0.0);
    CHECK(qwl_text_advance_horizontal(0,1,20,0,0,100) == 0.0);
    CHECK(near(qwl_text_advance_horizontal(500,1,20,1.5,2.5,80), (10.0+1.5+2.5)*0.8));
    CHECK(qwl_text_tj_adjust_horizontal(-250,20,50) == 2.5);
    CHECK(qwl_text_advance_vertical(0,0,20,0,0) == 0.0);
    CHECK(qwl_text_advance_vertical(0,1,20,0,3.5) == 3.5);
    CHECK(near(qwl_text_advance_vertical(-800,1,15,1.0,2.0),-9.0));
    CHECK(qwl_text_tj_adjust_vertical(250,20) == -5.0);
    {
        QwlMatrix m = {1.0,0.0,0.0,1.0,2.0,3.0};
        qwl_text_translate_matrix(&m,5.0,7.0);
        CHECK(m.e == 7.0 && m.f == 10.0 && m.a == 1.0 && m.d == 1.0);
        m.a = 2.0; m.b = 3.0; m.c = 4.0; m.d = 5.0; m.e = 1.0; m.f = 2.0;
        qwl_text_translate_matrix(&m,1.5,-0.5);
        CHECK(m.e == 1.0 + 1.5*2.0 + (-0.5)*4.0);
        CHECK(m.f == 2.0 + 1.5*3.0 + (-0.5)*5.0);
        qwl_text_translate_matrix(NULL,1.0,2.0);
        CHECK(m.a == 2.0 && m.b == 3.0 && m.c == 4.0 && m.d == 5.0);
        {
            QwlMatrix line = {1.0,0.0,0.0,1.0,2.0,30.0}, text = {0};
            qwl_text_next_line_matrix(&line, &text, 12.0);
            CHECK(line.e == 2.0 && line.f == 18.0 && text.f == 18.0 && text.a == 1.0);
            qwl_text_next_line_matrix(NULL, &text, 5.0);
            CHECK(text.f == 18.0);
        }
    }
    memset(&p,0xa5,sizeof(p));
    qwl_horizontal_place_parts(NULL,NULL,12,100,0,5,500,&p);
    CHECK(p.matrix.a == 1.0 && p.matrix.d == 1.0 && p.baseline.dx == 1.0 && p.origin.x == 0.0);
    memset(&st,0,sizeof(st)); st.ctm.a=1; st.ctm.d=1; st.text_matrix.a=1; st.text_matrix.d=1;
    st.font_size=10; st.horizontal_scale=100;
    qwl_horizontal_place(&st,500,0,&p);
    CHECK(near(p.origin.x,0)&&near(p.origin.y,0)&&near(p.advance.dx,5)&&near(p.advance.dy,0));
    CHECK(near(p.matrix.a,10)&&near(p.matrix.d,10)&&near(p.advance_em,0.5));
    CHECK(near(p.selection_quad.corner[1].x,5)&&near(p.selection_quad.corner[2].y,10));
    qwl_horizontal_place_parts(&tm,&ctm,13.5,87.0,2.25,7.125,-150,&q);
    CHECK(near(q.advance.dx,0.91*7.125)&&near(q.advance.dy,0.13*7.125));
    CHECK(near(q.up.dx,q.matrix.c)&&near(q.up.dy,q.matrix.d));
    CHECK(near(q.baseline.dx*q.baseline.dx+q.baseline.dy*q.baseline.dy,1.0));
    CHECK(near(q.advance_em,q.advance_text/(13.5*0.87)));
    { QwlTextPlacement zero; memset(&zero,0,sizeof(zero)); st.font_size=0; qwl_horizontal_place(&st,500,0,&zero); CHECK(zero.advance_em==0.0); }
    memset(&p,0xa5,sizeof(p)); qwl_horizontal_place(NULL,500,0,&p); CHECK(p.matrix.a != 1.0);
    {
        QwlHorizontalState rs = {0}, fin;
        QwlTextPlacement run[3];
        const double widths[3] = {500.0, 250.0, 0.0};
        const unsigned char words[3] = {0u, 0u, 1u};
        rs.ctm.a = rs.ctm.d = 1.0;
        rs.text_matrix.a = rs.text_matrix.d = 1.0;
        rs.font_size = 10.0; rs.char_spacing = 1.0; rs.word_spacing = 2.0;
        rs.horizontal_scale = 100.0;
        CHECK(qwl_horizontal_place_run(&rs, widths, words, 3u, &fin, run) == 3u);
        CHECK(near(run[0].origin.x, 0.0) && near(run[1].origin.x, 6.0) &&
              near(run[2].origin.x, 9.5) && near(fin.text_matrix.e, 12.5));
        CHECK(near(run[0].advance_text, 6.0) && near(run[1].advance_text, 3.5) &&
              near(run[2].advance_text, 3.0) && near(fin.text_matrix.f, 0.0));
        memset(&fin, 0xa5, sizeof(fin));
        CHECK(qwl_horizontal_place_run(&rs, NULL, NULL, 1u, &fin, run) == 0u && fin.text_matrix.e != 12.5);
        CHECK(qwl_horizontal_place_run(&rs, NULL, NULL, 0u, &fin, NULL) == 0u && near(fin.text_matrix.e, 0.0));
    }
    CHECK(qwl_wrap_word_breaks_line(50.0, 100.0, 40.0, 8.0, 1) == 0);
    CHECK(qwl_wrap_word_breaks_line(50.0, 100.0, 43.0, 8.0, 1) == 1);
    CHECK(qwl_wrap_word_breaks_line(50.0, 100.0, 43.0, 8.0, 0) == 0);
    CHECK(qwl_wrap_word_breaks_line(11.0, 100.0, 80.0, 9.0, 1) == 0);
    {
        QwlWrapWordPosition wp;
        qwl_wrap_fit_word(50.0, 10.0, 100.0, 43.0, 8.0, 1, &wp);
        CHECK(wp.breaks_line == 1 && wp.advance_before == 0.0 &&
              near(wp.word_x, 10.0) && near(wp.next_x, 53.0));
        qwl_wrap_fit_word(50.0, 10.0, 100.0, 40.0, 8.0, 1, &wp);
        CHECK(wp.breaks_line == 0 && near(wp.advance_before, 8.0) &&
              near(wp.word_x, 58.0) && near(wp.next_x, 98.0));
        qwl_wrap_fit_word(50.0, 10.0, 100.0, 43.0, 8.0, 0, &wp);
        CHECK(wp.breaks_line == 0 && wp.advance_before == 0.0 &&
              near(wp.word_x, 50.0) && near(wp.next_x, 93.0));
        qwl_wrap_fit_word(-0.0, 10.0, 100.0, 1.0, 0.0, 1, &wp);
        CHECK(wp.breaks_line == 0 && signbit(wp.word_x) != 0 &&
              near(wp.next_x, 1.0));
    }
    if (failures) { fprintf(stderr,"horizontal_test: %d failures/%d checks\n",failures,checks); return 1; }
    printf("horizontal_test: %d checks passed\n",checks); return 0;
}
