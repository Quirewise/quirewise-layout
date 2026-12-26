# API contract

Header `quirewise/layout/layout.h`, target `Quirewise::Layout`, version 0.1.0,
ABI 1. Pure C11 + libm, no external packages, allocator/global/retained pointer.

## Vertical-writing metrics

`QwLayoutVerticalEntry {first,last,w1y,v1x,v1y}` is one `/W2` range in
1/1000 em. `first..last` is inclusive; entries are caller-owned and scanned
in table order so the first match wins, including overlapping ranges.
`w1y` is the vertical pen displacement; `(v1x,v1y)` is the vertical-origin
position vector. No PDF dictionary parsing, validation of value ranges,
sorting, merging or allocation is performed here.

`QwLayoutVerticalMetrics {is_composite,dw2_v1y,dw2_w1y,entries,entry_count}`
supplies the resolved defaults/table. `qwl_vertical_resolve(metrics,cid,code,
width_1000,&out)` writes `QwLayoutVerticalMetric {w1y,v1x,v1y,
v1x_from_width,source}`:

- `metrics==NULL`: built-in defaults `w1y=-1000`, `v1x=width_1000/2`,
  `v1y=880`, `v1x_from_width=1`, `source=NONE`.
- Non-composite (`is_composite==0`): `source=NONE`, `v1x` still derived as
  half width, but `w1y`/`v1y` come from supplied `dw2_w1y`/`dw2_v1y`.
  If those fields are not initialized by the caller, behavior is caller
  undefined input; use 880/-1000 for standard defaults.
- Composite without a matching range: `source=DW2`, supplied `dw2_w1y` and
  `dw2_v1y`, derived `v1x=width_1000/2`, `v1x_from_width=1`.
- Composite matching range: entry values verbatim, `v1x_from_width=0`,
  `source=W2_ARRAY`.

Range selection: if `cid != QWL_NO_CID` (UINT32_MAX), only `cid` is used as
the key. If `cid==QWL_NO_CID`, raw `code` is used (for Identity-V style
lookups). There is no fallback from a nonmatching explicit cid to code.
`entries==NULL` is treated as an empty table even if count is nonzero.
`out==NULL` is a no-op. `width_1000` is only used for derived `v1x`.

`QwlLayoutVerticalSource` string names are `"none"`, `"w2_array"` and
`"dw2"`; unknown numeric source names return `"none"`.

## Scope

This is the inherited glyph vertical-metric lookup only. Parsing `/W2` and
`/DW2` from PDF CIDFont objects remains in the PDF package; the metric lookup itself handles neither glyph substitution nor shaping.
See the horizontal placement and paragraph flow sections below for line and page layout. The PDF package has optional Layout wiring for
metric lookup and vertical placement; SDK callers reach it through PDF.

## Vertical glyph placement

Independent geometry types: `QwlMatrix {a,b,c,d,e,f}`, `QwlPoint {x,y}`,
`QwlVector {dx,dy}`, `QwlQuad {corner[4]}`, and `QwlDirection`
(`TTB=3`, `BTT=4`). `QwlVerticalState` holds `ctm`, `text_matrix` (Tm),
`font_size` (Tfs), `char_spacing` (Tc), `word_spacing` (Tw),
`horizontal_scale` (Th percent, 100=1.0) and `rise` (Ts). No PDF state,
font pointer or graphics stack is referenced.

`qwl_vertical_place(state,w0_1000,is_word_space,metric,&out)` computes:

- `combined = Tm × CTM`; glyph matrix `L = [Tfs*Th/100, 0, 0, Tfs] ×
  combined`, then translation at horizontal origin
  `H = P - L*(v/1000)` where `P = combined*(0,rise)` is the vertical pen.
- `out.placement.matrix` includes H in `(e,f)`; `placement.origin` equals H;
  `horizontal_origin=H`, `vertical_origin=P`.
- Vertical advance `ty = (w1y/1000)*Tfs + Tc + Tw` when `is_word_space`
  (else no Tw); zero shortcut when all terms zero. Page advance is
  `ty * combined*(0,1)`. `advance_text=ty`; `advance_em=ty/Tfs` when
  `|Tfs|>1e-12`, otherwise 0. No horizontal-scaling factor on ty.
