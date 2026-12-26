#include "quirewise/layout/layout.h"

#include <math.h>

typedef void (*QwlLineSink)(void *context, size_t index,
                            const QwlLineBox *line);

static void emit_line(QwlLineSink sink, void *context, size_t index,
                      size_t first_item, size_t item_count, size_t word_count,
                      double x, double width, QwlLineEnd end) {
    QwlLineBox line;
    line.first_item = first_item;
    line.item_count = item_count;
    line.word_count = word_count;
    line.x = x;
    line.width = width;
    line.end = end;
    if (sink != NULL) sink(context, index, &line);
}

static int wrap_inputs_valid(const QwlWrapItem *items, size_t count,
                             double left, double right, double space_width) {
    size_t i;
    if (!isfinite(left) || !isfinite(right) || !isfinite(space_width) ||
        right < left || space_width < 0.0) {
        return 0;
    }
    if (count > 0u && items == NULL) return 0;
    for (i = 0u; i < count; ++i) {
        if (items[i].kind == QWL_WRAP_WORD ||
            items[i].kind == QWL_WRAP_CONTINUATION) {
            if (!isfinite(items[i].width) || items[i].width < 0.0) return 0;
        } else if (items[i].kind != QWL_WRAP_HARD_BREAK &&
                   items[i].kind != QWL_WRAP_SPACE) {
            return 0;
        }
    }
    return 1;
}

static size_t wrap_core(const QwlWrapItem *items, size_t count,
                        double first_left, double left, double right,
                        double space_width, QwlLineSink sink, void *context) {
    size_t i = 0u;
    size_t lines = 0u;
    size_t line_first = 0u;
    size_t word_count = 0u;
    double line_left = first_left;
    double cursor = first_left;

    while (i < count) {
        const QwlWrapItem *item = &items[i];
        if (item->kind == QWL_WRAP_SPACE) {
            /* Explicit inter-word space: never a break opportunity and never
             * counted as a word. It advances the cursor after at least one
             * word on the line; leading spaces of a line are ignored. */
            if (word_count > 0u) cursor += space_width;
            ++i;
            continue;
        }
        if (item->kind == QWL_WRAP_HARD_BREAK) {
            emit_line(sink, context, lines, line_first,
                      i - line_first + 1u, word_count, line_left,
                      cursor - line_left, QWL_LINE_END_HARD);
            ++lines;
            ++i;
            line_first = i;
            word_count = 0u;
            line_left = left;
            cursor = left;
            continue;
        }
        if (word_count > 0u) {
            QwlWrapWordPosition position;
            int continuation = item->kind == QWL_WRAP_CONTINUATION;
            qwl_wrap_fit_word(cursor, line_left, right, item->width,
                              continuation ? 0.0 : space_width, 1, &position);
            if (!position.breaks_line) {
                cursor = position.next_x;
                if (!continuation) ++word_count;
                ++i;
                continue;
            }
            emit_line(sink, context, lines, line_first, i - line_first,
                      word_count, line_left, cursor - line_left,
                      QWL_LINE_END_SOFT);
            ++lines;
            line_first = i;
            word_count = 0u;
            line_left = left;
            cursor = left;
        }
        cursor = line_left + item->width;
        word_count = 1u;
        ++i;
    }
    if (word_count > 0u) {
        emit_line(sink, context, lines, line_first, count - line_first,
                  word_count, line_left, cursor - line_left,
                  QWL_LINE_END_INPUT);
        ++lines;
    }
    return lines;
}

typedef struct BoxSink {
    QwlLineBox *out;
    size_t capacity;
} BoxSink;

static void store_line_box(void *context, size_t index,
                           const QwlLineBox *line) {
    BoxSink *sink = (BoxSink *)context;
    if (sink->out == NULL || index >= sink->capacity) return;
    sink->out[index] = *line;
}

QWL_API size_t qwl_wrap_measured_lines(const QwlWrapItem *items, size_t count,
                                       double left, double right,
                                       double space_width, QwlLineBox *out,
                                       size_t capacity) {
    BoxSink sink;
    if (!wrap_inputs_valid(items, count, left, right, space_width)) {
        return QWL_LINE_COUNT_INVALID;
    }
    sink.out = out;
    sink.capacity = capacity;
    return wrap_core(items, count, left, left, right, space_width,
                     store_line_box, &sink);
}

typedef struct ParagraphSink {
    QwlParagraphLine *out;
    size_t capacity;
    double right;
    double top;
    double leading;
    int alignment;
} ParagraphSink;

static void paragraph_line_metrics(const QwlLineBox *line, double right,
                                   int alignment, double *out_x,
                                   double *out_extra, int *out_justified) {
    double x = line->x;
    double extra = 0.0;
    int justified = 0;
    if (alignment == (int)QWL_LINE_ALIGN_CENTER) {
        x += ((right - line->x) - line->width) / 2.0;
    } else if (alignment == (int)QWL_LINE_ALIGN_END) {
        x += (right - line->x) - line->width;
    } else if (alignment == (int)QWL_LINE_ALIGN_JUSTIFY &&
               line->end == QWL_LINE_END_SOFT && line->word_count > 1u &&
               line->width < right - line->x) {
        extra = ((right - line->x) - line->width) /
                (double)(line->word_count - 1u);
        justified = 1;
    }
    *out_x = x;
    *out_extra = extra;
    *out_justified = justified;
}

