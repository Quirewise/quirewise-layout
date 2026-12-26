#include "quirewise/layout/layout.h"
#include <stdio.h>
#include <string.h>

static int failures, checks;
#define CHECK(c) do { checks++; if (!(c)) { failures++; fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #c); } } while (0)
static int near(double a, double b) { return (a > b ? a - b : b - a) < 1e-12; }

int main(void) {
    static const QwLayoutVerticalEntry entries[] = {
        {10u, 20u, -900.0, 400.0, 850.0},
        {15u, 30u, -777.0, 333.0, 777.0}, /* overlap: first match wins */
        {100u, QWL_NO_CID, -1200.0, 500.0, 900.0}
    };
    QwLayoutVerticalMetrics metrics = {1, 880.0, -1000.0, entries, 3u};
    QwLayoutVerticalMetric m;
    CHECK(qwl_abi_version() == 1u && strcmp(qwl_version_string(), "0.1.0") == 0);
    CHECK(!strcmp(qwl_vertical_source_name(QWL_VERTICAL_SOURCE_W2_ARRAY), "w2_array"));
    CHECK(!strcmp(qwl_vertical_source_name(QWL_VERTICAL_SOURCE_DW2), "dw2"));
    CHECK(!strcmp(qwl_vertical_source_name(QWL_VERTICAL_SOURCE_NONE), "none"));
    CHECK(!strcmp(qwl_vertical_source_name((QwLayoutVerticalSource)99), "none"));

    qwl_vertical_resolve(NULL, 1u, 2u, 1000.0, &m);
    CHECK(near(m.w1y, -1000.0) && near(m.v1x, 500.0) && near(m.v1y, 880.0));
    CHECK(m.v1x_from_width == 1 && m.source == QWL_VERTICAL_SOURCE_NONE);
    qwl_vertical_resolve(&metrics, 99u, 99u, 1000.0, NULL); /* no-op */

    qwl_vertical_resolve(&metrics, 9u, 9u, 600.0, &m);
    CHECK(near(m.w1y, -1000.0) && near(m.v1x, 300.0) && near(m.v1y, 880.0));
    CHECK(m.v1x_from_width == 1 && m.source == QWL_VERTICAL_SOURCE_DW2);
    qwl_vertical_resolve(&metrics, 10u, QWL_NO_CID, 123.0, &m);
    CHECK(near(m.w1y, -900.0) && near(m.v1x, 400.0) && near(m.v1y, 850.0));
    CHECK(m.v1x_from_width == 0 && m.source == QWL_VERTICAL_SOURCE_W2_ARRAY);
    qwl_vertical_resolve(&metrics, 15u, 99u, 123.0, &m);
    CHECK(near(m.w1y, -900.0)); /* first matching entry, not later overlap */
    qwl_vertical_resolve(&metrics, 30u, 10u, 123.0, &m);
    CHECK(near(m.w1y, -777.0)); /* explicit cid ignores code's entry */
    qwl_vertical_resolve(&metrics, 35u, 10u, 123.0, &m);
    CHECK(m.source == QWL_VERTICAL_SOURCE_DW2); /* no fallback from cid to code */
    qwl_vertical_resolve(&metrics, QWL_NO_CID, 100u, 700.0, &m);
    CHECK(near(m.w1y, -1200.0) && near(m.v1x, 500.0) && near(m.v1y, 900.0));
    CHECK(m.source == QWL_VERTICAL_SOURCE_W2_ARRAY && m.v1x_from_width == 0);
    qwl_vertical_resolve(&metrics, QWL_NO_CID, 10u, 700.0, &m);
    CHECK(near(m.w1y, -900.0) && m.source == QWL_VERTICAL_SOURCE_W2_ARRAY);
    qwl_vertical_resolve(&metrics, 10u, 100u, 700.0, &m);
    CHECK(near(m.w1y, -900.0)); /* explicit cid wins over code's later entry */
    qwl_vertical_resolve(&metrics, 99u, 10u, 700.0, &m);
    CHECK(m.source == QWL_VERTICAL_SOURCE_DW2); /* explicit cid has no match */

    metrics.is_composite = 0;
    metrics.dw2_v1y = 910.0; metrics.dw2_w1y = -1111.0;
    qwl_vertical_resolve(&metrics, 10u, QWL_NO_CID, 800.0, &m);
    CHECK(near(m.w1y, -1111.0) && near(m.v1x, 400.0) && near(m.v1y, 910.0));
    CHECK(m.v1x_from_width == 1 && m.source == QWL_VERTICAL_SOURCE_NONE);
    metrics.is_composite = 1; metrics.entries = NULL;
    qwl_vertical_resolve(&metrics, 10u, QWL_NO_CID, 800.0, &m);
    CHECK(m.source == QWL_VERTICAL_SOURCE_DW2 && near(m.w1y, -1111.0));
    if (failures) { fprintf(stderr, "layout_test: %d failures/%d checks\n", failures, checks); return 1; }
    printf("layout_test: %d checks passed\n", checks);
    return 0;
}