- Baseline is normalized `-(Tm×CTM)*(0,1)`; if length <=1e-12 falls back to
  `-CTM*(0,1)`, then `(0,-1)`. `direction=BTT` iff `ty>0`, else `TTB`.
- Selection cell: effective width is `|w0_1000|`, or 1000 when nonpositive
  (including NaN); cross vector is `L_linear*(cell_w/1000,0)`, stored in
  `placement.up`. Quad corners: `P-cross/2`, `+advance`, `+cross`, then
  `corner0+cross`. Width/input metric values copied into result fields.

`state==NULL` or `metric==NULL` produces defaults: identity matrix, zero
origin/vector fields, baseline `(0,-1)`, TTB direction. `out==NULL` is a
no-op. `is_word_space` truthy includes Tw. The function never mutates inputs
or advances state. `w0_1000` is stored in `w0_1000` and `placement.width_1000`.
Out-of-range/non-finite inputs follow plain IEEE/double math (no validation),
and the selection fallback uses `!(cell_w > 0.0)` inherited behavior.

Not included: horizontal placement, ink bounds, glyph selection/rotation/
substitution, punctuation synthesis, advancing text state, line breaking,
columns/blocks, reading order or pagination.
# Horizontal text geometry

`qwl_wrap_word_breaks_line(cursor_x,right,word_width,space_width,line_has_text)`
is the pure greedy word-fit predicate inherited from the PDF writer
paragraph loop. Advance before the word is `space_width` only when
`line_has_text` is nonzero, otherwise zero. It returns nonzero exactly when
`line_has_text && cursor_x + advance + word_width > right`; equality fits on
the current line. No measurement, mutation, allocation or pagination; the
writer retains font measurement, spacing emission, line height and page
breaks. PDF Layout-on routes the fit decision through this helper.

`qwl_wrap_fit_word(cursor_x,line_start_x,right,word_width,space_width,
line_has_text,&result)` fills `QwlWrapWordPosition` for the whole pure fit
step. On a break, `advance_before=0`, `word_x=line_start_x` and `next_x` adds
the word width there. Otherwise `word_x` consumes a positive leading gap
when the line already has text and `next_x=word_x+word_width`. NULL result is
a no-op. PDF Layout-on uses this fuller result for placement; glyph
measurement, line height/page breaks, space emission, indentation and actual
drawing remain writer-owned. This is still not a line-list or pagination API.

`qwl_vertical_place_run(initial,widths_1000,is_word_space,metrics,count,final_state,out)`
sequentially calls vertical placement for `count` glyphs. Widths and optional
nonzero word flags are indexed per glyph; `metrics` is NULL for defaults or an
aligned array of count resolved metric entries. After each placement the local
text matrix is pre-translated by `(0,placement.advance_text)`, matching the
vertical pen advance. It returns count and optionally writes the final state.
NULL initial, or count>0 with NULL widths/out, returns zero without writing;
zero count is valid and copies initial to final_state when requested. No
allocation, wrapping, column or page layout, and no retained pointers.

`qwl_horizontal_place_run(initial,widths_1000,is_word_space,count,final_state,out)`
places `count` horizontal glyphs into caller-owned `out[0..count-1]`. It starts
from a local copy of `initial`, and after each placement translates the local
text matrix by that placement's `advance_text` (the pen movement). Nonzero
`is_word_space[i]` selects word spacing; NULL flags means none. It returns
`count` and optionally writes the final state. If `initial` is NULL, or
`count>0` with NULL widths or out, it returns zero without writing; count zero
is valid and copies initial to final_state when requested. It does not wrap
lines, allocate, or retain pointers; widths must not overlap out.

`qwl_matrix_concat(first,second,out)` computes row-vector composition
`out=first*second` (applies first then second: `a=a1*a2+b1*c2`, etc.), with
`out` allowed to alias either input; NULL argument is no-op.
`qwl_matrix_apply(matrix,x,y)` returns `(a*x+c*y+e, b*x+d*y+f)`; NULL matrix
is identity. Horizontal and vertical placement share these public helpers.