static void store_paragraph_line(void *context, size_t index,
                                 const QwlLineBox *line) {
    ParagraphSink *sink = (ParagraphSink *)context;
    double x;
    double extra = 0.0;
    int justified = 0;
    if (sink->out == NULL || index >= sink->capacity) return;
    paragraph_line_metrics(line, sink->right, sink->alignment, &x, &extra,
                           &justified);
    sink->out[index].box = *line;
    sink->out[index].x = x;
    sink->out[index].y = sink->top + (double)index * sink->leading;
    sink->out[index].extra_word_space = extra;
    sink->out[index].justified = justified;
}

QWL_API size_t qwl_layout_paragraph(const QwlWrapItem *items, size_t item_count,
                                    const QwlParagraphStyle *style,
                                    int alignment, double top,
                                    QwlParagraphLine *out, size_t capacity) {
    ParagraphSink sink;
    double first_left;
    if (style == NULL || !isfinite(top) || !isfinite(style->leading) ||
        style->leading <= 0.0 ||
        !isfinite(style->first_line_indent) ||
        alignment < (int)QWL_LINE_ALIGN_START ||
        alignment > (int)QWL_LINE_ALIGN_JUSTIFY ||
        !wrap_inputs_valid(items, item_count, style->left, style->right,
                           style->space_width)) {
        return QWL_LINE_COUNT_INVALID;
    }
    first_left = style->left + style->first_line_indent;
    if (!isfinite(first_left) || first_left > style->right) {
        return QWL_LINE_COUNT_INVALID;
    }
    sink.out = out;
    sink.capacity = capacity;
    sink.right = style->right;
    sink.top = top;
    sink.leading = style->leading;
    sink.alignment = alignment;
    return wrap_core(items, item_count, first_left, style->left,
                     style->right, style->space_width, store_paragraph_line,
                     &sink);
}

typedef struct FlowParagraphSink {
    QwlFlowParagraphLine *out;
    size_t capacity;
    const QwlDocumentGrid *grid;
    size_t rows_per_column;
    size_t paragraph_index;
    size_t paragraph_line_index;
    size_t global_index;
    size_t page_index;
    size_t column_index;
    size_t row_index;
    int alignment;
    size_t paragraph_total_lines;
    size_t segment_end_index;
    size_t segment_tail_skip;
    size_t orphan_lines;
    size_t widow_lines;
    int collapse_spacing;
    size_t pending_after_rows;
    int has_pending_after;
} FlowParagraphSink;

static void flow_advance_rows(FlowParagraphSink *sink, size_t rows);

static void store_flow_paragraph_line(void *context, size_t index,
                                      const QwlLineBox *line) {
    FlowParagraphSink *sink = (FlowParagraphSink *)context;
    double local_x;
    double extra;
    int justified;
    if (sink->orphan_lines > 0u || sink->widow_lines > 0u) {
        while (index >= sink->segment_end_index) {
            size_t left = sink->paragraph_total_lines - index;
            size_t rem = sink->rows_per_column - sink->row_index;
            size_t k;
            if (left <= rem) {
                sink->segment_end_index = sink->paragraph_total_lines;
                sink->segment_tail_skip = 0u;
                break;
            }
            k = rem;
            if ((sink->orphan_lines > 0u && rem < sink->orphan_lines) ||
                (sink->widow_lines > 0u &&
                 left - rem < sink->widow_lines)) {
                if (sink->widow_lines > 0u) {
                    k = left >= sink->widow_lines
                            ? left - sink->widow_lines
                            : 0u;
                    if (k > rem) k = rem;
                }
                if (sink->orphan_lines > 0u && k < sink->orphan_lines) {
                    k = 0u;
                }
                if (k == 0u && sink->row_index != 0u) {
                    flow_advance_rows(sink, rem);
                    continue;
                }
                if (k == 0u) k = rem;
            }
            sink->segment_end_index = index + k;
            sink->segment_tail_skip = rem - k;
            break;
        }
    }
    paragraph_line_metrics(line, sink->grid->column_width, sink->alignment,
                           &local_x, &extra, &justified);
    if (sink->out != NULL && sink->global_index < sink->capacity) {
        QwlFlowParagraphLine *placed = &sink->out[sink->global_index];
        placed->paragraph_index = sink->paragraph_index;
        placed->paragraph_line_index = sink->paragraph_line_index;
        placed->box = *line;
        placed->x = sink->grid->left +
                    (double)sink->column_index *
                        (sink->grid->column_width + sink->grid->column_gap) +
                    local_x;
        placed->y = sink->grid->top +
                    (double)sink->row_index * sink->grid->leading;
        placed->extra_word_space = extra;
        placed->justified = justified;
        placed->page_index = sink->page_index;
        placed->column_index = sink->column_index;
        placed->row_index = sink->row_index;
    }
    ++sink->global_index;
    ++sink->paragraph_line_index;
    flow_advance_rows(sink, 1u);
    if ((sink->orphan_lines > 0u || sink->widow_lines > 0u) &&
        sink->paragraph_line_index == sink->segment_end_index &&
        sink->segment_tail_skip > 0u) {
        flow_advance_rows(sink, sink->segment_tail_skip);
        sink->segment_tail_skip = 0u;
    }
}

