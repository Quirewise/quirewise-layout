/* Vertical-writing glyph metric resolution extracted from SDK layout. */
#include "quirewise/layout/layout.h"

#include <string.h>

#define QWL_DEFAULT_DW2_V1Y 880.0
#define QWL_DEFAULT_DW2_W1Y (-1000.0)

uint32_t qwl_abi_version(void) { return QWL_ABI_VERSION; }
const char *qwl_version_string(void) { return QWL_VERSION_STRING; }

void qwl_vertical_resolve(const QwLayoutVerticalMetrics *metrics,
                          uint32_t cid, uint32_t code, double width_1000,
                          QwLayoutVerticalMetric *out) {
    uint32_t key;
    size_t index;
    if (out == NULL) return;
    memset(out, 0, sizeof(*out));
    out->w1y = QWL_DEFAULT_DW2_W1Y;
    out->v1x = width_1000 / 2.0;
    out->v1y = QWL_DEFAULT_DW2_V1Y;
    out->v1x_from_width = 1;
    out->source = QWL_VERTICAL_SOURCE_NONE;
    if (metrics == NULL) return;
    out->w1y = metrics->dw2_w1y;
    out->v1y = metrics->dw2_v1y;
    out->source = metrics->is_composite ? QWL_VERTICAL_SOURCE_DW2
                                        : QWL_VERTICAL_SOURCE_NONE;
    if (!metrics->is_composite) return;
    key = cid != QWL_NO_CID ? cid : code;
    if (metrics->entries == NULL) return;
    for (index = 0u; index < metrics->entry_count; ++index) {
        const QwLayoutVerticalEntry *entry = &metrics->entries[index];
        if (key >= entry->first && key <= entry->last) {
            out->w1y = entry->w1y;
            out->v1x = entry->v1x;
            out->v1y = entry->v1y;
            out->v1x_from_width = 0;
            out->source = QWL_VERTICAL_SOURCE_W2_ARRAY;
            return;
        }
    }
}

const char *qwl_vertical_source_name(QwLayoutVerticalSource source) {
    switch (source) {
    case QWL_VERTICAL_SOURCE_W2_ARRAY:
        return "w2_array";
    case QWL_VERTICAL_SOURCE_DW2:
        return "dw2";
    case QWL_VERTICAL_SOURCE_NONE:
    default:
        return "none";
    }
}
