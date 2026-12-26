#include "quirewise/layout/layout.h"

#include <math.h>
#include <stdio.h>

static int failures;
static int checks;

#define CHECK(condition, ...) do {                                          \
    ++checks;                                                               \
    if (!(condition)) {                                                     \
        ++failures;                                                         \
        fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #condition);        \
    }                                                                       \
} while (0)

static int near(double a, double b) {
    double diff = a > b ? a - b : b - a;
    return diff <= 1e-12;
}

int main(void) {
    const QwlWrapItem p0_items[4] = {
        {40.0, QWL_WRAP_WORD}, {50.0, QWL_WRAP_WORD},
        {40.0, QWL_WRAP_WORD}, {30.0, QWL_WRAP_WORD}
    };
    const QwlWrapItem p1_items[4] = {
        {20.0, QWL_WRAP_WORD}, {20.0, QWL_WRAP_WORD},
        {0.0, QWL_WRAP_HARD_BREAK}, {30.0, QWL_WRAP_WORD}
    };
    const QwlWrapItem p2_items[4] = {
        {20.0, QWL_WRAP_WORD}, {20.0, QWL_WRAP_WORD},
        {20.0, QWL_WRAP_WORD}, {30.0, QWL_WRAP_WORD}
    };
    QwlParagraphBlock blocks[3];
    QwlDocumentGrid grid = {10.0, 20.0, 100.0, 20.0, 2u, 10.0, 30.0, 5.0, 0};
    QwlFlowParagraphLine lines[8];
    QwlFlowParagraphLine limited[3];
    QwlParagraphBlock invalid[1];
    QwlWrapItem bad_items[1] = {{10.0, QWL_WRAP_WORD}};
    size_t i;

    blocks[0].items = p0_items;
    blocks[0].item_count = 4u;
    blocks[0].first_line_indent = 10.0;
    blocks[0].alignment = QWL_LINE_ALIGN_START;
    blocks[0].space_before_rows = 0u;
    blocks[0].space_after_rows = 0u;
    blocks[0].keep_together = 0;
    blocks[0].keep_with_next = 0;
    blocks[0].orphan_lines = 0u;
    blocks[0].widow_lines = 0u;
    blocks[1].items = p1_items;
    blocks[1].item_count = 4u;
    blocks[1].first_line_indent = 0.0;
    blocks[1].alignment = QWL_LINE_ALIGN_CENTER;
    blocks[1].space_before_rows = 0u;
    blocks[1].space_after_rows = 0u;
    blocks[1].keep_together = 0;
    blocks[1].keep_with_next = 0;
    blocks[1].orphan_lines = 0u;
    blocks[1].widow_lines = 0u;
    blocks[2].items = p2_items;
    blocks[2].item_count = 4u;
    blocks[2].first_line_indent = 0.0;
    blocks[2].alignment = QWL_LINE_ALIGN_JUSTIFY;
    blocks[2].space_before_rows = 0u;
    blocks[2].space_after_rows = 0u;
    blocks[2].keep_together = 0;
    blocks[2].keep_with_next = 0;
    blocks[2].orphan_lines = 0u;
    blocks[2].widow_lines = 0u;
    for (i = 0u; i < 8u; ++i) {
        lines[i].paragraph_index = 999u;
        lines[i].paragraph_line_index = 999u;
        lines[i].x = -1.0;
        lines[i].y = -1.0;
        lines[i].page_index = 999u;
        lines[i].column_index = 999u;
        lines[i].row_index = 999u;
        lines[i].justified = 0;
    }
    CHECK(qwl_flow_paragraphs(blocks, 3u, &grid, lines, 8u) == 7u,
          "three paragraphs flow into seven placed lines");
    CHECK(lines[0].paragraph_index == 0u &&
              lines[0].paragraph_line_index == 0u &&
              near(lines[0].box.x, 10.0) &&
              near(lines[0].box.width, 40.0) &&
              near(lines[0].x, 20.0) && near(lines[0].y, 20.0) &&
              lines[0].page_index == 0u && lines[0].column_index == 0u &&
              lines[0].row_index == 0u,
          "first paragraph first line uses indent plus column origin");
    CHECK(lines[1].paragraph_index == 0u &&
              lines[1].paragraph_line_index == 1u &&
              near(lines[1].box.x, 0.0) &&
              near(lines[1].box.width, 95.0) &&
              near(lines[1].x, 10.0) && near(lines[1].y, 30.0) &&
              lines[1].row_index == 1u && lines[1].column_index == 0u,
          "continuation line is column-local left aligned");
    CHECK(lines[2].paragraph_line_index == 2u &&
              near(lines[2].box.width, 30.0) &&
              near(lines[2].x, 10.0) && near(lines[2].y, 40.0) &&
              lines[2].row_index == 2u,
          "third line fills last row of first column");
    CHECK(lines[3].paragraph_index == 1u &&
              lines[3].paragraph_line_index == 0u &&
              near(lines[3].box.x, 0.0) &&
              near(lines[3].box.width, 45.0) &&
              near(lines[3].x, 157.5) && near(lines[3].y, 20.0) &&
              lines[3].page_index == 0u &&
              lines[3].column_index == 1u && lines[3].row_index == 0u &&
              lines[3].justified == 0,
          "second paragraph starts at top of second column centered");
    CHECK(lines[4].paragraph_index == 1u &&
              near(lines[4].box.width, 30.0) &&
              near(lines[4].x, 165.0) && near(lines[4].y, 30.0) &&
              lines[4].column_index == 1u && lines[4].row_index == 1u,
          "hard-break continuation stays in column flow");
    CHECK(lines[5].paragraph_index == 2u &&
              lines[5].paragraph_line_index == 0u &&
              near(lines[5].box.width, 70.0) &&
              near(lines[5].x, 130.0) && near(lines[5].y, 40.0) &&
              lines[5].page_index == 0u &&
              lines[5].column_index == 1u && lines[5].row_index == 2u &&
              lines[5].justified == 1 &&
              near(lines[5].extra_word_space, 15.0),
          "third paragraph justifies at bottom of second column");
    CHECK(lines[6].paragraph_index == 2u &&
              lines[6].paragraph_line_index == 1u &&
              near(lines[6].box.width, 30.0) &&
              near(lines[6].x, 10.0) && near(lines[6].y, 20.0) &&
              lines[6].page_index == 1u && lines[6].column_index == 0u &&
              lines[6].row_index == 0u && lines[6].justified == 0 &&
              near(lines[6].extra_word_space, 0.0),
          "final paragraph line starts next page first column");

    CHECK(qwl_flow_paragraphs(blocks, 3u, &grid, NULL, 0u) == 7u,
          "NULL output queries total flowed paragraph lines");
    for (i = 0u; i < 3u; ++i) {
        limited[i].paragraph_index = 777u;
        limited[i].x = -1.0;
    }
    CHECK(qwl_flow_paragraphs(blocks, 3u, &grid, limited, 3u) == 7u &&
              limited[0].paragraph_index == 0u &&
              limited[1].paragraph_index == 0u &&
              limited[2].paragraph_index == 0u &&
              near(limited[2].y, 40.0) &&
              limited[2].row_index == 2u,
          "capacity writes only flowed line prefix and returns total");
    CHECK(qwl_flow_paragraphs(NULL, 0u, &grid, lines, 8u) == 0u,
          "zero paragraph blocks produce zero lines");
    {
        QwlParagraphBlock empty_block = {NULL, 0u, 0.0,
                                         QWL_LINE_ALIGN_START, 0u, 0u, 0, 0,
                                         0u, 0u};
        CHECK(qwl_flow_paragraphs(&empty_block, 1u, &grid, lines, 8u) == 0u,
              "empty measured paragraph consumes no lines");
        CHECK(qwl_flow_paragraphs(&empty_block, 1u, &grid, NULL, 0u) == 0u,
              "empty paragraph query is also zero");
    }
    CHECK(qwl_flow_paragraphs(NULL, 0u, NULL, NULL, 0u) ==
              QWL_LINE_COUNT_INVALID,
          "NULL document grid is invalid even with no blocks");
    CHECK(qwl_flow_paragraphs(NULL, 1u, &grid, lines, 8u) ==
              QWL_LINE_COUNT_INVALID,
          "nonempty blocks require an array");
    grid.column_width = 0.0;
    CHECK(qwl_flow_paragraphs(blocks, 3u, &grid, lines, 8u) ==
              QWL_LINE_COUNT_INVALID,
          "zero document column width is invalid");
    grid.column_width = 100.0;
    grid.column_height = 9.0;
    CHECK(qwl_flow_paragraphs(blocks, 3u, &grid, lines, 8u) ==
              QWL_LINE_COUNT_INVALID,
          "document column too short for one line is invalid");
    grid.column_height = 30.0;
    grid.space_width = -1.0;
    CHECK(qwl_flow_paragraphs(blocks, 3u, &grid, lines, 8u) ==
              QWL_LINE_COUNT_INVALID,
          "negative document space width is invalid");
    grid.space_width = 5.0;
    invalid[0] = blocks[0];
    invalid[0].first_line_indent = 101.0;
    CHECK(qwl_flow_paragraphs(invalid, 1u, &grid, lines, 8u) ==
              QWL_LINE_COUNT_INVALID,
          "paragraph indent beyond column width is invalid");
    invalid[0] = blocks[0];
    invalid[0].alignment = 4;
    CHECK(qwl_flow_paragraphs(invalid, 1u, &grid, lines, 8u) ==
              QWL_LINE_COUNT_INVALID,
          "unknown block alignment is invalid");
    bad_items[0].kind = 5;
    invalid[0] = blocks[0];
    invalid[0].items = bad_items;
    invalid[0].item_count = 1u;
    lines[0].y = -99.0;
    CHECK(qwl_flow_paragraphs(invalid, 1u, &grid, lines, 8u) ==
              QWL_LINE_COUNT_INVALID &&
              near(lines[0].y, -99.0),
          "invalid block item is rejected before writing any output");
    {
        const QwlWrapItem one_a[1] = {{10.0, QWL_WRAP_WORD}};
        const QwlWrapItem one_b[1] = {{20.0, QWL_WRAP_WORD}};
        QwlDocumentGrid spaced_grid = {0.0, 0.0, 100.0, 0.0, 2u,
                                       10.0, 30.0, 5.0, 0};
        QwlParagraphBlock spaced[4];
        spaced[0].items = NULL;
        spaced[0].item_count = 0u;
        spaced[0].first_line_indent = 0.0;
        spaced[0].alignment = QWL_LINE_ALIGN_START;
        spaced[0].space_before_rows = 2u;
        spaced[0].space_after_rows = 2u;
        spaced[0].keep_together = 0;
        spaced[0].keep_with_next = 0;
        spaced[0].orphan_lines = 0u;
        spaced[0].widow_lines = 0u;
        spaced[1].items = one_a;
        spaced[1].item_count = 1u;
        spaced[1].first_line_indent = 0.0;
        spaced[1].alignment = QWL_LINE_ALIGN_START;
        spaced[1].space_before_rows = 1u;
        spaced[1].space_after_rows = 1u;
        spaced[1].keep_together = 0;
        spaced[1].keep_with_next = 0;
        spaced[1].orphan_lines = 0u;
        spaced[1].widow_lines = 0u;
        spaced[2].items = one_b;
        spaced[2].item_count = 1u;
        spaced[2].first_line_indent = 0.0;
        spaced[2].alignment = QWL_LINE_ALIGN_START;
        spaced[2].space_before_rows = 2u;
        spaced[2].space_after_rows = 0u;
        spaced[2].keep_together = 0;
        spaced[2].keep_with_next = 0;
        spaced[2].orphan_lines = 0u;
        spaced[2].widow_lines = 0u;
        CHECK(qwl_flow_paragraphs(spaced, 3u, &spaced_grid, lines, 8u) ==
                  2u,
              "empty block spacing ignored; two non-empty paragraphs emit two lines");
        CHECK(lines[0].paragraph_index == 1u &&
                  near(lines[0].x, 0.0) && near(lines[0].y, 10.0) &&
                  lines[0].page_index == 0u &&
                  lines[0].column_index == 0u &&
                  lines[0].row_index == 1u,
              "space_before_rows applies even at column top");
        CHECK(lines[1].paragraph_index == 2u &&
                  near(lines[1].x, 100.0) && near(lines[1].y, 20.0) &&
                  lines[1].page_index == 0u &&
                  lines[1].column_index == 1u &&
                  lines[1].row_index == 2u,
              "space_after_rows plus next before rows advances into next column and row");
        CHECK(qwl_flow_paragraphs(spaced, 3u, &spaced_grid, limited, 1u) ==
                  2u &&
                  near(limited[0].y, 10.0) &&
                  limited[0].paragraph_index == 1u,
              "spacing does not change total line count or prefix contract");
    }
    {
        const QwlWrapItem pair_items[2] = {
            {60.0, QWL_WRAP_WORD}, {60.0, QWL_WRAP_WORD}
        };
        const QwlWrapItem single_item[1] = {{10.0, QWL_WRAP_WORD}};
        const QwlWrapItem tall_items[4] = {
            {90.0, QWL_WRAP_WORD}, {90.0, QWL_WRAP_WORD},
            {90.0, QWL_WRAP_WORD}, {90.0, QWL_WRAP_WORD}
        };
        QwlDocumentGrid keep_grid = {0.0, 0.0, 100.0, 10.0, 2u,
                                     10.0, 30.0, 5.0, 0};
        QwlParagraphBlock keep[3];
        keep[0].items = pair_items;
        keep[0].item_count = 2u;
        keep[0].first_line_indent = 0.0;
        keep[0].alignment = QWL_LINE_ALIGN_START;
        keep[0].space_before_rows = 0u;
        keep[0].space_after_rows = 0u;
        keep[0].keep_together = 0;
        keep[0].keep_with_next = 0;
        keep[0].orphan_lines = 0u;
        keep[0].widow_lines = 0u;
        keep[1].items = pair_items;
        keep[1].item_count = 2u;
        keep[1].first_line_indent = 0.0;
        keep[1].alignment = QWL_LINE_ALIGN_START;
        keep[1].space_before_rows = 0u;
        keep[1].space_after_rows = 0u;
        keep[1].keep_together = 1;
        keep[1].keep_with_next = 0;
        keep[1].orphan_lines = 0u;
        keep[1].widow_lines = 0u;
        keep[2] = keep[1];
        CHECK(qwl_flow_paragraphs(keep, 2u, &keep_grid, lines, 8u) == 4u &&
                  near(lines[2].x, 110.0) && near(lines[2].y, 0.0) &&
                  lines[2].paragraph_index == 1u &&
                  lines[2].paragraph_line_index == 0u &&
                  lines[2].page_index == 0u &&
                  lines[2].column_index == 1u &&
                  lines[2].row_index == 0u,
              "keep_together moves whole fitting paragraph to next column");
        CHECK(lines[3].paragraph_index == 1u &&
                  lines[3].paragraph_line_index == 1u &&
                  near(lines[3].x, 110.0) && near(lines[3].y, 10.0) &&
                  lines[3].column_index == 1u && lines[3].row_index == 1u,
              "moved paragraph keeps both lines together in next column");
        CHECK(qwl_flow_paragraphs(keep, 3u, &keep_grid, lines, 8u) == 6u &&
                  lines[4].paragraph_index == 2u &&
                  near(lines[4].x, 0.0) && near(lines[4].y, 0.0) &&
                  lines[4].page_index == 1u && lines[4].column_index == 0u &&
                  lines[4].row_index == 0u &&
                  lines[5].paragraph_index == 2u && near(lines[5].y, 10.0) &&
                  lines[5].row_index == 1u,
              "keep_together also moves a fitting paragraph to next page");
        {
            QwlDocumentGrid one_column = {0.0, 0.0, 100.0, 0.0, 1u,
                                          10.0, 30.0, 5.0, 0};
            QwlParagraphBlock oversized[2];
            oversized[0].items = single_item;
            oversized[0].item_count = 1u;
            oversized[0].first_line_indent = 0.0;
            oversized[0].alignment = QWL_LINE_ALIGN_START;
            oversized[0].space_before_rows = 0u;
            oversized[0].space_after_rows = 0u;
            oversized[0].keep_together = 0;
            oversized[0].keep_with_next = 0;
            oversized[0].orphan_lines = 0u;
            oversized[0].widow_lines = 0u;
            oversized[1].items = tall_items;
            oversized[1].item_count = 4u;
            oversized[1].first_line_indent = 0.0;
            oversized[1].alignment = QWL_LINE_ALIGN_START;
            oversized[1].space_before_rows = 0u;
            oversized[1].space_after_rows = 0u;
            oversized[1].keep_together = 1;
            oversized[1].keep_with_next = 0;
            oversized[1].orphan_lines = 0u;
            oversized[1].widow_lines = 0u;
            CHECK(qwl_flow_paragraphs(oversized, 2u, &one_column, lines,
                                      8u) == 5u &&
                      lines[1].paragraph_index == 1u &&
                      lines[1].page_index == 0u &&
                      lines[1].row_index == 1u &&
                      lines[3].paragraph_index == 1u &&
                      lines[3].page_index == 1u &&
                      lines[3].row_index == 0u,
                  "keep_together block taller than a column flows normally");
        }
        keep[1].keep_together = 2;
        lines[0].y = -77.0;
        CHECK(qwl_flow_paragraphs(keep, 2u, &keep_grid, lines, 8u) ==
                  QWL_LINE_COUNT_INVALID &&
                  near(lines[0].y, -77.0),
              "invalid keep_together flag rejected before output");
    }
    {
        const QwlWrapItem pair_items[2] = {
            {60.0, QWL_WRAP_WORD}, {60.0, QWL_WRAP_WORD}
        };
        const QwlWrapItem single_item[1] = {{10.0, QWL_WRAP_WORD}};
        QwlParagraphBlock chain[3];
        size_t j;
        for (j = 0u; j < 3u; ++j) {
            chain[j].first_line_indent = 0.0;
            chain[j].alignment = QWL_LINE_ALIGN_START;
            chain[j].space_before_rows = 0u;
            chain[j].space_after_rows = 0u;
            chain[j].keep_together = 0;
            chain[j].keep_with_next = 0;
            chain[j].orphan_lines = 0u;
            chain[j].widow_lines = 0u;
        }
        chain[0].items = pair_items;
        chain[0].item_count = 2u;
        chain[1].items = single_item;
        chain[1].item_count = 1u;
        chain[1].keep_with_next = 1;
        chain[2].items = pair_items;
        chain[2].item_count = 2u;
        CHECK(qwl_flow_paragraphs(chain, 3u, &grid, lines, 8u) == 5u &&
                  lines[2].paragraph_index == 1u &&
                  near(lines[2].x, 130.0) && near(lines[2].y, 20.0) &&
                  lines[2].column_index == 1u && lines[2].row_index == 0u &&
                  lines[3].paragraph_index == 2u &&
                  near(lines[3].x, 130.0) && near(lines[3].y, 30.0) &&
                  lines[3].row_index == 1u &&
                  near(lines[4].y, 40.0) && lines[4].row_index == 2u,
              "heading keep_with_next moves heading and following body together");
        chain[0] = chain[1];
        chain[0].keep_with_next = 0;
        chain[1] = chain[2];
        chain[1].items = pair_items;
        chain[1].item_count = 2u;
        chain[1].keep_with_next = 1;
        chain[2] = chain[0];
        chain[2].items = pair_items;
        chain[2].item_count = 2u;
        CHECK(qwl_flow_paragraphs(chain, 3u, &grid, lines, 8u) == 5u &&
                  lines[1].paragraph_index == 1u &&
                  near(lines[1].y, 30.0) &&
                  lines[1].column_index == 0u && lines[1].row_index == 1u &&
                  lines[3].paragraph_index == 2u &&
                  near(lines[3].y, 20.0) &&
                  lines[3].column_index == 1u && lines[3].row_index == 0u,
              "keep-with-next chain taller than a column flows normally");
        chain[1].keep_with_next = 2;
        lines[0].y = -55.0;
        CHECK(qwl_flow_paragraphs(chain, 3u, &grid, lines, 8u) ==
                  QWL_LINE_COUNT_INVALID &&
                  near(lines[0].y, -55.0),
              "invalid keep_with_next flag rejected before output");
    }
    {
        const QwlWrapItem quad[4] = {
            {90.0, QWL_WRAP_WORD}, {90.0, QWL_WRAP_WORD},
            {90.0, QWL_WRAP_WORD}, {90.0, QWL_WRAP_WORD}
        };
        QwlDocumentGrid fixed = {0.0, 0.0, 100.0, 0.0, 2u,
                                 10.0, 30.0, 5.0, 0};
        QwlParagraphBlock p;
        p.items = quad;
        p.item_count = 4u;
        p.first_line_indent = 0.0;
        p.alignment = QWL_LINE_ALIGN_START;
        p.space_before_rows = 0u;
        p.space_after_rows = 0u;
        p.keep_together = 0;
        p.keep_with_next = 0;
        p.orphan_lines = 2u;
        p.widow_lines = 2u;
        CHECK(qwl_flow_paragraphs(&p, 1u, &fixed, lines, 8u) == 4u &&
                  lines[0].column_index == 0u &&
                  lines[0].row_index == 0u &&
                  lines[1].column_index == 0u &&
                  lines[1].row_index == 1u &&
                  lines[2].column_index == 1u &&
                  lines[2].row_index == 0u &&
                  lines[3].column_index == 1u &&
                  lines[3].row_index == 1u,
              "orphan/widow two move break to two lines per column");
        p.orphan_lines = 0u;
        p.widow_lines = 0u;
        p.orphan_lines = 2u;
        CHECK(qwl_flow_paragraphs(&p, 1u, &fixed, lines, 8u) == 4u &&
                  lines[0].row_index == 0u &&
                  lines[2].column_index == 0u &&
                  lines[2].row_index == 2u &&
                  lines[3].column_index == 1u &&
                  lines[3].row_index == 0u,
              "orphan-only keeps normal greedy break leaving fewer top lines");
        p.orphan_lines = 2u;
        p.widow_lines = 2u;
        {
            const QwlWrapItem pair[2] = {
                {60.0, QWL_WRAP_WORD}, {60.0, QWL_WRAP_WORD}
            };
            QwlParagraphBlock two[2] = {p, p};
            two[0].items = pair;
            two[0].item_count = 2u;
            two[0].orphan_lines = 0u;
            two[0].widow_lines = 0u;
            CHECK(qwl_flow_paragraphs(two, 2u, &fixed, lines, 8u) == 6u &&
                      lines[2].paragraph_index == 1u &&
                      lines[2].column_index == 1u &&
                      lines[2].row_index == 0u &&
                      lines[3].column_index == 1u &&
                      lines[3].row_index == 1u &&
                      lines[4].page_index == 1u &&
                      lines[4].column_index == 0u &&
                      lines[4].row_index == 0u &&
                      lines[5].row_index == 1u,
                  "no valid break in one-row remainder moves paragraph to fresh column");
            p.orphan_lines = 3u;
            p.widow_lines = 3u;
            CHECK(qwl_flow_paragraphs(&p, 1u, &fixed, lines, 8u) == 4u &&
                      lines[0].row_index == 0u &&
                      lines[2].column_index == 0u &&
                      lines[2].row_index == 2u &&
                      lines[3].column_index == 1u &&
                      lines[3].row_index == 0u,
                  "impossible orphan/widow constraints fall back to greedy fill");
        }
    }

    {
        const QwlWrapItem cw[3] = {
            {10.0, QWL_WRAP_WORD}, {20.0, QWL_WRAP_WORD},
            {30.0, QWL_WRAP_WORD}
        };
        QwlDocumentGrid cg = {0.0, 0.0, 100.0, 10.0, 2u,
                              10.0, 30.0, 5.0, 1};
        QwlParagraphBlock cb[4];
        QwlParagraphBlock eb[3];
        QwlParagraphBlock kb[3];
        QwlFlowParagraphLine collapsed[4];
        QwlDocumentGrid kg = {0.0, 0.0, 100.0, 10.0, 2u,
                              10.0, 40.0, 5.0, 1};
        for (i = 0u; i < 3u; ++i) {
            cb[i].items = &cw[i];
            cb[i].item_count = 1u;
            cb[i].first_line_indent = 0.0;
            cb[i].alignment = QWL_LINE_ALIGN_START;
            cb[i].space_before_rows = i == 0u ? 2u : (i == 1u ? 1u : 2u);
            cb[i].space_after_rows = i == 0u ? 2u : (i == 1u ? 1u : 0u);
            cb[i].keep_together = 0;
            cb[i].keep_with_next = 0;
            cb[i].orphan_lines = 0u;
            cb[i].widow_lines = 0u;
        }
        cb[3] = cb[0];
        cb[3].items = NULL;
        cb[3].item_count = 0u;
        CHECK(qwl_flow_paragraphs(cb, 4u, &cg, collapsed, 4u) == 3u &&
                  collapsed[0].paragraph_index == 0u &&
                  collapsed[0].page_index == 0u &&
                  collapsed[0].column_index == 0u &&
                  collapsed[0].row_index == 0u &&
                  near(collapsed[0].y, 0.0),
              "collapsed spacing drops leading before rows at the column top");
        CHECK(collapsed[1].paragraph_index == 1u &&
                  collapsed[1].page_index == 0u &&
                  collapsed[1].column_index == 1u &&
                  collapsed[1].row_index == 0u &&
                  near(collapsed[1].x, 110.0),
              "collapsed gap uses max(after,before) to reach the next column top");
        CHECK(collapsed[2].paragraph_index == 2u &&
                  collapsed[2].page_index == 1u &&
                  collapsed[2].column_index == 0u &&
                  collapsed[2].row_index == 0u &&
                  near(collapsed[2].y, 0.0),
              "collapsed gap carries flow to the next page and top spacing is dropped");
        CHECK(qwl_flow_paragraphs(cb, 4u, &cg, NULL, 0u) == 3u,
              "collapsed spacing query keeps the total line count");
        cg.collapse_spacing = 0;
        CHECK(qwl_flow_paragraphs(cb, 4u, &cg, collapsed, 4u) == 3u &&
                  collapsed[0].page_index == 0u &&
                  collapsed[0].column_index == 0u &&
                  collapsed[0].row_index == 2u &&
                  collapsed[1].page_index == 1u &&
                  collapsed[1].column_index == 0u &&
                  collapsed[1].row_index == 0u &&
                  collapsed[2].page_index == 1u &&
                  collapsed[2].column_index == 1u &&
                  collapsed[2].row_index == 1u,
              "collapse_spacing=0 keeps additive row spacing");
        cg.collapse_spacing = 2;
        CHECK(qwl_flow_paragraphs(cb, 4u, &cg, collapsed, 4u) ==
                  QWL_LINE_COUNT_INVALID,
              "unknown collapse_spacing value is rejected");
        cg.collapse_spacing = -1;
        CHECK(qwl_flow_paragraphs(cb, 4u, &cg, collapsed, 4u) ==
                  QWL_LINE_COUNT_INVALID,
              "negative collapse_spacing value is rejected");
        cg.collapse_spacing = 1;

        eb[0] = cb[0];
        eb[0].items = &cw[0];
        eb[0].item_count = 1u;
        eb[0].space_before_rows = 0u;
        eb[0].space_after_rows = 2u;
        eb[1] = eb[0];
        eb[1].items = NULL;
        eb[1].item_count = 0u;
        eb[2] = eb[0];
        eb[2].items = &cw[1];
        eb[2].item_count = 1u;
        eb[2].space_before_rows = 0u;
        eb[2].space_after_rows = 0u;
        CHECK(qwl_flow_paragraphs(eb, 3u, &cg, collapsed, 4u) == 2u &&
                  collapsed[0].paragraph_index == 0u &&
                  collapsed[0].row_index == 0u &&
                  collapsed[1].paragraph_index == 2u &&
                  collapsed[1].column_index == 1u &&
                  collapsed[1].row_index == 0u,
              "empty blocks neither reset nor consume pending collapsed spacing");

        for (i = 0u; i < 3u; ++i) {
            kb[i] = cb[i];
            kb[i].keep_together = 0;
            kb[i].keep_with_next = 0;
            kb[i].orphan_lines = 0u;
            kb[i].widow_lines = 0u;
        }
        kb[0].items = &cw[0];
        kb[0].item_count = 1u;
        kb[0].space_before_rows = 0u;
        kb[0].space_after_rows = 0u;
        kb[1].items = &cw[1];
        kb[1].item_count = 1u;
        kb[1].space_before_rows = 0u;
        kb[1].space_after_rows = 2u;
        kb[1].keep_with_next = 1;
        kb[2].items = &cw[2];
        kb[2].item_count = 1u;
        kb[2].space_before_rows = 1u;
        kb[2].space_after_rows = 0u;
        CHECK(qwl_flow_paragraphs(kb, 3u, &kg, collapsed, 4u) == 3u &&
                  collapsed[0].column_index == 0u &&
                  collapsed[0].row_index == 0u &&
                  collapsed[1].paragraph_index == 1u &&
                  collapsed[1].column_index == 1u &&
                  collapsed[1].row_index == 0u &&
                  collapsed[2].paragraph_index == 2u &&
                  collapsed[2].column_index == 1u &&
                  collapsed[2].row_index == 3u,
              "collapsed keep-with-next chain uses collapsed gaps when measuring");
        kg.collapse_spacing = 0;
        CHECK(qwl_flow_paragraphs(kb, 3u, &kg, collapsed, 4u) == 3u &&
                  collapsed[1].column_index == 0u &&
                  collapsed[1].row_index == 1u &&
                  collapsed[2].column_index == 1u &&
                  collapsed[2].row_index == 1u,
              "additive keep-with-next chain is taller and flows normally");
    }

    if (failures != 0) {
        fprintf(stderr, "document_flow_test: %d failure(s), %d checks\n",
                failures, checks);
        return 1;
    }
    printf("document_flow_test: %d checks passed\n", checks);
    return 0;
}