/* Consumes blank grid rows for paragraph spacing without enumerating them. */
static void flow_advance_rows(FlowParagraphSink *sink, size_t rows) {
    size_t room;
    size_t columns;
    size_t pages;
    if (rows == 0u) return;
    room = sink->rows_per_column - sink->row_index;
    if (rows < room) {
        sink->row_index += rows;
        return;
    }
    rows -= room;
    sink->row_index = 0u;
    if (sink->column_index + 1u < sink->grid->column_count) {
        ++sink->column_index;
    } else {
        sink->column_index = 0u;
        if (sink->page_index != SIZE_MAX) ++sink->page_index;
    }
    if (rows == 0u) return;
    columns = rows / sink->rows_per_column;
    sink->row_index = rows % sink->rows_per_column;
    if (columns > SIZE_MAX - sink->column_index) {
        sink->page_index = SIZE_MAX;
        sink->column_index = sink->grid->column_count - 1u;
        return;
    }
    columns += sink->column_index;
    pages = columns / sink->grid->column_count;
    sink->column_index = columns % sink->grid->column_count;
    if (pages > SIZE_MAX - sink->page_index) {
        sink->page_index = SIZE_MAX;
    } else {
        sink->page_index += pages;
    }
}

static int flow_chain_fits(const QwlParagraphBlock *blocks, size_t block_count,
                           size_t start, const QwlDocumentGrid *grid,
                           size_t rows_per_column, int collapse_spacing,
                           size_t *out_rows) {
    size_t total = 0u;
    size_t k = start;
    for (;;) {
        const QwlParagraphBlock *block = &blocks[k];
        size_t gap;
        size_t line_count = wrap_core(block->items, block->item_count,
                                      block->first_line_indent, 0.0,
                                      grid->column_width, grid->space_width,
                                      NULL, NULL);
        if (line_count > rows_per_column - total) return 0;
        total += line_count;
        if (!block->keep_with_next || k + 1u >= block_count) break;
        if (blocks[k + 1u].item_count == 0u) break;
        if (collapse_spacing) {
            gap = block->space_after_rows;
            if (blocks[k + 1u].space_before_rows > gap) {
                gap = blocks[k + 1u].space_before_rows;
            }
        } else {
            gap = block->space_after_rows;
            if (gap > rows_per_column - total) return 0;
            if (blocks[k + 1u].space_before_rows >
                rows_per_column - total - gap) {
                return 0;
            }
            gap += blocks[k + 1u].space_before_rows;
        }
        if (gap > rows_per_column - total) return 0;
        total += gap;
        ++k;
    }
    *out_rows = total;
    return 1;
}