`qwl_text_next_line_matrix(line_matrix,text_matrix,leading)` pre-multiplies
the line matrix by `(0,-leading)` through `qwl_text_translate_matrix`, then
copies the resulting line matrix to text_matrix. Either pointer NULL is a
no-op. PDF Layout-on `next_line` uses this for both matrix updates.

`qwl_text_translate_matrix(matrix,tx,ty)` pre-multiplies a text-space
translation by updating only `e += tx*a+ty*c`, `f += tx*b+ty*d`; NULL no-op.
PDF Layout-on translation (advance, vertical advance, next-line matrix) uses
this helper while keeping line-matrix/text-matrix synchronization in PDF.

`qwl_text_advance_vertical(w1y_1000,is_word_space,font_size,char_spacing,word_spacing)`
is the vertical scalar `(w1y/1000)*Tfs+Tc+(word?Tw:0)` (no Th), with early
+0 when all applicable terms are zero. `qwl_text_tj_adjust_vertical(number,font_size)`
is `-(number/1000)*Tfs`. `qwl_vertical_place` uses the former; PDF Layout-on
paths route both vertical scalar helpers to Layout.

`QwlHorizontalState` carries ctm/text_matrix/font_size/char_spacing/
word_spacing/horizontal_scale/rise. `qwl_text_advance_horizontal` returns
`((width_1000/1000)*Tfs+Tc+(word?Tw:0))*(Th/100)`, with the inherited early
+0 when width/Tc and applicable Tw are all zero. `qwl_text_tj_adjust_horizontal`
returns `-(number/1000)*Tfs*(Th/100)`.

`qwl_horizontal_place_parts(tm,ctm,...,advance_text,width_1000,out)` computes
Tm*CTM, glyph matrix `[Tfs*Th/100,Tfs]*combined` with rise, origin at
`combined*(0,rise)`, page advance `combined*(advance_text,0)`, unit baseline
from combined x-axis then CTM x-axis then (1,0), up=(matrix.c,matrix.d), and
quad origin/+advance/+advance+up/+up. `advance_em=advance_text/(Tfs*Th/100)`
outside ±1e-12 scale else0. `out==NULL` no-op; NULL tm/ctm gives zeroed
defaults identity matrix/baseline(1,0). `qwl_horizontal_place` computes tx
from state then calls parts; NULL state/out no-op. No allocation/mutation.
This is glyph geometry only, not actual line/column/block or pagination.

## Measured-item line boxes and page slices (independent engine slice)

`QwlWrapItem` is either `QWL_WRAP_WORD` with a caller-measured finite width
(>=0) or `QWL_WRAP_HARD_BREAK` (width ignored). `qwl_wrap_measured_lines(items,
count,left,right,space_width,out,capacity)` greedily wraps using the same
strict fit rule as `qwl_wrap_fit_word`: equality fits, soft wrap occurs before
the next word, spaces precede words on nonempty lines only. It validates all
inputs before writing; invalid metrics/items or nonempty NULL items return
`QWL_LINE_COUNT_INVALID` (`(size_t)-1`). Empty input yields 0 lines. `out==NULL`
is a count query; otherwise at most `capacity` boxes are written and the total
line count is returned.

Each `QwlLineBox` records `first_item`/`item_count` (consumed source span,
including a terminating hard break; soft-wrapped line excludes the next word),
`word_count`, `x` (always left), spaces-inclusive `width`, and `end`
(`QWL_LINE_END_INPUT`, `_SOFT` or `_HARD`). Hard-break markers emit lines even
when empty, so leading, consecutive and trailing breaks preserve blank lines.
Oversized words are placed whole starting at left and may overflow right; no
hyphenation or word splitting occurs.

`QwlPageSlice {first_line,line_count}` and `qwl_paginate_lines(line_count,
page_height,line_height,out,capacity)` group uniform lines into pages holding
`floor(page_height/line_height + 1e-9)` whole lines. Both heights must be
finite/positive and at least one line must fit, else
`QWL_LINE_COUNT_INVALID`; zero lines yield zero pages. NULL out or small
capacity follows the same total-count/prefix-write contract. This is fixed
leading page slicing only: no widow/orphan control, keep-with-next, multiple
columns or block flow-around in this particular API.

