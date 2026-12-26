#include "quirewise/layout/layout.h"
#include <cstdio>
int main() {
    QwLayoutVerticalMetric m;
    qwl_vertical_resolve(nullptr, 0u, 0u, 1000.0, &m);
    if (qwl_abi_version() != 1u || m.source != QWL_VERTICAL_SOURCE_NONE) return 1;
    std::printf("layout installed C++ consumer ok: %s\n", qwl_version_string());
    return 0;
}