QWL_API size_t qwl_flow_paragraphs(const QwlParagraphBlock *blocks,
                                   size_t block_count,
                                   const QwlDocumentGrid *grid,
                                   QwlFlowParagraphLine *out, size_t capacity) {
    double whole;
    size_t rows_per_column;
    size_t total = 0u;
    size_t i;
    FlowParagraphSink sink;

    if (grid == NULL || (block_count > 0u && blocks == NULL)) {
        return QWL_LINE_COUNT_INVALID;
    }
    if (!isfinite(grid->left) || !isfinite(grid->top) ||
        !isfinite(grid->column_width) || grid->column_width <= 0.0 ||
        !isfinite(grid->column_gap) || grid->column_gap < 0.0 ||
        grid->column_count == 0u || !isfinite(grid->leading) ||
        grid->leading <= 0.0 || !isfinite(grid->column_height) ||
        grid->column_height <= 0.0 || !isfinite(grid->space_width) ||
        grid->space_width < 0.0 ||
        (grid->collapse_spacing != 0 && grid->collapse_spacing != 1)) {
        return QWL_LINE_COUNT_INVALID;
    }
    whole = floor(grid->column_height / grid->leading + 1e-9);
    if (whole < 1.0) return QWL_LINE_COUNT_INVALID;
    rows_per_column = whole >= (double)SIZE_MAX ? SIZE_MAX : (size_t)whole;
    for (i = 0u; i < block_count; ++i) {
        const QwlParagraphBlock *block = &blocks[i];
        if (!isfinite(block->first_line_indent) ||
            block->first_line_indent > grid->column_width ||
            block->alignment < (int)QWL_LINE_ALIGN_START ||
            block->alignment > (int)QWL_LINE_ALIGN_JUSTIFY ||
            (block->keep_together != 0 && block->keep_together != 1) ||
            (block->keep_with_next != 0 && block->keep_with_next != 1) ||
            !wrap_inputs_valid(block->items, block->item_count, 0.0,
                               grid->column_width, grid->space_width)) {
            return QWL_LINE_COUNT_INVALID;
        }
    }
    for (i = 0u; i < block_count; ++i) {
        const QwlParagraphBlock *block = &blocks[i];
        size_t count = wrap_core(block->items, block->item_count,
                                 block->first_line_indent, 0.0,
                                 grid->column_width, grid->space_width,
                                 NULL, NULL);
        if (total > SIZE_MAX - count) return QWL_LINE_COUNT_INVALID;
        total += count;
    }
    if (out == NULL || capacity == 0u || total == 0u) return total;
    sink.out = out;
    sink.capacity = capacity;
    sink.grid = grid;
    sink.rows_per_column = rows_per_column;
    sink.paragraph_index = 0u;
    sink.paragraph_line_index = 0u;
    sink.global_index = 0u;
    sink.page_index = 0u;
    sink.column_index = 0u;
    sink.row_index = 0u;
    sink.collapse_spacing = grid->collapse_spacing;
    sink.pending_after_rows = 0u;
    sink.has_pending_after = 0;
    for (i = 0u; i < block_count && sink.global_index < capacity; ++i) {
        const QwlParagraphBlock *block = &blocks[i];
        sink.paragraph_index = i;
        sink.paragraph_line_index = 0u;
        sink.alignment = block->alignment;
        sink.segment_end_index = 0u;
        sink.segment_tail_skip = 0u;
        sink.orphan_lines = block->orphan_lines;
        sink.widow_lines = block->widow_lines;
        if (block->item_count == 0u) continue;
        if (sink.collapse_spacing) {
            size_t gap = block->space_before_rows;
            if (sink.has_pending_after &&
                sink.pending_after_rows > gap) {
                gap = sink.pending_after_rows;
            }
            if (sink.row_index != 0u) flow_advance_rows(&sink, gap);
            sink.pending_after_rows = 0u;
            sink.has_pending_after = 0;
        } else {
            flow_advance_rows(&sink, block->space_before_rows);
        }
        {
            size_t line_count = wrap_core(block->items, block->item_count,
                                          block->first_line_indent, 0.0,
                                          grid->column_width,
                                          grid->space_width, NULL, NULL);
            sink.paragraph_total_lines = line_count;
        if (block->keep_together == 1) {
            size_t remaining = rows_per_column - sink.row_index;
            if (sink.paragraph_total_lines <= rows_per_column &&
                sink.paragraph_total_lines > remaining) {
                flow_advance_rows(&sink, remaining);
            }
        }
        }
        if (block->keep_with_next == 1 && i + 1u < block_count &&
            blocks[i + 1u].item_count > 0u) {
            size_t chain_rows;
            if (flow_chain_fits(blocks, block_count, i, grid,
                                rows_per_column, sink.collapse_spacing,
                                &chain_rows)) {
                size_t remaining = rows_per_column - sink.row_index;
                if (chain_rows > remaining) {
                    flow_advance_rows(&sink, remaining);
                }
            }
        }
        (void)wrap_core(block->items, block->item_count,
                        block->first_line_indent, 0.0, grid->column_width,
                        grid->space_width, store_flow_paragraph_line, &sink);
        if (sink.collapse_spacing) {
            sink.pending_after_rows = block->space_after_rows;
            sink.has_pending_after = 1;
        } else {
            flow_advance_rows(&sink, block->space_after_rows);
        }
    }
    return total;
}

QWL_API size_t qwl_paginate_lines(size_t line_count, double page_height,
                                  double line_height, QwlPageSlice *out,
                                  size_t capacity) {
    double ratio;
    double whole;
    size_t per_page;
    size_t pages;
    size_t p;

    if (!isfinite(page_height) || !isfinite(line_height) || page_height <= 0.0 ||
        line_height <= 0.0) {
        return QWL_LINE_COUNT_INVALID;
    }
    ratio = page_height / line_height;
    whole = floor(ratio + 1e-9);
    if (whole < 1.0) return QWL_LINE_COUNT_INVALID;
    per_page = whole >= (double)SIZE_MAX ? SIZE_MAX : (size_t)whole;
    if (line_count == 0u) return 0u;
    pages = (line_count - 1u) / per_page + 1u;
    for (p = 0u; p < pages; ++p) {
        size_t first = p * per_page;
        size_t count = line_count - first;
        if (count > per_page) count = per_page;
        if (out != NULL && p < capacity) {
            out[p].first_line = first;
            out[p].line_count = count;
        }
    }
    return pages;
}

