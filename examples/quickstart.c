#include "quirewise/layout/layout.h"
#include <stdio.h>
int main(void) {
    QwLayoutVerticalMetric m;
    qwl_vertical_resolve(NULL, 1u, 1u, 1000.0, &m);
    printf("Quirewise Layout %s vertical w1y=%.1f v=(%.1f,%.1f) source=%s\n",
           qwl_version_string(), m.w1y, m.v1x, m.v1y,
           qwl_vertical_source_name(m.source));
    return m.w1y == -1000.0 && m.v1x == 500.0 && m.v1y == 880.0 ? 0 : 1;
}