## Uniform multi-column page flow

`QwlFlowGrid {left,top,column_width,column_gap,column_count,leading,
column_height,alignment}` describes a caller-coordinate grid. Widths/leading/
column_height must be finite and positive, gap finite nonnegative, left/top
finite, column_count>0, alignment a `QwlLineAlignment` value
(`START=0`,`CENTER=1`,`END=2`), and at least one whole line must fit in
`column_height`.

`qwl_flow_lines(lines,line_count,&grid,out,capacity)` places the widths from
`QwlLineBox` inputs sequentially: top-to-bottom within each column
(`rows=floor(column_height/leading + 1e-9)`), then left-to-right across
`column_count` columns, then onto the next page. Each `QwlFlowLine` records
`line_index`, zero-based `page_index`, `column_index`, `row_index`, and
`x`/`y` where y=top+row*leading and x=column left + alignment offset
(START 0, CENTER (column_width-width)/2, END column_width-width). Oversized
lines are not clamped and may overflow left or right under CENTER/END.
Invalid grid/alignment or non-finite/negative line width returns
`QWL_LINE_COUNT_INVALID` without writing; zero lines returns zero placements.
NULL out or small capacity returns total placements while writing a prefix.
No allocation, widow/orphan control, variable-height balancing, keep-with-next
or block flow-around; the grid is fixed and independent of PDF writer state.

## Styled measured paragraph composition

`QwlParagraphStyle {left,right,first_line_indent,space_width,leading}` and
`QwlParagraphLine {box,x,y,extra_word_space,justified}` feed `qwl_layout_paragraph(items,item_count,
&style,alignment,top,out,capacity)`. All metrics must be finite; right>=left,
space_width>=0, first-line start left+first_line_indent finite and <=right,
leading>0, alignment START/CENTER/END/JUSTIFY (see Justification). The first line wraps in
`[left+first_line_indent,right]`; every continuation line after soft wrap or
hard break wraps in `[left,right]`. Empty hard-break lines are preserved and
count as lines for leading/alignment. `box.x` is the line's segment left.

`x` is `box.x` plus START 0, CENTER `((right-box.x)-box.width)/2`, or END
`(right-box.x)-box.width`; `y = top + line_index*leading`. Oversized words
are not clamped and may overflow the segment. Invalid input returns
`QWL_LINE_COUNT_INVALID` before any write; zero items returns zero lines
after style/alignment validation; NULL out returns total count and otherwise
at most capacity lines are written. No allocation; hyphenation, spacing-before/after,
widow/orphan control and writer integration remain outside this slice.

### Justification

`qwl_layout_paragraph` additionally accepts
`QWL_LINE_ALIGN_JUSTIFY=3`; fixed-grid `qwl_flow_lines` still accepts only
START/CENTER/END. `QwlParagraphLine` appends `extra_word_space` and the flag
`justified`. JUSTIFY leaves `x=box.x` and, when a line ended with SOFT wrap,
has `word_count>1` and `box.width` is strictly less than the available
`right-box.x`, sets `extra_word_space=(available-box.width)/(word_count-1)`
equally added to every inter-word gap and `justified=1`. Final INPUT lines,
forced HARD-break lines, single-word wrapped lines, exactly-full lines and
overwide lines have zero extra space and `justified=0`. Other alignments
report zero/0. No text compression, inter-character distribution, hyphenation
or writer integration.

## Multi-paragraph document grid flow

