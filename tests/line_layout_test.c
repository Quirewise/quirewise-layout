#include "quirewise/layout/layout.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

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
    const QwlWrapItem basic_items[4] = {
        {40.0, QWL_WRAP_WORD}, {30.0, QWL_WRAP_WORD},
        {50.0, QWL_WRAP_WORD}, {20.0, QWL_WRAP_WORD}
    };
    const QwlWrapItem equality_items[3] = {
        {50.0, QWL_WRAP_WORD}, {40.0, QWL_WRAP_WORD},
        {10.0, QWL_WRAP_WORD}
    };
    const QwlWrapItem blank_items[5] = {
        {20.0, QWL_WRAP_WORD}, {0.0, QWL_WRAP_HARD_BREAK},
        {0.0, QWL_WRAP_HARD_BREAK}, {30.0, QWL_WRAP_WORD},
        {0.0, QWL_WRAP_HARD_BREAK}
    };
    const QwlWrapItem wide_items[2] = {
        {80.0, QWL_WRAP_WORD}, {10.0, QWL_WRAP_WORD}
    };
    QwlLineBox lines[8];
    QwlLineBox limited[1];
    QwlPageSlice pages[6];
    QwlPageSlice one_page[1];
    QwlWrapItem invalid_items[1] = {{10.0, QWL_WRAP_WORD}};
    size_t count;
    size_t i;

    for (i = 0u; i < 8u; ++i) {
        lines[i].first_item = 999u;
        lines[i].item_count = 999u;
        lines[i].word_count = 999u;
        lines[i].x = -1.0;
        lines[i].width = -1.0;
        lines[i].end = QWL_LINE_END_INPUT;
    }
    count = qwl_wrap_measured_lines(basic_items, 4u, 10.0, 100.0, 5.0,
                                    lines, 8u);
    CHECK(count == 2u, "basic measured items wrap into two lines");
    CHECK(lines[0].first_item == 0u && lines[0].item_count == 2u &&
              lines[0].word_count == 2u && near(lines[0].x, 10.0) &&
              near(lines[0].width, 75.0) &&
              lines[0].end == QWL_LINE_END_SOFT,
          "first line records span, width, start and soft wrap");
    CHECK(lines[1].first_item == 2u && lines[1].item_count == 2u &&
              lines[1].word_count == 2u && near(lines[1].x, 10.0) &&
              near(lines[1].width, 75.0) &&
              lines[1].end == QWL_LINE_END_INPUT,
          "second line records final span and input end");
    CHECK(lines[2].first_item == 999u && lines[2].end == QWL_LINE_END_INPUT,
          "lines beyond the returned count are untouched");

    memset(lines, 0, sizeof(lines));
    count = qwl_wrap_measured_lines(equality_items, 3u, 0.0, 100.0, 10.0,
                                    lines, 8u);
    CHECK(count == 2u && lines[0].word_count == 2u &&
              near(lines[0].width, 100.0) &&
              lines[0].end == QWL_LINE_END_SOFT &&
              lines[1].word_count == 1u && near(lines[1].width, 10.0) &&
              lines[1].end == QWL_LINE_END_INPUT,
          "exact fit remains on the line and the next word wraps strictly");

    memset(lines, 0, sizeof(lines));
    count = qwl_wrap_measured_lines(blank_items, 5u, 0.0, 100.0, 5.0,
                                    lines, 8u);
    CHECK(count == 3u, "hard breaks produce lines without trailing blank");
    CHECK(lines[0].first_item == 0u && lines[0].item_count == 2u &&
              lines[0].word_count == 1u && near(lines[0].width, 20.0) &&
              lines[0].end == QWL_LINE_END_HARD,
          "word plus hard break records a hard-ended line");
    CHECK(lines[1].first_item == 2u && lines[1].item_count == 1u &&
              lines[1].word_count == 0u && near(lines[1].x, 0.0) &&
              near(lines[1].width, 0.0) &&
              lines[1].end == QWL_LINE_END_HARD,
          "consecutive hard breaks preserve an empty line");
    CHECK(lines[2].first_item == 3u && lines[2].item_count == 2u &&
              lines[2].word_count == 1u && near(lines[2].width, 30.0) &&
              lines[2].end == QWL_LINE_END_HARD,
          "trailing hard break closes the line without an extra blank");

    memset(lines, 0, sizeof(lines));
    count = qwl_wrap_measured_lines(wide_items, 2u, 0.0, 50.0, 5.0,
                                    lines, 8u);
    CHECK(count == 2u && lines[0].word_count == 1u &&
              near(lines[0].width, 80.0) &&
              lines[0].end == QWL_LINE_END_SOFT &&
              lines[1].word_count == 1u && near(lines[1].width, 10.0) &&
              lines[1].end == QWL_LINE_END_INPUT,
          "oversized word is placed whole on its own line");
    CHECK(qwl_wrap_measured_lines(wide_items, 1u, 0.0, 50.0, 5.0, lines, 8u) ==
              1u &&
              lines[0].word_count == 1u && near(lines[0].width, 80.0) &&
              lines[0].end == QWL_LINE_END_INPUT,
          "single oversized final word reports input end");

    CHECK(qwl_wrap_measured_lines(NULL, 0u, 0.0, 100.0, 5.0, lines, 8u) ==
              0u,
          "empty measured item input produces zero lines");
    CHECK(qwl_wrap_measured_lines(basic_items, 4u, 10.0, 100.0, 5.0, NULL,
                                  0u) == 2u,
          "NULL output queries the total line count");
    limited[0].first_item = 777u;
    CHECK(qwl_wrap_measured_lines(basic_items, 4u, 10.0, 100.0, 5.0, limited,
                                  1u) == 2u &&
              limited[0].first_item == 0u && limited[0].item_count == 2u &&
              limited[0].end == QWL_LINE_END_SOFT,
          "capacity fills a prefix while returning total lines");

    CHECK(qwl_wrap_measured_lines(NULL, 1u, 0.0, 100.0, 5.0, NULL, 0u) ==
              QWL_LINE_COUNT_INVALID,
          "nonempty NULL items are invalid");
    CHECK(qwl_wrap_measured_lines(basic_items, 4u, NAN, 100.0, 5.0, lines,
                                  8u) == QWL_LINE_COUNT_INVALID,
          "non-finite left is invalid");
    CHECK(qwl_wrap_measured_lines(basic_items, 4u, 10.0, 9.0, 5.0, lines,
                                  8u) == QWL_LINE_COUNT_INVALID,
          "right below left is invalid");
    CHECK(qwl_wrap_measured_lines(basic_items, 4u, 0.0, 100.0, -1.0, lines,
                                  8u) == QWL_LINE_COUNT_INVALID,
          "negative space width is invalid");
    invalid_items[0].width = NAN;
    CHECK(qwl_wrap_measured_lines(invalid_items, 1u, 0.0, 100.0, 5.0, lines,
                                  8u) == QWL_LINE_COUNT_INVALID,
          "non-finite word width is invalid");
    invalid_items[0].width = -1.0;
    CHECK(qwl_wrap_measured_lines(invalid_items, 1u, 0.0, 100.0, 5.0, lines,
                                  8u) == QWL_LINE_COUNT_INVALID,
          "negative word width is invalid");
    invalid_items[0].width = 10.0;
    invalid_items[0].kind = 4;
    lines[0].first_item = 999u;
    CHECK(qwl_wrap_measured_lines(invalid_items, 1u, 0.0, 100.0, 5.0, lines,
                                  8u) == QWL_LINE_COUNT_INVALID &&
              lines[0].first_item == 999u,
          "unknown item kind is invalid without writing output");

    {
        /* QWL_WRAP_CONTINUATION pieces continue a measured word without a
         * space gap, are valid break points, and form one word group when
         * they start a line after such a break. */
        const QwlWrapItem cont_items[4] = {
            {30.0, QWL_WRAP_WORD}, {25.0, QWL_WRAP_CONTINUATION},
            {25.0, QWL_WRAP_CONTINUATION}, {20.0, QWL_WRAP_CONTINUATION}
        };
        const QwlWrapItem bad_cont[1] = {
            {NAN, QWL_WRAP_CONTINUATION}
        };
        memset(lines, 0, sizeof(lines));
        count = qwl_wrap_measured_lines(cont_items, 4u, 0.0, 70.0, 10.0,
                                        lines, 8u);
        CHECK(count == 2u, "continuation pieces wrap without word gaps");
        CHECK(lines[0].first_item == 0u && lines[0].item_count == 2u &&
                  lines[0].word_count == 1u &&
                  near(lines[0].width, 55.0) &&
                  lines[0].end == QWL_LINE_END_SOFT,
              "continuation keeps its preceding piece on the first line");
        CHECK(lines[1].first_item == 2u && lines[1].item_count == 2u &&
                  lines[1].word_count == 1u &&
                  near(lines[1].width, 45.0) &&
                  lines[1].end == QWL_LINE_END_INPUT,
              "line-leading continuation counts as one word group");
        CHECK(qwl_wrap_measured_lines(bad_cont, 1u, 0.0, 70.0, 10.0, lines,
                                      8u) == QWL_LINE_COUNT_INVALID,
              "non-finite continuation width is invalid");
    }

    {
        /* Explicit QWL_WRAP_SPACE items: advance the cursor without being
         * counted as words or creating break opportunities. */
        const QwlWrapItem space_items[6] = {
            {30.0, QWL_WRAP_WORD}, {0.0, QWL_WRAP_SPACE},
            {0.0, QWL_WRAP_SPACE}, {40.0, QWL_WRAP_WORD},
            {0.0, QWL_WRAP_SPACE}, {45.0, QWL_WRAP_WORD}
        };
        const QwlWrapItem tight[4] = {
            {30.0, QWL_WRAP_WORD}, {0.0, QWL_WRAP_SPACE},
            {0.0, QWL_WRAP_SPACE}, {10.0, QWL_WRAP_WORD}
        };
        const QwlWrapItem lead[2] = {
            {0.0, QWL_WRAP_SPACE}, {20.0, QWL_WRAP_WORD}
        };
        const QwlWrapItem para_items[4] = {
            {30.0, QWL_WRAP_WORD}, {0.0, QWL_WRAP_SPACE},
            {0.0, QWL_WRAP_SPACE}, {40.0, QWL_WRAP_WORD}
        };
        QwlParagraphStyle pstyle;
        QwlParagraphLine plines[2];
        count = qwl_wrap_measured_lines(space_items, 6u, 10.0, 100.0, 5.0,
                                        lines, 8u);
        CHECK(count == 2u, "explicit spaces do not create break opportunities");
        CHECK(lines[0].first_item == 0u && lines[0].item_count == 5u &&
                  lines[0].word_count == 2u && near(lines[0].width, 90.0) &&
                  lines[0].end == QWL_LINE_END_SOFT,
              "spaces advance the line width without counting as words");
        CHECK(lines[1].first_item == 5u && lines[1].item_count == 1u &&
                  lines[1].word_count == 1u && near(lines[1].width, 45.0) &&
                  lines[1].end == QWL_LINE_END_INPUT,
              "the wrap happens before the following word at the advanced cursor");
        count = qwl_wrap_measured_lines(tight, 4u, 10.0, 45.0, 5.0, lines, 8u);
        CHECK(count == 2u && lines[0].item_count == 3u &&
                  lines[0].word_count == 1u && near(lines[0].width, 40.0) &&
                  lines[1].first_item == 3u && near(lines[1].width, 10.0) &&
                  lines[1].word_count == 1u,
              "spaces past the right edge stay on the line; only the next word wraps");
        count = qwl_wrap_measured_lines(lead, 2u, 10.0, 100.0, 5.0, lines, 8u);
        CHECK(count == 1u && lines[0].item_count == 2u &&
                  lines[0].word_count == 1u && near(lines[0].width, 20.0),
              "leading spaces are ignored and do not widen the line");
        memset(&pstyle, 0, sizeof(pstyle));
        pstyle.left = 10.0;
        pstyle.right = 100.0;
        pstyle.space_width = 5.0;
        pstyle.leading = 12.0;
        count = qwl_layout_paragraph(para_items, 4u, &pstyle,
                                     QWL_LINE_ALIGN_JUSTIFY, 20.0, plines, 2u);
        CHECK(count == 1u && plines[0].justified == 0 &&
                  near(plines[0].box.width, 85.0) && near(plines[0].x, 10.0) &&
                  near(plines[0].y, 20.0) &&
                  plines[0].box.word_count == 2u,
              "paragraph composer keeps explicit spaces out of justified gaps");
    }
    memset(pages, 0, sizeof(pages));
    count = qwl_paginate_lines(7u, 30.0, 10.0, pages, 6u);
    CHECK(count == 3u, "seven lines split into three pages");
    CHECK(pages[0].first_line == 0u && pages[0].line_count == 3u &&
              pages[1].first_line == 3u && pages[1].line_count == 3u &&
              pages[2].first_line == 6u && pages[2].line_count == 1u,
          "page slices preserve order and last partial page");
    CHECK(qwl_paginate_lines(6u, 30.0, 10.0, NULL, 0u) == 2u,
          "NULL output counts full pages");
    one_page[0].first_line = 777u;
    CHECK(qwl_paginate_lines(7u, 30.0, 10.0, one_page, 1u) == 3u &&
              one_page[0].first_line == 0u &&
              one_page[0].line_count == 3u,
          "pagination capacity fills a prefix and returns total pages");
    CHECK(qwl_paginate_lines(4u, 0.3, 0.1, pages, 6u) == 2u &&
              pages[0].line_count == 3u && pages[1].line_count == 1u,
          "fractional page/line ratio tolerates floating representation");
    CHECK(qwl_paginate_lines(0u, 30.0, 10.0, pages, 6u) == 0u,
          "zero lines produce zero pages");
    CHECK(qwl_paginate_lines(3u, 5.0, 10.0, pages, 6u) ==
              QWL_LINE_COUNT_INVALID,
          "page too short for one whole line is invalid");
    CHECK(qwl_paginate_lines(3u, 0.0, 10.0, pages, 6u) ==
              QWL_LINE_COUNT_INVALID &&
              qwl_paginate_lines(3u, 30.0, -1.0, pages, 6u) ==
                  QWL_LINE_COUNT_INVALID &&
              qwl_paginate_lines(3u, NAN, 10.0, pages, 6u) ==
                  QWL_LINE_COUNT_INVALID,
          "zero, negative and non-finite page metrics are invalid");

    /* qwl_paginate_lines_from: the first page has only a few lines left. */
    memset(pages, 0, sizeof(pages));
    CHECK(qwl_paginate_lines_from(8u, 2u, 30.0, 10.0, pages, 6u) == 3u,
          "first page takes two lines, later pages three");
    CHECK(pages[0].first_line == 0u && pages[0].line_count == 2u &&
              pages[1].first_line == 2u && pages[1].line_count == 3u &&
              pages[2].first_line == 5u && pages[2].line_count == 3u,
          "leading-capacity slices preserve order and counts");
    CHECK(qwl_paginate_lines_from(2u, 2u, 30.0, 10.0, pages, 6u) == 1u &&
              pages[0].first_line == 0u && pages[0].line_count == 2u,
          "all lines fit on the first page");
    CHECK(qwl_paginate_lines_from(7u, 99u, 30.0, 10.0, pages, 6u) == 3u &&
              pages[0].first_line == 0u && pages[0].line_count == 3u,
          "first-page capacity is clamped to one full page");
    CHECK(qwl_paginate_lines_from(7u, 0u, 30.0, 10.0, pages, 6u) == 3u &&
              pages[0].first_line == 0u && pages[0].line_count == 3u &&
              pages[2].first_line == 6u && pages[2].line_count == 1u,
          "zero leading capacity emits no empty slice and starts full pages at 0");
    CHECK(qwl_paginate_lines_from(8u, 1u, 30.0, 10.0, NULL, 0u) == 4u,
          "NULL output counts the partial first page plus full pages");
    memset(one_page, 0, sizeof(one_page));
    CHECK(qwl_paginate_lines_from(8u, 2u, 30.0, 10.0, one_page, 1u) == 3u &&
              one_page[0].first_line == 0u &&
              one_page[0].line_count == 2u,
          "leading-capacity pagination fills only the given prefix");
    CHECK(qwl_paginate_lines_from(0u, 2u, 30.0, 10.0, pages, 6u) == 0u,
          "zero lines produce zero leading-capacity pages");
    CHECK(qwl_paginate_lines_from(3u, 1u, 5.0, 10.0, pages, 6u) ==
                  QWL_LINE_COUNT_INVALID &&
              qwl_paginate_lines_from(3u, 1u, NAN, 10.0, pages, 6u) ==
                  QWL_LINE_COUNT_INVALID &&
              qwl_paginate_lines_from(3u, 1u, 30.0, -1.0, pages, 6u) ==
                  QWL_LINE_COUNT_INVALID,
          "invalid page metrics are rejected without writing");

    if (failures != 0) {
        fprintf(stderr, "line_layout_test: %d failure(s), %d checks\n",
                failures, checks);
        return 1;
    }
    printf("line_layout_test: %d checks passed\n", checks);
    return 0;
}