QWL_API size_t qwl_paginate_lines_from(size_t line_count,
                                       size_t first_page_lines,
                                       double page_height, double line_height,
                                       QwlPageSlice *out, size_t capacity) {
    double ratio;
    double whole;
    size_t per_page;
    size_t first_capacity;
    size_t first = 0u;
    size_t pages = 0u;

    if (!isfinite(page_height) || !isfinite(line_height) ||
        page_height <= 0.0 || line_height <= 0.0) {
        return QWL_LINE_COUNT_INVALID;
    }
    ratio = page_height / line_height;
    whole = floor(ratio + 1e-9);
    if (whole < 1.0) return QWL_LINE_COUNT_INVALID;
    per_page = whole >= (double)SIZE_MAX ? SIZE_MAX : (size_t)whole;
    if (line_count == 0u) return 0u;
    first_capacity =
        first_page_lines < per_page ? first_page_lines : per_page;
    if (first_capacity > 0u) {
        size_t count = line_count < first_capacity ? line_count
                                                   : first_capacity;
        if (out != NULL && pages < capacity) {
            out[pages].first_line = 0u;
            out[pages].line_count = count;
        }
        pages++;
        first = count;
    }
    if (first < line_count) {
        size_t remaining = line_count - first;
        size_t more = (remaining - 1u) / per_page + 1u;
        size_t p;
        for (p = 0u; p < more; ++p) {
            size_t start = first + p * per_page;
            size_t count = line_count - start;
            if (count > per_page) count = per_page;
            if (out != NULL && pages < capacity) {
                out[pages].first_line = start;
                out[pages].line_count = count;
            }
            pages++;
        }
    }
    return pages;
}

QWL_API size_t qwl_flow_lines(const QwlLineBox *lines, size_t line_count,
                              const QwlFlowGrid *grid, QwlFlowLine *out,
                              size_t capacity) {
    double whole;
    size_t per_column;
    size_t lines_per_page;
    size_t i;

    if (grid == NULL || (line_count > 0u && lines == NULL)) {
        return QWL_LINE_COUNT_INVALID;
    }
    if (!isfinite(grid->left) || !isfinite(grid->top) ||
        !isfinite(grid->column_width) || grid->column_width <= 0.0 ||
        !isfinite(grid->column_gap) || grid->column_gap < 0.0 ||
        grid->column_count == 0u || !isfinite(grid->leading) ||
        grid->leading <= 0.0 || !isfinite(grid->column_height) ||
        grid->column_height <= 0.0 ||
        grid->alignment < (int)QWL_LINE_ALIGN_START ||
        grid->alignment > (int)QWL_LINE_ALIGN_END) {
        return QWL_LINE_COUNT_INVALID;
    }
    for (i = 0u; i < line_count; ++i) {
        if (!isfinite(lines[i].width) || lines[i].width < 0.0) {
            return QWL_LINE_COUNT_INVALID;
        }
    }
    whole = floor(grid->column_height / grid->leading + 1e-9);
    if (whole < 1.0) return QWL_LINE_COUNT_INVALID;
    per_column = whole >= (double)SIZE_MAX ? SIZE_MAX : (size_t)whole;
    if (per_column > SIZE_MAX / grid->column_count) {
        lines_per_page = SIZE_MAX;
    } else {
        lines_per_page = per_column * grid->column_count;
    }
    if (line_count == 0u) return 0u;
    for (i = 0u; i < line_count; ++i) {
        size_t page;
        size_t within;
        size_t column;
        size_t row;
        double x;
        if (lines_per_page == SIZE_MAX) {
            page = 0u;
            within = i;
        } else {
            page = i / lines_per_page;
            within = i % lines_per_page;
        }
        column = within / per_column;
        row = within % per_column;
        x = grid->left + (double)column *
                             (grid->column_width + grid->column_gap);
        if (grid->alignment == (int)QWL_LINE_ALIGN_CENTER) {
            x += (grid->column_width - lines[i].width) / 2.0;
        } else if (grid->alignment == (int)QWL_LINE_ALIGN_END) {
            x += grid->column_width - lines[i].width;
        }
        if (out != NULL && i < capacity) {
            out[i].line_index = i;
            out[i].page_index = page;
            out[i].column_index = column;
            out[i].row_index = row;
            out[i].x = x;
            out[i].y = grid->top + (double)row * grid->leading;
        }
    }
    return line_count;
}

