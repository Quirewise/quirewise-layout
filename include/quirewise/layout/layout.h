/*
 * Quirewise Layout - first extraction slice: vertical glyph metrics lookup.
 *
 * Resolves the inherited CIDFont vertical-writing metrics for one character
 * code from caller-supplied /W2 entries and /DW2 defaults. No PDF parser or
 * allocator is included; the caller owns the entry table. This does not yet
 * choose glyphs, rotate outlines or synthesize punctuation forms. A later
 * slice builds measured-item line boxes and fixed-leading page slices, but
 * still does not shape text, measure fonts, build columns/blocks or integrate
 * with the PDF writer's paragraph loop.
 *
 * Values are in 1/1000 em. w1y is vertical displacement (pen advance);
 * (v1x,v1y) is the glyph's vertical-origin vector. Missing vectors derive
 * v1x from half the supplied horizontal width. Defaults: w1y=-1000,
 * v1y=880. A non-composite font reports SOURCE_NONE (while still exposing
 * the supplied dw2 defaults); a composite font without /W2 reports DW2.
 * Entries are scanned in caller order and the first inclusive [first,last]
 * match wins. cid != QWL_NO_CID selects by cid; the sentinel selects by code.
 * Experimental 0.1 / ABI 1 slice.
 */
#ifndef QUIREWISE_LAYOUT_LAYOUT_H
#define QUIREWISE_LAYOUT_LAYOUT_H

#include <stddef.h>
#include <stdint.h>

#if defined(_WIN32) && defined(QUIREWISE_LAYOUT_SHARED)
#if defined(QUIREWISE_LAYOUT_EXPORTS)
#define QWL_API __declspec(dllexport)
#else
#define QWL_API __declspec(dllimport)
#endif
#elif defined(__GNUC__) && defined(QUIREWISE_LAYOUT_SHARED)
#define QWL_API __attribute__((visibility("default")))
#else
#define QWL_API
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define QWL_VERSION_STRING "0.1.0"
#define QWL_ABI_VERSION 1u
#define QWL_NO_CID UINT32_C(0xFFFFFFFF)

typedef enum QwLayoutVerticalSource {
    QWL_VERTICAL_SOURCE_NONE = 0,
    QWL_VERTICAL_SOURCE_W2_ARRAY = 1,
    QWL_VERTICAL_SOURCE_DW2 = 2
} QwLayoutVerticalSource;

typedef struct QwLayoutVerticalEntry {
    uint32_t first; /* inclusive CID range */
    uint32_t last;
    double w1y;
    double v1x;
    double v1y;
} QwLayoutVerticalEntry;

typedef struct QwLayoutVerticalMetrics {
    int is_composite;         /* non-zero for a Type0/composite font */
    double dw2_v1y;           /* /DW2[0], caller normally supplies 880 */
    double dw2_w1y;           /* /DW2[1], caller normally supplies -1000 */
    const QwLayoutVerticalEntry *entries;
    size_t entry_count;
} QwLayoutVerticalMetrics;

typedef struct QwLayoutVerticalMetric {
    double w1y;
    double v1x;
    double v1y;
    int v1x_from_width;       /* 1 when v1x = width_1000 / 2 */
    QwLayoutVerticalSource source;
} QwLayoutVerticalMetric;

QWL_API uint32_t qwl_abi_version(void);
QWL_API const char *qwl_version_string(void);

/*
 * Resolves one glyph metric into caller-owned `out`. `out == NULL` is a
 * no-op. `metrics == NULL` yields built-in defaults (w1y=-1000, v1x=w0/2,
 * v1y=880, source NONE). `metrics` with is_composite==0 also yields source
 * NONE but uses its supplied dw2_w1y/dw2_v1y. `width_1000` is only consulted
 * when v1x is derived as width/2. `entries == NULL` with entry_count>0 is
 * treated as an empty table. No allocation, global state or retained pointer.
 */
QWL_API void qwl_vertical_resolve(const QwLayoutVerticalMetrics *metrics,
                                  uint32_t cid, uint32_t code,
                                  double width_1000,
                                  QwLayoutVerticalMetric *out);
