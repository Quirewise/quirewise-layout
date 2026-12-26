#include "quirewise/layout/layout.h"
#include <cstdio>
int main() {
    QwLayoutVerticalMetric m;
    qwl_vertical_resolve(nullptr, 0, 0, 1000.0, &m);
    if (qwl_abi_version() != 1u || m.source != QWL_VERTICAL_SOURCE_NONE || m.w1y != -1000.0) return 1;
    std::printf("layout C++ consumer ok: %s\n", qwl_version_string());
    return 0;
}