`QwlParagraphBlock {items,item_count,first_line_indent,alignment,
space_before_rows,space_after_rows,keep_together,keep_with_next,orphan_lines,
widow_lines}` and
`QwlDocumentGrid {left,top,column_width,column_gap,column_count,leading,
column_height,space_width,collapse_spacing}` feed `qwl_flow_paragraphs(blocks,block_count,
&grid,out,capacity)`. Grid metrics must be finite, column_width/leading/
column_height positive, gap/space_width nonnegative, column_count>0 and at
least one row fits; each block requires valid items, finite indent
<=column_width and alignment START/CENTER/END/JUSTIFY. The composer uses
style.left=0, right=column_width, leading=grid.leading, space_width=
grid.space_width and composes every block independently. Lines flow
continuously rows top-to-bottom inside a column, columns left-to-right, pages
next; empty blocks consume no lines or spacing. Non-empty blocks consume
`space_before_rows` blank grid rows before their lines and `space_after_rows`
after their lines. Spacing is in whole leading rows, applies even at a column
top, and can advance into later columns/pages (checked/saturating index
arithmetic); total emitted lines are unchanged. `collapse_spacing` must be
0 or 1 (any other value is invalid): 0 keeps that additive behavior, while 1
collapses spacing between adjacent non-empty blocks to
`max(previous.space_after_rows, next.space_before_rows)`, drops leading
spacing at a column top (including the first block) and drops trailing space
after the last block. Empty blocks stay fully ignored and neither consume nor
reset pending collapsed spacing; collapsed gaps still advance into later
columns/pages with saturating index arithmetic. `keep_with_next` chain
measurement uses the same `max(after,before)` gaps when collapse is enabled,
and keep-together moves still happen after the collapsed leading gap was
consumed. Total emitted lines are unchanged in both modes.

Each `QwlFlowParagraphLine` records paragraph_index/paragraph_line_index,
column-local box (box.x is 0 or the first-line indent), absolute aligned
grid x (column left + local alignment x), y=top+row*leading, page/column/row
indices, extra_word_space and justified using the same justification rule as
the single-paragraph composer. All inputs are validated before output;
invalid returns `QWL_LINE_COUNT_INVALID` without writing. Zero lines returns
zero; NULL out queries total and capacity writes a prefix while returning
total. No allocation, text measurement/shaping, variable-height balancing, nested columns, block
flow-around or PDF writer integration.

### Keep-together paragraphs

`keep_together` must be 0 or 1. When 1 and a non-empty block's total line
count is at most `rows_per_column=floor(column_height/leading+1e-9)`, the
composer moves the whole block to the next column/page before emitting any
line if the current column remainder is smaller than its line count (after
any `space_before_rows`). Blocks taller than one column ignore the flag and
flow normally. `space_after_rows` is applied after the block. This keeps a
short paragraph together but does not enforce intra-paragraph orphan/widow
minimums when a tall paragraph splits, does not keep following paragraphs
with a heading, and does not balance columns.

### Keep-with-next chains

`keep_with_next` must be 0 or 1. For a non-empty block with keep_with_next=1
followed by another non-empty block, `qwl_flow_paragraphs` measures the full
consecutive chain (current block plus following blocks while their predecessors
have keep_with_next=1, including line counts and inter-block
space_after/space_before rows). If the chain fits one whole column but exceeds
the current column remainder (after the current block's before spacing and
after any keep_together decision), it moves the current block to the next
column/page first. Following blocks then naturally follow it; they do not
independently move away. Chains taller than a column flow normally. An empty
following block or keep_with_next=0 terminates the chain. This is lookahead
without allocation; it does not reorder blocks, split a chain across columns
to satisfy multiple constraints, or handle orphan/widow limits inside a tall
block.

### Orphan and widow line minimums

`orphan_lines` is the minimum number of this paragraph's lines left at the
bottom of a column before a break; `widow_lines` is the minimum number carried
to the top of the next column after a break. Zero disables a constraint. When
the paragraph has more remaining lines than the current column remainder, the
sink chooses the largest k<=remainder such that remaining-k>=widow_lines and
(when k>0) k>=orphan_lines; it emits k lines and advances the remainder-k
unused bottom rows. If no positive k satisfies the enabled constraints, a
non-top paragraph moves to a fresh column before its next line; constraints
still impossible at a fresh column top fall back to the normal greedy fill.
These constraints only affect paragraph-internal line breaks, do not change
total emitted lines or NULL/capacity prefix behavior, and require no
allocation.