QWL_API const char *qwl_vertical_source_name(QwLayoutVerticalSource source);

/* ---- Vertical glyph placement geometry ----------------------------------- */
typedef struct QwlMatrix { double a, b, c, d, e, f; } QwlMatrix;
typedef struct QwlPoint { double x, y; } QwlPoint;
typedef struct QwlVector { double dx, dy; } QwlVector;
typedef struct QwlQuad { QwlPoint corner[4]; } QwlQuad;
/* Row-vector affine helpers shared by all Layout geometry. concat applies
 * first then second: out = first*second. out may alias either input; NULL out
 * is a no-op. apply uses x'=a*x+c*y+e, y'=b*x+d*y+f; NULL matrix is identity. */
QWL_API void qwl_matrix_concat(const QwlMatrix *first, const QwlMatrix *second,
                               QwlMatrix *out);
QWL_API QwlPoint qwl_matrix_apply(const QwlMatrix *matrix, double x, double y);
typedef enum QwlDirection {
    QWL_DIRECTION_TTB = 3,
    QWL_DIRECTION_BTT = 4
} QwlDirection;
typedef struct QwlVerticalState {
    QwlMatrix ctm;             /* current transformation matrix */
    QwlMatrix text_matrix;     /* Tm */
    double font_size;          /* Tfs */
    double char_spacing;       /* Tc */
    double word_spacing;       /* Tw */
    double horizontal_scale;   /* Th percent, 100 = 1.0 */
    double rise;               /* Ts */
} QwlVerticalState;
typedef struct QwlTextPlacement {
    QwlMatrix matrix;          /* em-normalized glyph space -> page */
    QwlPoint origin;           /* glyph outline origin / matrix translation */
    QwlVector baseline;        /* unit text-space down axis in page space */
    QwlVector advance;         /* pen displacement in page space */
    QwlVector up;              /* selection-cell cross vector */
    QwlQuad selection_quad;
    double advance_text;       /* ty in unscaled text space */
    double advance_em;         /* ty / Tfs, or 0 for near-zero Tfs */
    double width_1000;         /* effective horizontal w0 */
} QwlTextPlacement;
typedef struct QwlVerticalPlacement {
    QwlTextPlacement placement;
    QwlPoint vertical_origin;   /* pen on vertical baseline */
    QwlPoint horizontal_origin; /* outline origin == placement.origin */
    double w0_1000;
    double w1y_1000;
    double v1x_1000;
    double v1y_1000;
    QwlDirection direction;
} QwlVerticalPlacement;

/*
 * Computes vertical-writing outline placement from state and resolved metric.
 * advance ty = (w1y/1000)*Tfs + Tc + (is_word_space ? Tw : 0). The glyph
 * matrix is [Tfs*Th/100, Tfs] * Tm * CTM with rise translation; its
 * translation is the horizontal outline origin H = P - L*(v/1000), where
 * P is the vertical pen. Baseline follows -(Tm*CTM)*(0,1), falling back to
 * the CTM axis then (0,-1). Positive ty selects BTT else TTB. Selection cell
 * is centered on P with width max(|w0|,1000 when nonpositive) and the pen
 * advance. `out==NULL` no-op; NULL state or metric yields defaults (identity
 * matrix, origin zero, baseline/down (0,-1), TTB, all other fields zero).
 * Does not mutate state or advance a pen. Pure C11 arithmetic, no allocation.
 */
QWL_API void qwl_vertical_place(const QwlVerticalState *state,
                                double w0_1000, int is_word_space,
                                const QwLayoutVerticalMetric *metric,
                                QwlVerticalPlacement *out);
/*
 * Places `count` vertical glyphs sequentially into caller-owned `out`.
 * `widths_1000` and optional `is_word_space` are indexed per glyph;
 * `metrics`, when non-NULL, is an aligned array of count resolved metrics
 * (NULL metrics selects built-in defaults). After each placement the local
 * text matrix is translated by (0, placement.advance_text). Returns count,
 * optionally writes final_state, and treats count0 as a valid state copy.
 * NULL initial, or count>0 with NULL widths/out, returns0 without writing.
 * No allocation, wrapping, columns or page layout, and no retained pointers.
 */