QWL_API size_t qwl_flow_lines_balanced(const QwlLineBox *lines,
                                       size_t line_count,
                                       const QwlFlowGrid *grid,
                                       size_t balanced_columns,
                                       QwlFlowLine *out, size_t capacity) {
    double whole;
    size_t per_column;
    size_t lines_per_page;
    size_t i;

    if (grid == NULL || (line_count > 0u && lines == NULL)) {
        return QWL_LINE_COUNT_INVALID;
    }
    if (!isfinite(grid->left) || !isfinite(grid->top) ||
        !isfinite(grid->column_width) || grid->column_width <= 0.0 ||
        !isfinite(grid->column_gap) || grid->column_gap < 0.0 ||
        grid->column_count == 0u || !isfinite(grid->leading) ||
        grid->leading <= 0.0 || !isfinite(grid->column_height) ||
        grid->column_height <= 0.0 ||
        grid->alignment < (int)QWL_LINE_ALIGN_START ||
        grid->alignment > (int)QWL_LINE_ALIGN_END) {
        return QWL_LINE_COUNT_INVALID;
    }
    for (i = 0u; i < line_count; ++i) {
        if (!isfinite(lines[i].width) || lines[i].width < 0.0) {
            return QWL_LINE_COUNT_INVALID;
        }
    }
    whole = floor(grid->column_height / grid->leading + 1e-9);
    if (whole < 1.0) return QWL_LINE_COUNT_INVALID;
    per_column = whole >= (double)SIZE_MAX ? SIZE_MAX : (size_t)whole;
    if (per_column > SIZE_MAX / grid->column_count) {
        lines_per_page = SIZE_MAX;
    } else {
        lines_per_page = per_column * grid->column_count;
    }
    if (line_count == 0u) return 0u;
    {
        size_t balanced = balanced_columns;
        size_t remainder;
        size_t full_lines;
        size_t per_balanced_column = 0u;
        size_t last_page;
        if (balanced == 0u || balanced > grid->column_count) {
            balanced = grid->column_count;
        }
        if (lines_per_page == SIZE_MAX) {
            remainder = line_count;
            full_lines = 0u;
            last_page = 0u;
        } else {
            remainder = line_count % lines_per_page;
            full_lines = line_count - remainder;
            last_page = full_lines / lines_per_page;
        }
        /* Balance the last page across `balanced` columns only when every
         * balanced column keeps its lines inside one column height. */
        if (balanced >= 2u && remainder > 0u) {
            size_t candidate = (remainder + balanced - 1u) / balanced;
            if (candidate <= per_column) {
                per_balanced_column = candidate;
            }
        }
        for (i = 0u; i < line_count; ++i) {
            size_t page;
            size_t column;
            size_t row;
            double x;
            if (per_balanced_column > 0u && i >= full_lines) {
                size_t tail = i - full_lines;
                page = last_page;
                column = tail / per_balanced_column;
                row = tail % per_balanced_column;
            } else if (lines_per_page == SIZE_MAX) {
                page = 0u;
                column = i / per_column;
                row = i % per_column;
            } else {
                size_t within = i % lines_per_page;
                page = i / lines_per_page;
                column = within / per_column;
                row = within % per_column;
            }
            x = grid->left +
                (double)column * (grid->column_width + grid->column_gap);
            if (grid->alignment == (int)QWL_LINE_ALIGN_CENTER) {
                x += (grid->column_width - lines[i].width) / 2.0;
            } else if (grid->alignment == (int)QWL_LINE_ALIGN_END) {
                x += grid->column_width - lines[i].width;
            }
            if (out != NULL && i < capacity) {
                out[i].line_index = i;
                out[i].page_index = page;
                out[i].column_index = column;
                out[i].row_index = row;
                out[i].x = x;
                out[i].y = grid->top + (double)row * grid->leading;
            }
        }
    }
    return line_count;
}

QWL_API size_t qwl_flow_lines_with_obstacles(
    const QwlLineBox *lines, size_t line_count, const QwlFlowGrid *grid,
    const QwlFlowObstacle *obstacles, size_t obstacle_count, QwlFlowLine *out,
    size_t capacity) {
    double whole;
    size_t per_column;
    size_t i;
    size_t page = 0u, column = 0u, row = 0u;

    if (grid == NULL || (line_count > 0u && lines == NULL) ||
        (obstacle_count > 0u && obstacles == NULL)) {
        return QWL_LINE_COUNT_INVALID;
    }
    if (!isfinite(grid->left) || !isfinite(grid->top) ||
        !isfinite(grid->column_width) || grid->column_width <= 0.0 ||
        !isfinite(grid->column_gap) || grid->column_gap < 0.0 ||
        grid->column_count == 0u || !isfinite(grid->leading) ||
        grid->leading <= 0.0 || !isfinite(grid->column_height) ||
        grid->column_height <= 0.0 ||
        grid->alignment < (int)QWL_LINE_ALIGN_START ||
        grid->alignment > (int)QWL_LINE_ALIGN_END) {
        return QWL_LINE_COUNT_INVALID;
    }
    for (i = 0u; i < line_count; ++i) {
        if (!isfinite(lines[i].width) || lines[i].width < 0.0) {
            return QWL_LINE_COUNT_INVALID;
        }
    }
    for (i = 0u; i < obstacle_count; ++i) {
        const QwlFlowObstacle *o = &obstacles[i];
        if (!isfinite(o->top) || !isfinite(o->bottom) || o->bottom < o->top ||
            o->column_index >= grid->column_count) {
            return QWL_LINE_COUNT_INVALID;
        }
    }
    whole = floor(grid->column_height / grid->leading + 1e-9);
    if (whole < 1.0) return QWL_LINE_COUNT_INVALID;
    per_column = whole >= (double)SIZE_MAX ? SIZE_MAX : (size_t)whole;
    if (line_count == 0u) return 0u;
    if (out == NULL) return line_count;
    for (i = 0u; i < line_count; ++i) {
        double x;
        double y;
        for (;;) {
            size_t skip_to;
            size_t k;
            double band_top;
            double band_bottom;
            if (row >= per_column) {
                column++;
                row = 0u;
                if (column >= grid->column_count) {
                    column = 0u;
                    page++;
                }
                continue;
            }
            band_top = grid->top + (double)row * grid->leading;
            band_bottom = band_top + grid->leading;
            skip_to = row;
            for (k = 0u; k < obstacle_count; ++k) {
                const QwlFlowObstacle *o = &obstacles[k];
                size_t target;
                if (o->page_index != page || o->column_index != column ||
                    o->bottom <= o->top) {
                    continue;
                }
                /* A full-width line band [band_top, band_bottom) may not
                 * overlap an obstacle of the same page and column. */
                if (!(band_top < o->bottom && band_bottom > o->top)) {
                    continue;
                }
                target = (size_t)ceil((o->bottom - grid->top) /
                                          grid->leading -
                                      1e-9);
                if (target <= row) target = row + 1u;
                if (target > skip_to) skip_to = target;
            }
            if (skip_to != row) {
                row = skip_to;
                continue;
            }
            break;
        }
        x = grid->left +
            (double)column * (grid->column_width + grid->column_gap);
        if (grid->alignment == (int)QWL_LINE_ALIGN_CENTER) {
            x += (grid->column_width - lines[i].width) / 2.0;
        } else if (grid->alignment == (int)QWL_LINE_ALIGN_END) {
            x += grid->column_width - lines[i].width;
        }
        y = grid->top + (double)row * grid->leading;
        if (i < capacity) {
            out[i].line_index = i;
            out[i].page_index = page;
            out[i].column_index = column;
            out[i].row_index = row;
            out[i].x = x;
            out[i].y = y;
        }
        row++;
    }
    return line_count;
}

