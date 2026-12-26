#include "quirewise/layout/layout.h"
#include <stdio.h>
int main(void) {
    QwLayoutVerticalMetric m;
    if (qwl_abi_version() != 1u) return 1;
    qwl_vertical_resolve(NULL, 0u, 0u, 1000.0, &m);
    if (m.w1y != -1000.0 || m.v1x != 500.0 || m.v1y != 880.0) return 2;
    printf("layout installed C consumer ok: %s\n", qwl_version_string());
    return 0;
}