QWL_API size_t qwl_vertical_place_run(const QwlVerticalState *initial,
                                      const double *widths_1000,
                                      const unsigned char *is_word_space,
                                      const QwLayoutVerticalMetric *metrics,
                                      size_t count,
                                      QwlVerticalState *final_state,
                                      QwlVerticalPlacement *out);

/* ---- Horizontal text advance and glyph placement ------------------------- */
typedef struct QwlHorizontalState {
    QwlMatrix ctm;
    QwlMatrix text_matrix;
    double font_size;
    double char_spacing;
    double word_spacing;
    double horizontal_scale; /* Th percent, 100 = 1.0 */
    double rise;
} QwlHorizontalState;

/* tx = ((w0/1000)*Tfs + Tc + (is_word_space ? Tw : 0)) * (Th/100).
 * If w0==0 and Tc==0 and either not word space or Tw==0, returns +0. */
QWL_API double qwl_text_advance_horizontal(double width_1000,
                                           int is_word_space, double font_size,
                                           double char_spacing,
                                           double word_spacing,
                                           double horizontal_scale);
/* TJ numeric adjustment: -(number/1000)*Tfs*(Th/100). */
QWL_API double qwl_text_tj_adjust_horizontal(double number, double font_size,
                                             double horizontal_scale);
/*
 * Horizontal glyph placement from Tm, CTM and a precomputed advance_text:
 * combined=Tm*CTM; glyph matrix=[Tfs*Th/100,Tfs]*combined with rise;
 * origin=combined*(0,rise); page advance=combined*(advance_text,0).
 * Baseline is unit combined x-axis, falling back to unit CTM x-axis then
 * (1,0). Up is glyph matrix (c,d). Selection quad starts at origin then
 * +advance,+advance+up,+up. advance_em=advance_text/(Tfs*Th/100) when that
 * scale is outside [-1e-12,1e-12], else0. width_1000 is copied verbatim.
 * out NULL no-op; tm/ctm NULL writes zeroed defaults baseline(1,0), matrix
 * identity. Pure arithmetic, no mutation/allocation/state.
 */
QWL_API void qwl_horizontal_place_parts(const QwlMatrix *tm,
                                        const QwlMatrix *ctm,
                                        double font_size,
                                        double horizontal_scale, double rise,
                                        double advance_text,
                                        double width_1000,
                                        QwlTextPlacement *out);
/* Computes inherited horizontal tx and placement from state. state/out NULL
 * is a no-op without writing. */
QWL_API void qwl_horizontal_place(const QwlHorizontalState *state,
                                  double width_1000, int is_word_space,
                                  QwlTextPlacement *out);
/*
 * Places a horizontal run of `count` glyphs in sequence into caller-owned
 * `out[0..count-1]`. The local copy of `initial` is used for the first
 * glyph, and after each non-NULL `out[i]` its text matrix is translated by
 * that placement's advance_text (the pen movement). `is_word_space == NULL`
 * means no word-space glyphs; otherwise nonzero entries select Tw. If
 * initial/widths is NULL with count>0, or out is NULL with count>0, returns0
 * without writing. Otherwise places exactly count glyphs, writes the final
 * state to `final_state` when non-NULL, and returns count. `widths` must not
 * overlap `out`; no allocation or retained pointers. Does not wrap lines.
 */
QWL_API size_t qwl_horizontal_place_run(const QwlHorizontalState *initial,
                                        const double *widths_1000,
                                        const unsigned char *is_word_space,
                                        size_t count,
                                        QwlHorizontalState *final_state,
                                        QwlTextPlacement *out);
/* Extracted greedy word-fit predicate from the PDF writer paragraph path.
 * advance = line_has_text ? space_width : 0. Returns nonzero exactly when a
 * nonempty line with cursor_x cannot fit advance+word_width up to right
 * (strict >; equality fits). Pure arithmetic, no mutation/allocation. */
QWL_API int qwl_wrap_word_breaks_line(double cursor_x, double right,
                                      double word_width, double space_width,
                                      int line_has_text);