/*
 * First row >= `row` in column (page, column) whose line band does not
 * overlap an obstacle. Returns 0 when the column has no such row.
 */
static int flow_obstacle_row(const QwlFlowGrid *grid,
                             const QwlFlowObstacle *obstacles,
                             size_t obstacle_count, size_t page, size_t column,
                             size_t per_column, size_t row, size_t *out_row) {
    for (;;) {
        size_t skip_to;
        size_t k;
        double band_top;
        double band_bottom;
        if (row >= per_column) return 0;
        band_top = grid->top + (double)row * grid->leading;
        band_bottom = band_top + grid->leading;
        skip_to = row;
        for (k = 0u; k < obstacle_count; ++k) {
            const QwlFlowObstacle *o = &obstacles[k];
            size_t target;
            if (o->page_index != page || o->column_index != column ||
                o->bottom <= o->top) {
                continue;
            }
            if (!(band_top < o->bottom && band_bottom > o->top)) continue;
            target = (size_t)ceil((o->bottom - grid->top) / grid->leading -
                                  1e-9);
            if (target <= row) target = row + 1u;
            if (target > skip_to) skip_to = target;
        }
        if (skip_to != row) {
            row = skip_to;
            continue;
        }
        *out_row = row;
        return 1;
    }
}

/* Advances a sequential obstacle-flow cursor to the next free row/column/
 * page; pages are unbounded, so this always terminates for finite inputs. */
static void flow_obstacle_next(const QwlFlowGrid *grid,
                               const QwlFlowObstacle *obstacles,
                               size_t obstacle_count, size_t per_column,
                               size_t *page, size_t *column, size_t *row) {
    for (;;) {
        size_t found = 0u;
        if (flow_obstacle_row(grid, obstacles, obstacle_count, *page, *column,
                              per_column, *row, &found)) {
            *row = found;
            return;
        }
        *row = 0u;
        (*column)++;
        if (*column >= grid->column_count) {
            *column = 0u;
            (*page)++;
        }
    }
}

static void flow_store_line(QwlFlowLine *out, size_t index, double width,
                            const QwlFlowGrid *grid, size_t page,
                            size_t column, size_t row) {
    double x = grid->left +
               (double)column * (grid->column_width + grid->column_gap);
    if (grid->alignment == (int)QWL_LINE_ALIGN_CENTER) {
        x += (grid->column_width - width) / 2.0;
    } else if (grid->alignment == (int)QWL_LINE_ALIGN_END) {
        x += grid->column_width - width;
    }
    out[index].line_index = index;
    out[index].page_index = page;
    out[index].column_index = column;
    out[index].row_index = row;
    out[index].x = x;
    out[index].y = grid->top + (double)row * grid->leading;
}

