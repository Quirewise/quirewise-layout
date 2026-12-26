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
    QwlLineBox lines[7];
    QwlLineBox bad_lines[1];
    QwlFlowLine placed[7];
    QwlFlowLine limited[2];
    QwlLineBox blines[11];
    QwlFlowLine bout[11];
    QwlFlowLine bplain[11];
    QwlFlowLine oout[12];
    QwlFlowObstacle obs[2];
    QwlFlowObstacle obs2[2];
    QwlFlowLine obout[11];
    QwlFlowLine obase[11];
    QwlFlowGrid grid;
    const double widths[7] = {40.0, 50.0, 30.0, 60.0, 20.0, 70.0, 10.0};
    const double center_widths[2] = {40.0, 120.0};
    size_t i;

    for (i = 0u; i < 7u; ++i) {
        lines[i].first_item = i;
        lines[i].item_count = 1u;
        lines[i].word_count = 1u;
        lines[i].x = 0.0;
        lines[i].width = widths[i];
        lines[i].end = QWL_LINE_END_INPUT;
        placed[i].line_index = 999u;
        placed[i].page_index = 999u;
        placed[i].column_index = 999u;
        placed[i].row_index = 999u;
        placed[i].x = -1.0;
        placed[i].y = -1.0;
    }
    grid.left = 10.0;
    grid.top = 20.0;
    grid.column_width = 60.0;
    grid.column_gap = 10.0;
    grid.column_count = 2u;
    grid.leading = 12.0;
    grid.column_height = 36.0;
    grid.alignment = QWL_LINE_ALIGN_START;

    CHECK(qwl_flow_lines(lines, 7u, &grid, placed, 7u) == 7u,
          "flow reports every placed line");
    CHECK(placed[0].line_index == 0u && placed[0].page_index == 0u &&
              placed[0].column_index == 0u && placed[0].row_index == 0u &&
              near(placed[0].x, 10.0) && near(placed[0].y, 20.0),
          "first line starts at first column top");
    CHECK(placed[1].column_index == 0u && placed[1].row_index == 1u &&
              placed[2].row_index == 2u && near(placed[2].y, 44.0) &&
              placed[2].column_index == 0u,
          "first column fills rows before moving right");
    CHECK(placed[3].line_index == 3u && placed[3].page_index == 0u &&
              placed[3].column_index == 1u && placed[3].row_index == 0u &&
              near(placed[3].x, 80.0) && near(placed[3].y, 20.0),
          "second column starts at its own left and top");
    CHECK(placed[5].column_index == 1u && placed[5].row_index == 2u &&
              near(placed[5].y, 44.0),
          "second column reaches its bottom row");
    CHECK(placed[6].line_index == 6u && placed[6].page_index == 1u &&
              placed[6].column_index == 0u && placed[6].row_index == 0u &&
              near(placed[6].x, 10.0) && near(placed[6].y, 20.0),
          "overflow starts a new page at the first column");

    grid.alignment = QWL_LINE_ALIGN_CENTER;
    CHECK(qwl_flow_lines(lines, 2u, &grid, placed, 7u) == 2u &&
              near(placed[0].x, 20.0) && near(placed[1].x, 15.0),
          "center alignment offsets each line within its column");
    CHECK(qwl_flow_lines(lines, 2u, &grid, placed, 7u) == 2u &&
              placed[0].column_index == 0u && placed[1].column_index == 0u,
          "short placement call does not place a second column");
    {
        QwlLineBox center_lines[2];
        center_lines[0] = lines[0];
        center_lines[1] = lines[0];
        center_lines[0].width = center_widths[0];
        center_lines[1].width = center_widths[1];
        CHECK(qwl_flow_lines(center_lines, 2u, &grid, placed, 7u) == 2u &&
                  near(placed[0].x, 20.0) && near(placed[1].x, -20.0),
              "center alignment allows an oversized line to overflow left");
        grid.alignment = QWL_LINE_ALIGN_END;
        CHECK(qwl_flow_lines(center_lines, 2u, &grid, placed, 7u) == 2u &&
                  near(placed[0].x, 30.0) && near(placed[1].x, -50.0),
              "end alignment offsets to the column right and may overflow");
        grid.alignment = QWL_LINE_ALIGN_START;
        CHECK(qwl_flow_lines(center_lines, 2u, &grid, placed, 7u) == 2u &&
                  near(placed[0].x, 10.0) && near(placed[1].x, 10.0),
                  "start alignment ignores line width for its origin");
    }

    CHECK(qwl_flow_lines(lines, 7u, &grid, NULL, 0u) == 7u,
          "NULL flow output queries placement count");
    limited[0].line_index = 777u;
    limited[1].line_index = 777u;
    CHECK(qwl_flow_lines(lines, 7u, &grid, limited, 2u) == 7u &&
              limited[0].line_index == 0u && limited[1].line_index == 1u &&
              limited[0].column_index == 0u && limited[1].row_index == 1u,
          "capacity writes only the placement prefix and returns total");
    CHECK(qwl_flow_lines(NULL, 0u, &grid, placed, 7u) == 0u,
          "zero lines need no input pointer and yield zero placements");

    grid.column_height = 0.3;
    grid.leading = 0.1;
    CHECK(qwl_flow_lines(lines, 7u, &grid, placed, 7u) == 7u &&
              placed[2].column_index == 0u && placed[2].row_index == 2u &&
              placed[3].column_index == 1u && placed[3].row_index == 0u &&
              placed[6].page_index == 1u,
          "fractional column height/leading keeps whole-row capacity");
    grid.leading = 12.0;
    grid.column_height = 36.0;

    CHECK(qwl_flow_lines(NULL, 0u, NULL, NULL, 0u) ==
              QWL_LINE_COUNT_INVALID,
          "NULL grid is invalid even for zero lines");
    CHECK(qwl_flow_lines(NULL, 1u, &grid, placed, 7u) ==
              QWL_LINE_COUNT_INVALID,
          "nonempty flow requires line boxes");
    grid.alignment = 3;
    CHECK(qwl_flow_lines(lines, 1u, &grid, placed, 7u) ==
              QWL_LINE_COUNT_INVALID,
          "unknown alignment is invalid");
    grid.alignment = QWL_LINE_ALIGN_START;
    grid.column_width = 0.0;
    CHECK(qwl_flow_lines(lines, 1u, &grid, placed, 7u) ==
              QWL_LINE_COUNT_INVALID,
          "zero column width is invalid");
    grid.column_width = 60.0;
    grid.column_gap = -1.0;
    CHECK(qwl_flow_lines(lines, 1u, &grid, placed, 7u) ==
              QWL_LINE_COUNT_INVALID,
          "negative column gap is invalid");
    grid.column_gap = 10.0;
    grid.column_count = 0u;
    CHECK(qwl_flow_lines(lines, 1u, &grid, placed, 7u) ==
              QWL_LINE_COUNT_INVALID,
          "zero columns is invalid");
    grid.column_count = 2u;
    grid.leading = 0.0;
    CHECK(qwl_flow_lines(lines, 1u, &grid, placed, 7u) ==
              QWL_LINE_COUNT_INVALID,
          "zero leading is invalid");
    grid.leading = 12.0;
    grid.column_height = 11.0;
    CHECK(qwl_flow_lines(lines, 1u, &grid, placed, 7u) ==
              QWL_LINE_COUNT_INVALID,
          "column too short for one line is invalid");
    grid.column_height = 36.0;
    bad_lines[0] = lines[0];
    bad_lines[0].width = NAN;
    CHECK(qwl_flow_lines(bad_lines, 1u, &grid, placed, 7u) ==
              QWL_LINE_COUNT_INVALID,
          "non-finite line width is invalid");
    bad_lines[0].width = -1.0;
    CHECK(qwl_flow_lines(bad_lines, 1u, &grid, placed, 7u) ==
              QWL_LINE_COUNT_INVALID &&
              placed[0].line_index == 0u,
          "negative line width is invalid without overwriting output");

    /* ---- balanced last page ---- */
    for (i = 0u; i < 11u; ++i) {
        blines[i] = lines[i % 7u];
        blines[i].first_item = i;
        bout[i].line_index = 999u;
    }
    grid.left = 10.0;
    grid.top = 20.0;
    grid.column_width = 60.0;
    grid.column_gap = 10.0;
    grid.leading = 12.0;
    grid.column_height = 24.0; /* two rows per column */
    grid.alignment = QWL_LINE_ALIGN_START;
    grid.column_count = 3u;
    CHECK(qwl_flow_lines(blines, 8u, &grid, bplain, 8u) == 8u &&
              qwl_flow_lines_balanced(blines, 8u, &grid, 0u, bout, 8u) == 8u,
          "balanced flow places every line");
    {
        int first_page_same = 1;
        for (i = 0u; i < 6u; ++i) {
            if (bout[i].page_index != bplain[i].page_index ||
                bout[i].column_index != bplain[i].column_index ||
                bout[i].row_index != bplain[i].row_index ||
                !near(bout[i].x, bplain[i].x) ||
                !near(bout[i].y, bplain[i].y)) {
                first_page_same = 0;
            }
        }
        CHECK(first_page_same == 1,
              "full earlier page keeps column-major fill");
    }
    CHECK(bplain[6].page_index == 1u && bplain[6].column_index == 0u &&
              bplain[6].row_index == 0u && bplain[7].page_index == 1u &&
              bplain[7].column_index == 0u && bplain[7].row_index == 1u,
          "ordinary flow stacks the two last lines in the first column");
    CHECK(bout[6].page_index == 1u && bout[6].column_index == 0u &&
              bout[6].row_index == 0u && bout[7].page_index == 1u &&
              bout[7].column_index == 1u && bout[7].row_index == 0u &&
              near(bout[7].x, 80.0) && near(bout[7].y, 20.0),
          "balanced flow puts one line in each of the first two columns");
    CHECK(qwl_flow_lines_balanced(blines, 8u, &grid, 2u, bout, 8u) == 8u &&
              bout[6].column_index == 0u && bout[7].column_index == 1u &&
              bout[7].row_index == 0u,
          "balancing over two columns keeps one line per column here");
    CHECK(qwl_flow_lines_balanced(blines, 8u, &grid, 1u, bout, 8u) == 8u &&
              bout[6].column_index == 0u && bout[6].row_index == 0u &&
              bout[7].column_index == 0u && bout[7].row_index == 1u,
          "one balanced column falls back to ordinary fill");
    CHECK(qwl_flow_lines_balanced(blines, 8u, &grid, 9u, bout, 8u) == 8u &&
              bout[7].column_index == 1u && bout[7].row_index == 0u,
          "balanced_columns above column_count selects every column");
    CHECK(qwl_flow_lines_balanced(blines, 6u, &grid, 0u, bout, 6u) == 6u &&
              bout[5].page_index == 0u && bout[5].column_index == 2u,
          "a full last page is unchanged by balancing");
    grid.column_count = 4u;
    CHECK(qwl_flow_lines(blines, 11u, &grid, bplain, 11u) == 11u &&
              qwl_flow_lines_balanced(blines, 11u, &grid, 0u, bout, 11u) ==
                  11u,
          "four-column balanced flow returns all lines");
    CHECK(bplain[8].column_index == 0u && bplain[8].row_index == 0u &&
              bplain[9].column_index == 0u && bplain[9].row_index == 1u &&
              bplain[10].column_index == 1u && bplain[10].row_index == 0u,
          "ordinary four-column flow fills columns greedily");
    CHECK(bout[8].column_index == 0u && bout[8].row_index == 0u &&
              bout[9].column_index == 1u && bout[9].row_index == 0u &&
              bout[10].column_index == 2u && bout[10].row_index == 0u &&
              bout[10].page_index == 1u,
          "four-column balanced flow spreads three lines over three columns");
    CHECK(qwl_flow_lines_balanced(blines, 11u, &grid, 2u, bout, 11u) == 11u &&
              bout[8].column_index == 0u && bout[9].column_index == 0u &&
              bout[9].row_index == 1u && bout[10].column_index == 1u &&
              bout[10].row_index == 0u,
          "balancing over two columns stacks two then one line");
    grid.column_count = 3u;
    grid.alignment = QWL_LINE_ALIGN_CENTER;
    CHECK(qwl_flow_lines_balanced(blines, 8u, &grid, 0u, bout, 8u) == 8u &&
              near(bout[7].x, 90.0),
          "center alignment applies inside the balanced column");
    grid.alignment = QWL_LINE_ALIGN_END;
    CHECK(qwl_flow_lines_balanced(blines, 8u, &grid, 0u, bout, 8u) == 8u &&
              near(bout[7].x, 100.0) && near(bout[6].x, 60.0),
          "end alignment applies inside the balanced columns");
    grid.alignment = QWL_LINE_ALIGN_START;
    CHECK(qwl_flow_lines_balanced(blines, 8u, &grid, 0u, NULL, 0u) == 8u &&
              qwl_flow_lines_balanced(blines, 8u, &grid, 0u, bout, 2u) == 8u &&
              bout[0].line_index == 0u && bout[1].line_index == 1u,
          "balanced flow supports NULL count query and capacity-limited output");
    CHECK(qwl_flow_lines_balanced(NULL, 8u, &grid, 0u, bout, 8u) ==
              QWL_LINE_COUNT_INVALID &&
              qwl_flow_lines_balanced(blines, 8u, NULL, 0u, bout, 8u) ==
                  QWL_LINE_COUNT_INVALID &&
              qwl_flow_lines_balanced(blines, 0u, &grid, 0u, NULL, 0u) == 0u,
          "balanced flow validates input and accepts zero lines");

    /* ---- obstacle-aware flow ---- */
    grid.left = 10.0;
    grid.top = 20.0;
    grid.column_width = 60.0;
    grid.column_gap = 10.0;
    grid.leading = 12.0;
    grid.column_height = 36.0; /* three rows per column */
    grid.alignment = QWL_LINE_ALIGN_START;
    grid.column_count = 2u;
    obs[0].page_index = 0u;
    obs[0].column_index = 0u;
    obs[0].top = 32.0;
    obs[0].bottom = 44.0; /* blocks exactly row 1 of column 0 */
    CHECK(qwl_flow_lines_with_obstacles(blines, 6u, &grid, obs, 1u, oout,
                                        12u) == 6u,
          "obstacle flow reports every line");
    CHECK(oout[0].page_index == 0u && oout[0].column_index == 0u &&
              oout[0].row_index == 0u && near(oout[0].x, 10.0) &&
              near(oout[0].y, 20.0),
          "row 0 of column 0 is free above the obstacle");
    CHECK(oout[1].page_index == 0u && oout[1].column_index == 0u &&
              oout[1].row_index == 2u && near(oout[1].y, 44.0),
          "the line after the blocked row skips below the obstacle");
    CHECK(oout[2].page_index == 0u && oout[2].column_index == 1u &&
              oout[2].row_index == 0u && near(oout[2].x, 80.0) &&
              near(oout[2].y, 20.0),
          "the column is exhausted at the obstacle bottom and the flow moves to the next column");
    CHECK(oout[5].page_index == 1u && oout[5].column_index == 0u &&
              oout[5].row_index == 0u && near(oout[5].y, 20.0),
          "skipped rows shift later lines onto the next page");

    /* Obstacle taller than the column pushes every line out of column 0. */
    obs[0].top = 20.0;
    obs[0].bottom = 100.0;
    CHECK(qwl_flow_lines_with_obstacles(blines, 4u, &grid, obs, 1u, oout,
                                        12u) == 4u &&
              oout[0].column_index == 1u && oout[0].row_index == 0u &&
              oout[2].column_index == 1u && oout[2].row_index == 2u &&
              oout[3].page_index == 1u && oout[3].column_index == 0u &&
              oout[3].row_index == 0u,
          "an obstacle covering the whole column moves the flow to later columns and pages");

    /* Obstacle only in column 1 leaves column 0 untouched. */
    obs[0].column_index = 1u;
    obs[0].top = 32.0;
    obs[0].bottom = 44.0;
    CHECK(qwl_flow_lines_with_obstacles(blines, 6u, &grid, obs, 1u, oout,
                                        12u) == 6u &&
              oout[2].column_index == 0u && oout[2].row_index == 2u &&
              oout[3].column_index == 1u && oout[3].row_index == 0u &&
              oout[4].column_index == 1u && oout[4].row_index == 2u &&
              near(oout[4].y, 44.0) && oout[5].page_index == 1u &&
              oout[5].column_index == 0u && oout[5].row_index == 0u,
          "only lines of the obstacle's column skip rows");

    /* A zero-height obstacle is empty: identical to the ordinary flow. */
    {
        int same = 1;
        obs[0].column_index = 0u;
        obs[0].top = 40.0;
        obs[0].bottom = 40.0;
        CHECK(qwl_flow_lines(blines, 6u, &grid, bplain, 6u) == 6u &&
                  qwl_flow_lines_with_obstacles(blines, 6u, &grid, obs, 1u,
                                                oout, 12u) == 6u,
              "empty obstacle flow returns all lines");
        for (i = 0u; i < 6u; ++i) {
            if (oout[i].page_index != bplain[i].page_index ||
                oout[i].column_index != bplain[i].column_index ||
                oout[i].row_index != bplain[i].row_index ||
                !near(oout[i].x, bplain[i].x) ||
                !near(oout[i].y, bplain[i].y)) {
                same = 0;
            }
        }
        CHECK(same == 1, "a zero-height obstacle changes nothing");
    }

    /* Alignment offsets apply to the obstacle-free cell position. */
    obs[0].column_index = 0u;
    obs[0].top = 32.0;
    obs[0].bottom = 44.0;
    grid.alignment = QWL_LINE_ALIGN_CENTER;
    CHECK(qwl_flow_lines_with_obstacles(blines, 6u, &grid, obs, 1u, oout,
                                        12u) == 6u &&
              near(oout[0].x, 20.0) && near(oout[1].x, 15.0) &&
              near(oout[2].x, 95.0),
          "center alignment is applied inside flow cells shifted by obstacles");
    grid.alignment = QWL_LINE_ALIGN_END;
    CHECK(qwl_flow_lines_with_obstacles(blines, 6u, &grid, obs, 1u, oout,
                                        12u) == 6u &&
              near(oout[0].x, 30.0) && near(oout[1].x, 20.0) &&
              near(oout[2].x, 110.0),
          "end alignment is applied inside flow cells shifted by obstacles");
    grid.alignment = QWL_LINE_ALIGN_START;

    /* An obstacle on page 1 only affects lines that reach page 1. */
    obs[0].page_index = 1u;
    obs[0].column_index = 0u;
    obs[0].top = 20.0;
    obs[0].bottom = 32.0;
    CHECK(qwl_flow_lines_with_obstacles(blines, 7u, &grid, obs, 1u, oout,
                                        12u) == 7u &&
              oout[5].page_index == 0u && oout[5].column_index == 1u &&
              oout[5].row_index == 2u && oout[6].page_index == 1u &&
              oout[6].column_index == 0u && oout[6].row_index == 1u &&
              near(oout[6].y, 32.0),
          "page-specific obstacles leave earlier pages unchanged");

    /* Validation and the out==NULL count query. */
    CHECK(qwl_flow_lines_with_obstacles(blines, 1u, &grid, NULL, 1u, oout,
                                        12u) == QWL_LINE_COUNT_INVALID,
          "NULL obstacles with a positive count are invalid");
    obs[0].top = 50.0;
    obs[0].bottom = 40.0;
    CHECK(qwl_flow_lines_with_obstacles(blines, 1u, &grid, obs, 1u, oout,
                                        12u) == QWL_LINE_COUNT_INVALID,
          "an inverted obstacle is invalid");
    obs[0].top = 20.0;
    obs[0].bottom = 32.0;
    obs[0].column_index = 2u;
    CHECK(qwl_flow_lines_with_obstacles(blines, 1u, &grid, obs, 1u, oout,
                                        12u) == QWL_LINE_COUNT_INVALID,
          "an obstacle column outside the grid is invalid");
    obs[0].column_index = 0u;
    obs[0].top = NAN;
    CHECK(qwl_flow_lines_with_obstacles(blines, 1u, &grid, obs, 1u, oout,
                                        12u) == QWL_LINE_COUNT_INVALID,
          "a non-finite obstacle is invalid");
    obs[0].top = 20.0;
    obs[0].bottom = 32.0;
    obs[0].page_index = 0u;
    CHECK(qwl_flow_lines_with_obstacles(blines, 6u, &grid, obs, 1u, NULL,
                                        0u) == 6u &&
              qwl_flow_lines_with_obstacles(blines, 0u, &grid, NULL, 0u,
                                            NULL, 0u) == 0u,
          "obstacle flow supports the NULL count query and zero lines");

    /* ---- obstacle-aware flow with a balanced last page ---- */
    grid.left = 10.0;
    grid.top = 20.0;
    grid.column_width = 60.0;
    grid.column_gap = 10.0;
    grid.leading = 12.0;
    grid.column_height = 36.0; /* three rows per column */
    grid.alignment = QWL_LINE_ALIGN_START;
    grid.column_count = 2u;
    {
        /* Without obstacles the new API must reproduce the existing
         * balanced-flow oracle for every balanced_columns value. */
        static const size_t counts[4] = {6u, 7u, 8u, 11u};
        static const size_t bcols[5] = {0u, 1u, 2u, 3u, 5u};
        size_t ci, bi, k;
        int all_equal = 1;
        for (ci = 0u; ci < 4u; ++ci) {
            size_t n = counts[ci];
            for (bi = 0u; bi < 5u; ++bi) {
                if (qwl_flow_lines_balanced(blines, n, &grid, bcols[bi],
                                            obase, n) != n ||
                    qwl_flow_lines_with_obstacles_balanced(
                        blines, n, &grid, NULL, 0u, bcols[bi], obout,
                        n) != n) {
                    all_equal = 0;
                    continue;
                }
                for (k = 0u; k < n; ++k) {
                    if (obout[k].line_index != obase[k].line_index ||
                        obout[k].page_index != obase[k].page_index ||
                        obout[k].column_index != obase[k].column_index ||
                        obout[k].row_index != obase[k].row_index ||
                        !near(obout[k].x, obase[k].x) ||
                        !near(obout[k].y, obase[k].y)) {
                        all_equal = 0;
                    }
                }
            }
        }
        CHECK(all_equal == 1,
              "with no obstacles the obstacle-balanced flow equals qwl_flow_lines_balanced for 6/7/8/11 lines and balanced_columns 0/1/2/3/5");
    }
    grid.column_count = 3u;
    {
        size_t k;
        int equal = 1;
        if (qwl_flow_lines_balanced(blines, 9u, &grid, 2u, obase, 9u) != 9u ||
            qwl_flow_lines_with_obstacles_balanced(blines, 9u, &grid, NULL, 0u,
                                                   2u, obout, 9u) != 9u) {
            equal = 0;
        } else {
            for (k = 0u; k < 9u; ++k) {
                if (obout[k].page_index != obase[k].page_index ||
                    obout[k].column_index != obase[k].column_index ||
                    obout[k].row_index != obase[k].row_index ||
                    !near(obout[k].y, obase[k].y)) {
                    equal = 0;
                }
            }
        }
        CHECK(equal == 1,
              "3 columns, 9 lines, balanced_columns=2: a 5-row chunk exceeds the 3-row columns and falls back to the ordinary layout, exactly like qwl_flow_lines_balanced");
    }

    /* Back to 2 columns x 3 rows. The obstacle blocks row 1 of page 0
     * column 0 only. */
    grid.column_count = 2u;
    obs[0].page_index = 0u;
    obs[0].column_index = 0u;
    obs[0].top = 32.0;
    obs[0].bottom = 44.0;
    CHECK(qwl_flow_lines_with_obstacles(blines, 8u, &grid, obs, 1u, obase,
                                        11u) == 8u,
          "sequential obstacle baseline places 8 lines");
    CHECK(qwl_flow_lines_with_obstacles_balanced(blines, 8u, &grid, obs, 1u,
                                                 2u, obout, 11u) == 8u,
          "obstacle-balanced flow places 8 lines");
    {
        size_t k;
        int prefix = 1;
        for (k = 0u; k < 5u; ++k) {
            if (obout[k].page_index != obase[k].page_index ||
                obout[k].column_index != obase[k].column_index ||
                obout[k].row_index != obase[k].row_index ||
                !near(obout[k].x, obase[k].x) ||
                !near(obout[k].y, obase[k].y)) {
                prefix = 0;
            }
        }
        CHECK(prefix == 1,
              "lines 0..4 on the earlier page keep the sequential obstacle placements (col0 rows 0,2; col1 rows 0,1,2)");
    }
    CHECK(obout[5].page_index == 1u && obout[5].column_index == 0u &&
              obout[5].row_index == 0u && near(obout[5].x, 10.0) &&
              near(obout[5].y, 20.0),
          "balanced tail line 5 starts at the top of column 0 on the last page");
    CHECK(obout[6].page_index == 1u && obout[6].column_index == 0u &&
              obout[6].row_index == 1u && near(obout[6].y, 32.0),
          "line 6 is the second row of column 0's two-line chunk");
    CHECK(obout[7].page_index == 1u && obout[7].column_index == 1u &&
              obout[7].row_index == 0u && near(obout[7].x, 80.0) &&
              near(obout[7].y, 20.0),
          "line 7 starts column 1's chunk instead of staying in column 0");
    CHECK(obase[7].page_index == 1u && obase[7].column_index == 0u &&
              obase[7].row_index == 2u,
          "the sequential baseline had kept line 7 in column 0 row 2");
    CHECK(qwl_flow_lines_with_obstacles_balanced(blines, 8u, &grid, obs, 1u,
                                                 0u, obout, 11u) == 8u &&
              obout[5].column_index == 0u && obout[5].row_index == 0u &&
              obout[6].column_index == 0u && obout[6].row_index == 1u &&
              obout[7].column_index == 1u && obout[7].row_index == 0u,
          "balanced_columns=0 selects every column");
    CHECK(qwl_flow_lines_with_obstacles_balanced(blines, 8u, &grid, obs, 1u,
                                                 7u, obout, 11u) == 8u &&
              obout[6].column_index == 0u && obout[6].row_index == 1u &&
              obout[7].column_index == 1u && obout[7].row_index == 0u,
          "balanced_columns greater than column_count is clamped to every column");
    {
        size_t k;
        int same = 1;
        if (qwl_flow_lines_with_obstacles_balanced(blines, 8u, &grid, obs, 1u,
                                                   1u, obout, 11u) != 8u) {
            same = 0;
        } else {
            for (k = 0u; k < 8u; ++k) {
                if (obout[k].page_index != obase[k].page_index ||
                    obout[k].column_index != obase[k].column_index ||
                    obout[k].row_index != obase[k].row_index ||
                    !near(obout[k].y, obase[k].y)) {
                    same = 0;
                }
            }
        }
        CHECK(same == 1,
              "balanced_columns=1 falls back to the ordinary obstacle flow");
    }

    /* Obstacle on the final page, column 1, blocking row 0 only: the
     * three-line tail becomes col0 lines 5,6 at rows 0,1 and col1 line 7
     * skipping to row 1 (y=32). */
    obs2[0] = obs[0];
    obs2[1].page_index = 1u;
    obs2[1].column_index = 1u;
    obs2[1].top = 20.0;
    obs2[1].bottom = 32.0;
    CHECK(qwl_flow_lines_with_obstacles_balanced(blines, 8u, &grid, obs2, 2u,
                                                 2u, obout, 11u) == 8u &&
              obout[5].page_index == 1u && obout[5].column_index == 0u &&
              obout[5].row_index == 0u && obout[6].page_index == 1u &&
              obout[6].column_index == 0u && obout[6].row_index == 1u &&
              obout[7].page_index == 1u && obout[7].column_index == 1u &&
              obout[7].row_index == 1u && near(obout[7].y, 32.0),
          "a final-page obstacle in column 1 is skipped by that column's balanced chunk (line 7 at row 1), while column 0 keeps rows 0-1");

    /* Obstacle on the final page, column 0, blocking rows 0 and 1: the
     * two-line chunk for column 0 starts at row 2, so its second line
     * overflows -> the whole result falls back to the sequential obstacle
     * flow (line 5 at col0 row 2; lines 6,7 at col1 rows 0,1). */
    obs2[1].column_index = 0u;
    obs2[1].top = 20.0;
    obs2[1].bottom = 44.0;
    CHECK(qwl_flow_lines_with_obstacles(blines, 8u, &grid, obs2, 2u, obase,
                                        11u) == 8u &&
              qwl_flow_lines_with_obstacles_balanced(blines, 8u, &grid, obs2,
                                                     2u, 2u, obout,
                                                     11u) == 8u,
          "both obstacle flows place 8 lines with a two-row obstacle on the final page");
    {
        size_t k;
        int same = 1;
        for (k = 0u; k < 8u; ++k) {
            if (obout[k].page_index != obase[k].page_index ||
                obout[k].column_index != obase[k].column_index ||
                obout[k].row_index != obase[k].row_index ||
                !near(obout[k].x, obase[k].x) ||
                !near(obout[k].y, obase[k].y)) {
                same = 0;
            }
        }
        CHECK(same == 1,
              "a balanced chunk that cannot fit its column falls back to the whole sequential obstacle flow");
    }
    CHECK(obout[5].page_index == 1u && obout[5].column_index == 0u &&
              obout[5].row_index == 2u && near(obout[5].y, 44.0) &&
              obout[6].page_index == 1u && obout[6].column_index == 1u &&
              obout[6].row_index == 0u && obout[7].column_index == 1u &&
              obout[7].row_index == 1u,
          "fallback keeps the sequential tail: line 5 below the obstacle (col0 row2), lines 6-7 in column 1 rows 0,1");

    /* Capacity-limited prefix, NULL count query, zero lines, validation. */
    CHECK(qwl_flow_lines_with_obstacles(blines, 8u, &grid, obs, 1u, obase,
                                        11u) == 8u,
          "sequential baseline recomputed for the capacity test");
    {
        size_t k;
        int prefix = 1;
        for (k = 0u; k < 11u; ++k) {
            obout[k].line_index = 999u;
            obout[k].page_index = 999u;
            obout[k].column_index = 999u;
            obout[k].row_index = 999u;
            obout[k].x = -1.0;
            obout[k].y = -1.0;
        }
        CHECK(qwl_flow_lines_with_obstacles_balanced(blines, 8u, &grid, obs, 1u,
                                                     2u, NULL, 0u) == 8u,
              "out==NULL returns the line count");
        CHECK(qwl_flow_lines_with_obstacles_balanced(blines, 8u, &grid, obs, 1u,
                                                     2u, obout, 6u) == 8u,
              "capacity 6 still returns the total of 8 lines");
        for (k = 0u; k < 6u; ++k) {
            if (obout[k].page_index != obase[k].page_index ||
                obout[k].column_index != obase[k].column_index ||
                obout[k].row_index != obase[k].row_index ||
                !near(obout[k].y, obase[k].y)) {
                prefix = 0;
            }
        }
        for (k = 6u; k < 11u; ++k) {
            if (obout[k].line_index != 999u || obout[k].page_index != 999u ||
                obout[k].column_index != 999u || obout[k].x != -1.0) {
                prefix = 0;
            }
        }
        CHECK(prefix == 1,
              "capacity-limited call writes only the first 6 placements (equal to the sequential prefix) and leaves slots 6..10 untouched");
    }
    CHECK(qwl_flow_lines_with_obstacles_balanced(NULL, 8u, &grid, obs, 1u, 2u,
                                                 obout, 11u) ==
                  QWL_LINE_COUNT_INVALID &&
              qwl_flow_lines_with_obstacles_balanced(blines, 8u, NULL, obs, 1u,
                                                     2u, obout, 11u) ==
                  QWL_LINE_COUNT_INVALID &&
              qwl_flow_lines_with_obstacles_balanced(blines, 8u, &grid, NULL,
                                                     1u, 2u, obout, 11u) ==
                  QWL_LINE_COUNT_INVALID,
          "obstacle-balanced flow rejects NULL lines, grid and obstacles");
    obs2[1].top = 40.0;
    obs2[1].bottom = 30.0;
    CHECK(qwl_flow_lines_with_obstacles_balanced(blines, 8u, &grid, obs2, 2u,
                                                 2u, obout, 11u) ==
              QWL_LINE_COUNT_INVALID,
          "an inverted obstacle is invalid in the balanced variant");
    CHECK(qwl_flow_lines_with_obstacles_balanced(blines, 8u, &grid, obs, 1u, 2u,
                                                 NULL, 0u) == 8u &&
              qwl_flow_lines_with_obstacles_balanced(blines, 0u, &grid, NULL,
                                                     0u, 2u, NULL, 0u) == 0u,
          "obstacle-balanced flow supports the NULL count query and zero lines");

    if (failures != 0) {
        fprintf(stderr, "flow_layout_test: %d failure(s), %d checks\n",
                failures, checks);
        return 1;
    }
    printf("flow_layout_test: %d checks passed\n", checks);
    return 0;
}