typedef struct QwlWrapWordPosition {
    int breaks_line;
    double advance_before; /* leading word gap consumed on the old line */
    double word_x;         /* emit origin after optional line reset */
    double next_x;         /* cursor_x after emitting the word */
} QwlWrapWordPosition;
/* Full pure word-fit placement decision from the same writer loop. NULL out
 * is a no-op. On a break, word_x=line_start_x, advance_before=0 and next_x
 * adds word_width from line_start_x. Otherwise the cursor consumes the
 * applicable leading gap first and next_x adds word_width from word_x. */
QWL_API void qwl_wrap_fit_word(double cursor_x, double line_start_x,
                               double right, double word_width,
                               double space_width, int line_has_text,
                               QwlWrapWordPosition *out);

/* ---- Independent measured-item line boxes and page slicing --------------- */
#define QWL_WRAP_WORD 0
#define QWL_WRAP_HARD_BREAK 1
#define QWL_WRAP_SPACE 2
#define QWL_WRAP_CONTINUATION 3
#define QWL_LINE_COUNT_INVALID ((size_t)-1)

/* A caller-measured word advance (double, finite, >=0) or a forced break
 * marker. width is ignored for HARD_BREAK and SPACE items. A QWL_WRAP_SPACE
 * item is an explicit space: after at least one word on the line it advances
 * the cursor by space_width, is never counted in word_count and never causes
 * a wrap, even when that advance crosses `right` (the following word's fit
 * test still sees the advanced cursor). Spaces before the first word of a
 * line (start of input, after a soft or hard wrap) are ignored. A
 * QWL_WRAP_CONTINUATION item is a measured piece continuing the previous
 * word/group on the same line: it adds no space_width gap before itself,
 * may wrap to the start of the next line as a break opportunity, and is
 * counted in word_count only when it is the first item of a line. It is
 * intended for caller-chosen break opportunities inside one measured run
 * (for example UAX #14 segmentation); this module does not inspect text. No
 * shaping, hyphenation or glyph data is inspected here. */
typedef struct QwlWrapItem {
    double width;
    int kind; /* QWL_WRAP_WORD, HARD_BREAK, SPACE or CONTINUATION */
} QwlWrapItem;

typedef enum QwlLineEnd {
    QWL_LINE_END_INPUT = 0, /* final line ended by exhausting items */
    QWL_LINE_END_SOFT = 1,  /* greedy wrap before the next word */
    QWL_LINE_END_HARD = 2   /* terminated by a consumed HARD_BREAK item */
} QwlLineEnd;

/*
 * One line box. first_item/item_count describe the consumed source span
 * (including a terminating hard-break marker; a soft-wrapped line excludes
 * the next item). word_count counts word groups: QWL_WRAP_WORD items, plus a
 * QWL_WRAP_CONTINUATION only when it begins a line; continuation pieces
 * after the first item do not add a word group. Thus a hard break on an
 * empty line yields word_count=0. x is the line's left start (always
 * params.left) and width includes words, continuations and inter-word
 * spaces, excluding trailing space. Words/pieces are never internally split:
 * a single item wider than the available extent starts at left and may
 * overflow right.
 */
typedef struct QwlLineBox {
    size_t first_item;
    size_t item_count;
    size_t word_count;
    double x;
    double width;
    QwlLineEnd end;
} QwlLineBox;

/*
 * Greedily builds measured-item line boxes using the same strict word-fit
 * rule as qwl_wrap_fit_word. left/right/space_width must be finite,
 * right>=left and space_width>=0; every item kind must be valid (WORD,
 * HARD_BREAK, SPACE or CONTINUATION) and every WORD/CONTINUATION width finite
 * and non-negative. Invalid input (including nonempty items
 * with items==NULL) returns QWL_LINE_COUNT_INVALID without writing output.
 * Empty input returns 0. out==NULL is a count query; otherwise up to
 * capacity lines are written while the total line count is returned. Lines
 * are emitted for hard breaks even when empty, so consecutive/leading/trailing
 * hard breaks preserve blank lines. Does not allocate or retain pointers.
 */