QWL_API size_t qwl_flow_lines_with_obstacles_balanced(
    const QwlLineBox *lines, size_t line_count, const QwlFlowGrid *grid,
    const QwlFlowObstacle *obstacles, size_t obstacle_count,
    size_t balanced_columns, QwlFlowLine *out, size_t capacity) {
    double whole;
    size_t per_column;
    size_t i;
    size_t c;
    size_t balanced;
    size_t page = 0u, column = 0u, row = 0u;
    size_t sim_page = 0u, sim_column = 0u, sim_row = 0u;
    size_t placed_page;
    size_t last_page_start = 0u;
    size_t remainder;
    size_t per_balanced_column;

    if (grid == NULL || (line_count > 0u && lines == NULL) ||
        (obstacle_count > 0u && obstacles == NULL)) {
        return QWL_LINE_COUNT_INVALID;
    }
    if (!isfinite(grid->left) || !isfinite(grid->top) ||
        !isfinite(grid->column_width) || grid->column_width <= 0.0 ||
        !isfinite(grid->column_gap) || grid->column_gap < 0.0 ||
        grid->column_count == 0u || !isfinite(grid->leading) ||
        grid->leading <= 0.0 || !isfinite(grid->column_height) ||
        grid->column_height <= 0.0 ||
        grid->alignment < (int)QWL_LINE_ALIGN_START ||
        grid->alignment > (int)QWL_LINE_ALIGN_END) {
        return QWL_LINE_COUNT_INVALID;
    }
    for (i = 0u; i < line_count; ++i) {
        if (!isfinite(lines[i].width) || lines[i].width < 0.0) {
            return QWL_LINE_COUNT_INVALID;
        }
    }
    for (i = 0u; i < obstacle_count; ++i) {
        const QwlFlowObstacle *o = &obstacles[i];
        if (!isfinite(o->top) || !isfinite(o->bottom) || o->bottom < o->top ||
            o->column_index >= grid->column_count) {
            return QWL_LINE_COUNT_INVALID;
        }
    }
    whole = floor(grid->column_height / grid->leading + 1e-9);
    if (whole < 1.0) return QWL_LINE_COUNT_INVALID;
    per_column = whole >= (double)SIZE_MAX ? SIZE_MAX : (size_t)whole;
    if (line_count == 0u) return 0u;
    if (out == NULL) return line_count;

    balanced = (balanced_columns == 0u || balanced_columns > grid->column_count)
                   ? grid->column_count
                   : balanced_columns;
    if (balanced < 2u) {
        return qwl_flow_lines_with_obstacles(lines, line_count, grid,
                                            obstacles, obstacle_count, out,
                                            capacity);
    }
    /* Simulate the ordinary obstacle flow (placements are not written) to
     * find which lines it leaves on its final page. */
    placed_page = 0u;
    for (i = 0u; i < line_count; ++i) {
        flow_obstacle_next(grid, obstacles, obstacle_count, per_column,
                           &sim_page, &sim_column, &sim_row);
        if (i == 0u || sim_page != placed_page) {
            last_page_start = i;
            placed_page = sim_page;
        }
        sim_row++;
    }
    remainder = line_count - last_page_start;
    per_balanced_column = (remainder + balanced - 1u) / balanced;
    if (per_balanced_column == 0u || per_balanced_column > per_column) {
        return qwl_flow_lines_with_obstacles(lines, line_count, grid,
                                            obstacles, obstacle_count, out,
                                            capacity);
    }
    /* Check that every balanced chunk fits its own column above the bottom;
     * one overflowing chunk makes the whole tail fall back to the ordinary
     * obstacle flow. */
    for (c = 0u; c < balanced; ++c) {
        size_t start = last_page_start + c * per_balanced_column;
        size_t end = start + per_balanced_column;
        size_t r = 0u;
        if (start >= line_count) break;
        if (end > line_count) end = line_count;
        for (i = start; i < end; ++i) {
            size_t found = 0u;
            if (!flow_obstacle_row(grid, obstacles, obstacle_count,
                                   placed_page, c, per_column, r, &found)) {
                return qwl_flow_lines_with_obstacles(
                    lines, line_count, grid, obstacles, obstacle_count, out,
                    capacity);
            }
            r = found + 1u;
        }
    }
    /* Earlier pages: identical to the sequential obstacle flow. */
    for (i = 0u; i < last_page_start; ++i) {
        flow_obstacle_next(grid, obstacles, obstacle_count, per_column, &page,
                           &column, &row);
        if (i < capacity) {
            flow_store_line(out, i, lines[i].width, grid, page, column, row);
        }
        row++;
    }
    /* Final page: contiguous chunks of ceil(remainder / balanced) lines,
     * each starting at the top of its own column and skipping obstacles of
     * that page and column. */
    for (c = 0u; c < balanced; ++c) {
        size_t start = last_page_start + c * per_balanced_column;
        size_t end = start + per_balanced_column;
        size_t r = 0u;
        if (start >= line_count) break;
        if (end > line_count) end = line_count;
        for (i = start; i < end; ++i) {
            size_t found = 0u;
            (void)flow_obstacle_row(grid, obstacles, obstacle_count,
                                    placed_page, c, per_column, r, &found);
            if (i < capacity) {
                flow_store_line(out, i, lines[i].width, grid, placed_page, c,
                                found);
            }
            r = found + 1u;
        }
    }
    return line_count;
}
