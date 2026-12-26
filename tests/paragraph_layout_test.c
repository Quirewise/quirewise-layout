#include "quirewise/layout/layout.h"

#include <math.h>
#include <stdio.h>

static int failures;
static int checks;

#define CHECK(condition, ...) do {                                         \
    ++checks;                                                              \
    if (!(condition)) {                                                    \
        ++failures;                                                        \
        fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #condition);       \
    }                                                                      \
} while (0)

static int near(double a, double b) {
    double diff = a > b ? a - b : b - a;
    return diff <= 1e-12;
}

int main(void) {
    const QwlWrapItem items[4] = {
        {40.0, QWL_WRAP_WORD}, {50.0, QWL_WRAP_WORD},
        {40.0, QWL_WRAP_WORD}, {30.0, QWL_WRAP_WORD}
    };
    const QwlWrapItem hard_items[3] = {
        {20.0, QWL_WRAP_WORD}, {0.0, QWL_WRAP_HARD_BREAK},
        {30.0, QWL_WRAP_WORD}
    };
    const QwlWrapItem narrow_items[2] = {
        {50.0, QWL_WRAP_WORD}, {40.0, QWL_WRAP_WORD}
    };
    const QwlWrapItem overflow_items[2] = {
        {10.0, QWL_WRAP_WORD}, {10.0, QWL_WRAP_WORD}
    };
    QwlParagraphStyle style = {20.0, 120.0, 10.0, 5.0, 14.0};
    QwlParagraphLine lines[4];
    QwlParagraphLine limited[1];
    QwlWrapItem invalid_items[1] = {{10.0, 4}};
    size_t count;
    size_t i;

    for (i = 0u; i < 4u; ++i) {
        lines[i].box.first_item = 999u;
        lines[i].box.width = -1.0;
        lines[i].x = -1.0;
        lines[i].y = -1.0;
    }
    count = qwl_layout_paragraph(items, 4u, &style,
                                 QWL_LINE_ALIGN_START, 100.0, lines, 4u);
    CHECK(count == 3u, "paragraph wraps into three placed lines");
    CHECK(lines[0].box.first_item == 0u && lines[0].box.item_count == 1u &&
              lines[0].box.word_count == 1u && near(lines[0].box.x, 30.0) &&
              near(lines[0].box.width, 40.0) &&
              lines[0].box.end == QWL_LINE_END_SOFT &&
              near(lines[0].x, 30.0) && near(lines[0].y, 100.0),
          "first line uses first-line indent and start alignment");
    CHECK(lines[1].box.first_item == 1u && lines[1].box.item_count == 2u &&
              lines[1].box.word_count == 2u && near(lines[1].box.x, 20.0) &&
              near(lines[1].box.width, 95.0) &&
              lines[1].box.end == QWL_LINE_END_SOFT &&
              near(lines[1].x, 20.0) && near(lines[1].y, 114.0),
          "continuation line returns to left margin and advances leading");
    CHECK(lines[2].box.first_item == 3u && lines[2].box.item_count == 1u &&
              lines[2].box.word_count == 1u && near(lines[2].box.x, 20.0) &&
              near(lines[2].box.width, 30.0) &&
              lines[2].box.end == QWL_LINE_END_INPUT &&
              near(lines[2].x, 20.0) && near(lines[2].y, 128.0),
          "final paragraph line records input end and third leading");

    count = qwl_layout_paragraph(items, 4u, &style,
                                 QWL_LINE_ALIGN_CENTER, 100.0, lines, 4u);
    CHECK(count == 3u && near(lines[0].x, 55.0) &&
              near(lines[1].x, 22.5) && near(lines[2].x, 55.0) &&
              lines[0].justified == 0 && lines[1].justified == 0 &&
              near(lines[0].extra_word_space, 0.0),
          "center alignment uses each line's indented available extent");
    count = qwl_layout_paragraph(items, 4u, &style,
                                 QWL_LINE_ALIGN_END, 100.0, lines, 4u);
    CHECK(count == 3u && near(lines[0].x, 80.0) &&
              near(lines[1].x, 25.0) && near(lines[2].x, 90.0) &&
              lines[0].justified == 0 && lines[1].justified == 0 &&
              near(lines[0].extra_word_space, 0.0),
          "end alignment uses each line's right boundary");
    CHECK(near(lines[0].y, 100.0) && near(lines[1].y, 114.0) &&
              near(lines[2].y, 128.0),
          "alignment does not change uniform leading");

    {
        QwlParagraphStyle hard_style = {0.0, 100.0, 10.0, 5.0, 12.0};
        count = qwl_layout_paragraph(hard_items, 3u, &hard_style,
                                     QWL_LINE_ALIGN_CENTER, 10.0, lines, 4u);
        CHECK(count == 2u && lines[0].box.first_item == 0u &&
                  lines[0].box.item_count == 2u &&
                  lines[0].box.word_count == 1u &&
                  near(lines[0].box.x, 10.0) &&
                  lines[0].box.end == QWL_LINE_END_HARD &&
                  near(lines[0].x, 45.0) && near(lines[0].y, 10.0),
              "hard break closes indented first line with centered origin");
        CHECK(lines[1].box.first_item == 2u &&
                  lines[1].box.item_count == 1u &&
                  lines[1].box.word_count == 1u &&
                  near(lines[1].box.x, 0.0) &&
                  lines[1].box.end == QWL_LINE_END_INPUT &&
                  near(lines[1].x, 35.0) && near(lines[1].y, 22.0),
              "line after hard break is an unindented centered continuation");
    }

    {
        QwlParagraphStyle outdent = {20.0, 100.0, -10.0, 5.0, 14.0};
        count = qwl_layout_paragraph(narrow_items, 2u, &outdent,
                                     QWL_LINE_ALIGN_START, 0.0, lines, 4u);
        CHECK(count == 2u && near(lines[0].box.x, 10.0) &&
                  near(lines[0].box.width, 50.0) &&
                  lines[0].box.end == QWL_LINE_END_SOFT &&
                  near(lines[1].box.x, 20.0) &&
                  near(lines[1].box.width, 40.0) &&
                  lines[1].box.end == QWL_LINE_END_INPUT,
              "negative first-line indent starts first line leftward only");
    }

    CHECK(qwl_layout_paragraph(items, 4u, &style, QWL_LINE_ALIGN_START,
                               100.0, NULL, 0u) == 3u,
          "NULL paragraph output queries the line count");
    limited[0].box.first_item = 777u;
    CHECK(qwl_layout_paragraph(items, 4u, &style, QWL_LINE_ALIGN_START,
                               100.0, limited, 1u) == 3u &&
              limited[0].box.first_item == 0u &&
              near(limited[0].x, 30.0) && near(limited[0].y, 100.0),
          "capacity writes only the composed paragraph prefix");
    CHECK(qwl_layout_paragraph(NULL, 0u, &style, QWL_LINE_ALIGN_START,
                               0.0, lines, 4u) == 0u,
          "empty measured paragraph yields zero lines");
    {
        QwlParagraphStyle at_edge = {0.0, 50.0, 50.0, 0.0, 10.0};
        count = qwl_layout_paragraph(overflow_items, 2u, &at_edge,
                                     QWL_LINE_ALIGN_START, 0.0, lines, 4u);
        CHECK(count == 2u && near(lines[0].box.x, 50.0) &&
                  near(lines[0].box.width, 10.0) &&
                  lines[0].box.end == QWL_LINE_END_SOFT &&
                  near(lines[1].box.x, 0.0) &&
                  near(lines[1].box.width, 10.0),
              "first line at right edge overflows then wraps to left");
    }
    {
        const QwlWrapItem justify_items[4] = {
            {20.0, QWL_WRAP_WORD}, {20.0, QWL_WRAP_WORD},
            {20.0, QWL_WRAP_WORD}, {30.0, QWL_WRAP_WORD}
        };
        const QwlWrapItem single_word_items[2] = {
            {40.0, QWL_WRAP_WORD}, {80.0, QWL_WRAP_WORD}
        };
        const QwlWrapItem full_line_items[3] = {
            {50.0, QWL_WRAP_WORD}, {40.0, QWL_WRAP_WORD},
            {10.0, QWL_WRAP_WORD}
        };
        QwlParagraphStyle justify_style = {0.0, 100.0, 0.0, 5.0, 10.0};
        QwlParagraphStyle full_style = {0.0, 100.0, 0.0, 10.0, 10.0};
        count = qwl_layout_paragraph(justify_items, 4u, &justify_style,
                                     QWL_LINE_ALIGN_JUSTIFY, 0.0, lines, 4u);
        CHECK(count == 2u && near(lines[0].box.width, 70.0) &&
                  lines[0].box.word_count == 3u &&
                  lines[0].box.end == QWL_LINE_END_SOFT &&
                  near(lines[0].x, 0.0) &&
                  near(lines[0].extra_word_space, 15.0) &&
                  lines[0].justified == 1,
              "justify distributes free space across gaps on a wrapped line");
        CHECK(near(lines[0].y, 0.0) && near(lines[1].y, 10.0) &&
                  near(lines[1].box.width, 30.0) &&
                  near(lines[1].extra_word_space, 0.0) &&
                  lines[1].justified == 0,
              "final line stays at natural spacing under justify");
        CHECK(qwl_layout_paragraph(single_word_items, 2u, &justify_style,
                                   QWL_LINE_ALIGN_JUSTIFY, 0.0, lines, 4u) ==
                  2u &&
                  near(lines[0].box.width, 40.0) &&
                  near(lines[0].extra_word_space, 0.0) &&
                  lines[0].justified == 0,
              "single-word wrapped line has no inter-word gap to expand");
        CHECK(qwl_layout_paragraph(full_line_items, 3u, &full_style,
                                   QWL_LINE_ALIGN_JUSTIFY, 0.0, lines, 4u) ==
                  2u &&
                  near(lines[0].box.width, 100.0) &&
                  near(lines[0].extra_word_space, 0.0) &&
                  lines[0].justified == 0,
              "exactly full line has zero added word space");
        {
            const QwlWrapItem hard_justify[4] = {
                {20.0, QWL_WRAP_WORD}, {20.0, QWL_WRAP_WORD},
                {0.0, QWL_WRAP_HARD_BREAK}, {10.0, QWL_WRAP_WORD}
            };
            CHECK(qwl_layout_paragraph(hard_justify, 4u, &justify_style,
                                       QWL_LINE_ALIGN_JUSTIFY, 0.0, lines,
                                       4u) == 2u &&
                      lines[0].box.end == QWL_LINE_END_HARD &&
                      near(lines[0].extra_word_space, 0.0) &&
                      lines[0].justified == 0 &&
                      lines[1].justified == 0,
                  "hard-break ended line is not expanded by justify");
        }
    }

    CHECK(qwl_layout_paragraph(items, 4u, NULL, QWL_LINE_ALIGN_START, 0.0,
                               lines, 4u) == QWL_LINE_COUNT_INVALID,
          "NULL paragraph style is invalid");
    CHECK(qwl_layout_paragraph(NULL, 1u, &style, QWL_LINE_ALIGN_START, 0.0,
                               lines, 4u) == QWL_LINE_COUNT_INVALID,
          "nonempty paragraph requires measured items");
    {
        QwlParagraphStyle bad = style;
        bad.first_line_indent = 105.0;
        CHECK(qwl_layout_paragraph(items, 1u, &bad, QWL_LINE_ALIGN_START,
                                   0.0, lines, 4u) ==
                  QWL_LINE_COUNT_INVALID,
              "first-line indent beyond right boundary is invalid");
        bad = style;
        bad.leading = 0.0;
        CHECK(qwl_layout_paragraph(items, 1u, &bad, QWL_LINE_ALIGN_START,
                                   0.0, lines, 4u) ==
                  QWL_LINE_COUNT_INVALID,
              "zero paragraph leading is invalid");
        bad.leading = NAN;
        CHECK(qwl_layout_paragraph(items, 1u, &bad, QWL_LINE_ALIGN_START,
                                   0.0, lines, 4u) ==
                  QWL_LINE_COUNT_INVALID,
              "non-finite paragraph leading is invalid");
        bad = style;
        bad.left = NAN;
        CHECK(qwl_layout_paragraph(items, 1u, &bad, QWL_LINE_ALIGN_START,
                                   0.0, lines, 4u) ==
                  QWL_LINE_COUNT_INVALID,
              "non-finite paragraph left is invalid");
    }
    CHECK(qwl_layout_paragraph(items, 1u, &style, 4, 0.0, lines, 4u) ==
              QWL_LINE_COUNT_INVALID,
          "unknown paragraph alignment is invalid");
    CHECK(qwl_layout_paragraph(items, 1u, &style, QWL_LINE_ALIGN_START, NAN,
                               lines, 4u) == QWL_LINE_COUNT_INVALID,
          "non-finite paragraph top is invalid");
    lines[0].box.first_item = 999u;
    CHECK(qwl_layout_paragraph(invalid_items, 1u, &style,
                               QWL_LINE_ALIGN_START, 0.0, lines, 4u) ==
              QWL_LINE_COUNT_INVALID &&
              lines[0].box.first_item == 999u,
          "invalid item is rejected before any paragraph output write");

    if (failures != 0) {
        fprintf(stderr, "paragraph_layout_test: %d failure(s), %d checks\n",
                failures, checks);
        return 1;
    }
    printf("paragraph_layout_test: %d checks passed\n", checks);
    return 0;
}