QWL_API size_t qwl_wrap_measured_lines(const QwlWrapItem *items, size_t count,
                                       double left, double right,
                                       double space_width, QwlLineBox *out,
                                       size_t capacity);

/* A half-open range of consecutive line indices placed on one page. */
typedef struct QwlPageSlice {
    size_t first_line;
    size_t line_count;
} QwlPageSlice;

/*
 * Slices line_count uniform lines into pages holding at most
 * floor(page_height / line_height + 1e-9) whole lines. Both heights must be
 * finite and positive, and at least one line must fit; otherwise returns
 * QWL_LINE_COUNT_INVALID without writing. line_count==0 returns 0. out==NULL
 * queries the page count; otherwise up to capacity page slices are written
 * while the total is returned. This is fixed-leading page slicing only: no
 * widow/orphan control, keep-with-next, columns or paragraph-specific metrics.
 */
QWL_API size_t qwl_paginate_lines(size_t line_count, double page_height,
                                  double line_height, QwlPageSlice *out,
                                  size_t capacity);
/*
 * Same fixed-leading page slicing when the first (current) page has only
 * `first_page_lines` whole lines left, e.g. below a heading or an obstacle;
 * later pages hold floor(page_height / line_height + 1e-9) lines as above.
 * first_page_lines is clamped to one full page. A zero first_page_lines
 * means the first page takes no line and no zero-length slice is emitted;
 * full pages start at line 0. Both heights must be finite and positive and
 * at least one line must fit a full page, otherwise returns
 * QWL_LINE_COUNT_INVALID without writing. line_count==0 returns 0. With
 * out!=NULL up to capacity slices are written and the total is returned;
 * out==NULL queries the count. No widow/orphan, keep-with-next or paragraph
 * metrics; this is only the leading-capacity variant of qwl_paginate_lines.
 */
QWL_API size_t qwl_paginate_lines_from(size_t line_count,
                                       size_t first_page_lines,
                                       double page_height, double line_height,
                                       QwlPageSlice *out, size_t capacity);

/* ---- Uniform multi-column page flow -------------------------------------- */
typedef enum QwlLineAlignment {
    QWL_LINE_ALIGN_START = 0,
    QWL_LINE_ALIGN_CENTER = 1,
    QWL_LINE_ALIGN_END = 2,
    QWL_LINE_ALIGN_JUSTIFY = 3 /* paragraph composer only */
} QwlLineAlignment;

/*
 * Uniform flow grid in caller-chosen layout coordinates (y increases with the
 * flow direction). column_width/leading/column_height must be finite and >0;
 * left/top must be finite, column_gap finite and >=0, column_count>0, and at
 * least one whole line must fit in column_height. `alignment` is a
 * QwlLineAlignment value. Lines are filled top-to-bottom in each column, then
 * left-to-right across column_count columns, then onto the next page.
 */
typedef struct QwlFlowGrid {
    double left;
    double top;
    double column_width;
    double column_gap;
    size_t column_count;
    double leading;
    double column_height;
    int alignment;
} QwlFlowGrid;

/* Zero-based page/column/row indices and the aligned x/y origin of the line.
 * y is top + row*leading and x starts at the column's left plus the alignment
 * offset (START: 0, CENTER: (column_width-width)/2, END:
 * column_width-width). Widths wider than a column are not clamped and may
 * overflow their column, especially with CENTER/END. */
typedef struct QwlFlowLine {
    size_t line_index;
    size_t page_index;
    size_t column_index;
    size_t row_index;
    double x;
    double y;
} QwlFlowLine;

/*
 * Places line widths into a uniform multi-column page flow. Requires lines
 * non-NULL when line_count>0 with each width finite/non-negative, and grid
 * non-NULL with valid metrics/alignment; invalid input returns
 * QWL_LINE_COUNT_INVALID without writing. Zero lines yields zero placements.
 * out==NULL queries the count; otherwise up to capacity placements are
 * written while the total is returned. No allocation, widow/orphan control,
 * variable-height balancing or block flow-around.
 */
QWL_API size_t qwl_flow_lines(const QwlLineBox *lines, size_t line_count,
                              const QwlFlowGrid *grid, QwlFlowLine *out,
                              size_t capacity);

/*
 * Like qwl_flow_lines, but balances the last page's remaining lines across
 * columns: earlier pages keep the ordinary column-major fill, while lines on
 * the final page are spread over `balanced_columns` columns with
 * ceil(remaining / balanced_columns) lines in each used column (the last
 * used column may be shorter). balanced_columns==0 or > grid->column_count
 * selects every column. balanced_columns==1, a remainder of zero, or a
 * balanced split whose per-column count would exceed column_height falls
 * back to the ordinary fill for the last page. Alignment, top/y, validation,
 * the out==NULL count query and the return value are identical to
 * qwl_flow_lines. Adds no allocation, widow/orphan control, variable-height
 * balancing or block flow-around.
 */
QWL_API size_t qwl_flow_lines_balanced(const QwlLineBox *lines,
                                       size_t line_count,
                                       const QwlFlowGrid *grid,
                                       size_t balanced_columns,
                                       QwlFlowLine *out, size_t capacity);

/*
 * A full-column obstacle rectangle in grid coordinates (same y as
 * QwlFlowLine.y). Only obstacles on the same page_index and column_index as
 * the candidate line matter; a line whose leading band [y, y+leading)
 * overlaps any obstacle of that page/column is not placed there and the
 * cursor skips to the first row at or below obstacle.bottom. Obstacles span
 * the whole column width: narrower lines wrapping beside an obstacle are not
 * modelled. bottom==top is an empty obstacle (ignored); bottom<top, a
 * column_index outside the grid, non-finite values or a NULL obstacle array
 * with obstacle_count>0 are invalid.
 */
typedef struct QwlFlowObstacle {
    size_t page_index;
    size_t column_index;
    double top;
    double bottom;
} QwlFlowObstacle;

/*
 * Places lines like qwl_flow_lines, but avoids QwlFlowObstacle rectangles:
 * a line band [top + row*leading, top + (row+1)*leading) overlapping an
 * obstacle of its page and column skips forward to ceil((bottom - top) /
 * leading) rows, or to the next column/page when that exhausts the column.
 * Rows hidden by an obstacle are not reused by later lines, so following
 * lines shift forward compared with qwl_flow_lines. Validation is the
 * qwl_flow_lines validation plus the obstacle rules above; line widths,
 * alignment offsets, y placement, the out==NULL count query and the return
 * value (line_count) are the same. Does not allocate, balance columns,
 * shrink line widths beside an obstacle or model variable-height obstacles.
 */
QWL_API size_t qwl_flow_lines_with_obstacles(
    const QwlLineBox *lines, size_t line_count, const QwlFlowGrid *grid,
    const QwlFlowObstacle *obstacles, size_t obstacle_count, QwlFlowLine *out,
    size_t capacity);

/*
 * Obstacle-aware flow that also balances the last page: lines that the
 * sequential obstacle flow would leave on its final page are regrouped into
 * `balanced_columns` contiguous chunks of ceil(remaining / balanced_columns)
 * lines, one chunk per column starting at the top of that column on the same
 * final page. Each chunk skips that page/column's obstacles exactly like the
 * sequential flow (rows hidden by an obstacle are lost). balanced_columns==0
 * or > grid->column_count selects every column; balanced_columns==1 falls
 * back. Earlier pages are placed identically to
 * qwl_flow_lines_with_obstacles. If any chunk is pushed past its column by
 * an obstacle, or a chunk would need more than the column's row count, the
 * WHOLE result falls back to the ordinary obstacle flow (all-or-nothing, no
 * partial balancing). With no obstacles the placements equal
 * qwl_flow_lines_balanced for the same inputs, including its fallback cases.
 * Validation, the out==NULL count query (returns line_count), the
 * capacity-limited prefix write and the return value (line_count) are the
 * same as qwl_flow_lines_with_obstacles. No allocation.
 */
QWL_API size_t qwl_flow_lines_with_obstacles_balanced(
    const QwlLineBox *lines, size_t line_count, const QwlFlowGrid *grid,
    const QwlFlowObstacle *obstacles, size_t obstacle_count,
    size_t balanced_columns, QwlFlowLine *out, size_t capacity);

/* ---- Styled measured paragraph composition --------------------------------- */
/*
 * Paragraph metrics in caller coordinates. left/right/space_width and
 * first_line_indent must be finite, right>=left, space_width>=0, and
 * left+first_line_indent must be finite and <=right. leading must be finite
 * and >0. The first line starts at left+first_line_indent; all continuation
 * lines (after soft wrap or a hard-break marker) start at left.
 */
typedef struct QwlParagraphStyle {
    double left;
    double right;
    double first_line_indent;
    double space_width;
    double leading;
} QwlParagraphStyle;

/*
 * A composed paragraph line: the measured line box (box.x is its indented
 * segment left), horizontally aligned x origin and y=top+line_index*leading.
 */
typedef struct QwlParagraphLine {
    QwlLineBox box;
    double x;
    double y;
    double extra_word_space; /* added to each inter-word gap on justified lines */
    int justified;           /* 1 when extra_word_space is active, else 0 */
} QwlParagraphLine;

/*
 * Composes one caller-measured paragraph: first-line indentation, greedy
 * word wrap on both the indented first line and unindented continuation
 * lines, hard breaks/blank lines, horizontal START/CENTER/END alignment
 * inside each line's available [segment_left,right] extent, and uniform top
 * positions. START/CENTER/END move the whole line; JUSTIFY keeps x at the
 * segment left and distributes positive free space equally across gaps of
 * SOFT-wrapped lines with >1 word group (extra_word_space), leaving final
 * INPUT and forced HARD-break lines and single-group lines unexpanded.
 * CONTINUATION items are accepted and never create a word group or an
 * inter-word gap (they may be the first item of a wrapped line, which counts
 * as the line's one group); SPACE items are also never counted as groups.
 * style/alignment/
 * top/items are fully validated before writing; invalid input returns
 * QWL_LINE_COUNT_INVALID. line_count==0 yields zero lines (items may be NULL)
 * after style/alignment validation. out==NULL queries the count; otherwise at
 * most capacity lines are written and total is returned. No allocation,
 * compression, hyphenation, widow/orphan control, spacing-before/after or
 * writer integration.
 */
QWL_API size_t qwl_layout_paragraph(const QwlWrapItem *items, size_t item_count,
                                    const QwlParagraphStyle *style,
                                    int alignment, double top,
                                    QwlParagraphLine *out, size_t capacity);

/* ---- Multi-paragraph document flow in a uniform column grid -------------- */
typedef struct QwlParagraphBlock {
    const QwlWrapItem *items;
    size_t item_count;
    double first_line_indent; /* relative to column left; <=column_width */
    int alignment;            /* START/CENTER/END/JUSTIFY within column */
    size_t space_before_rows; /* blank grid rows before a non-empty block */
    size_t space_after_rows;  /* blank grid rows after a non-empty block */
    int keep_together;        /* 1: move whole block if it fits one column */
    int keep_with_next;       /* 1: try to keep following non-empty block together */
    size_t orphan_lines;      /* min lines left at column bottom before a break; 0=off */
    size_t widow_lines;       /* min lines carried to column top after a break; 0=off */
} QwlParagraphBlock;

typedef struct QwlDocumentGrid {
    double left;
    double top;
    double column_width;
    double column_gap;
    size_t column_count;
    double leading;
    double column_height;
    double space_width;
    int collapse_spacing; /* 0: additive rows, applied even at column top;
                             1: adjacent after/before collapse to their max
                                and leading spacing at a column top is dropped */
} QwlDocumentGrid;

typedef struct QwlFlowParagraphLine {
    size_t paragraph_index;
    size_t paragraph_line_index;
    QwlLineBox box;        /* column-local indented box */
    double x;              /* absolute grid x including column and alignment */
    double y;              /* top + row*leading */
    double extra_word_space;
    int justified;
    size_t page_index;
    size_t column_index;
    size_t row_index;
} QwlFlowParagraphLine;

/*
 * Composes every measured paragraph block independently (style.left=0,
 * right=column_width, leading=grid.leading, space_width=grid.space_width)
 * and flows their lines continuously: rows top-to-bottom in a column, columns
 * left-to-right, then next page. Paragraph boundaries do not add vertical
 * spacing except explicit space_before_rows/space_after_rows around non-empty
 * blocks (consumed as blank grid rows even at a column top, so they can move
 * the following line into the next column/page); empty item blocks consume no
 * lines or spacing. A non-empty block with keep_together==1 whose line count
 * fits one column but not the current column remainder moves to the next
 * column/page before emitting any of its lines; blocks taller than one column
 * flow normally. keep_with_next==1 extends that keep-together decision through
 * every following non-empty block in a consecutive keep_with_next chain
 * (including inter-block spacing): if the whole chain fits a column but not
 * the current remainder, the current block moves to the next column/page;
 * chains taller than a column flow normally. Chains stop at an empty block or
 * a block with keep_with_next==0. For a paragraph taller than the current
 * column remainder, orphan_lines/widow_lines bound how many of its lines may
 * remain at the bottom and must continue at the top of the next column: the
 * composer chooses the largest break that keeps at least orphan_lines at the
 * bottom (when nonzero) and widow_lines at the top (when nonzero), or moves
 * the paragraph to a fresh column first when no valid positive break exists.
 * Constraints that are impossible even in a fresh column fall back to the
 * normal greedy fill. Other keep values are invalid. JUSTIFY follows the paragraph
 * rule and reports extra_word_space/justified. All grid metrics/blocks/items
 * are validated before writing; invalid input returns QWL_LINE_COUNT_INVALID.
 * collapse_spacing==0 keeps additive spacing: after and before rows both
 * apply even at a column top. collapse_spacing==1 (other values are invalid)
 * collapses spacing between adjacent non-empty blocks to
 * max(previous space_after_rows, next space_before_rows), drops any leading
 * spacing when the flow is at a column top (including the first block), and
 * drops trailing space after the last non-empty block; keep_with_next chain
 * measurement uses the same collapsed inter-block gaps. Empty blocks remain
 * fully ignored and do not consume or reset pending spacing; trailing spacing
 * never adds output lines and total line counts are unchanged.
 * Empty blocks return zero lines; out==NULL queries total lines and otherwise
 * at most capacity lines are written while the total is returned. No
 * allocation, block
 * flow-around or variable-height balancing.
 */
QWL_API size_t qwl_flow_paragraphs(const QwlParagraphBlock *blocks,
                                   size_t block_count,
                                   const QwlDocumentGrid *grid,
                                   QwlFlowParagraphLine *out, size_t capacity);

/* Vertical pen displacement (no Th factor):
 * ty = (w1y/1000)*Tfs + Tc + (is_word_space ? Tw : 0), or +0 when w1y/Tc
 * and applicable Tw are all zero. Vertical TJ adjustment is
 * -(number/1000)*Tfs. Shared by vertical placement and PDF adapters. */
QWL_API double qwl_text_advance_vertical(double w1y_1000, int is_word_space,
                                         double font_size, double char_spacing,
                                         double word_spacing);
QWL_API double qwl_text_tj_adjust_vertical(double number, double font_size);

/* Pre-multiplies a text-space translation: updates matrix->e/f exactly as
 * e += tx*a + ty*c; f += tx*b + ty*d. NULL is a no-op; other fields are not
 * changed. Does not allocate or validate finite values. */
QWL_API void qwl_text_translate_matrix(QwlMatrix *text_matrix,
                                       double tx, double ty);
/* Completes a line transition: pre-multiplies line_matrix by (0,-leading),
 * then copies the resulting matrix to text_matrix. Both pointers must be
 * non-NULL; otherwise no write occurs. Pure caller-owned state update. */
QWL_API void qwl_text_next_line_matrix(QwlMatrix *line_matrix,
                                       QwlMatrix *text_matrix, double leading);

#ifdef __cplusplus
}
#endif
#endif /* QUIREWISE_LAYOUT_LAYOUT_H */
