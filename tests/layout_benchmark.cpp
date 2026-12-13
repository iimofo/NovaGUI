#include "novagui/layout.h"
#include <cstdio>
#include <cstdlib>
#include <ctime>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif
using namespace tinygui::layout;
double cpuMs() {
#ifdef _WIN32
    FILETIME created, exited, kernel, user;
    if (!GetProcessTimes(GetCurrentProcess(), &created, &exited, &kernel, &user))
        std::abort();
    auto ticks = [](FILETIME t) { return (uint64_t(t.dwHighDateTime) << 32) | t.dwLowDateTime; };
    return (ticks(kernel) + ticks(user)) / 10000.;
#else
    return 1000. * std::clock() / CLOCKS_PER_SEC;
#endif
}
int main() {
    for (int count : {100, 1000, 10000}) {
        Style grid;
        grid.mode = Mode::Grid;
        grid.columns = 10;
        grid.gap = 2;
        Tree tree(grid);
        Style item;
        item.height = px(24);
        for (int j = 1; j < count; ++j)
            tree.add(root, item);
        int runs = 30000000 / count;
        auto run = [&](int j) {
            item.height = px(24 + (j & 1));
            tree.set(1, item);
            tree.layout({0, 0, float(1000 + (j & 1)), 720});
        };
        for (int j = 0; j < 50; ++j)
            run(j);
        double begin = cpuMs();
        for (int j = 0; j < runs; ++j)
            run(j);
        double elapsed = cpuMs() - begin;
        std::printf(
            "%d nodes %d passes %.3f CPU ms %.6f ms/pass %zu retained bytes %zu scratch bytes %zu visible\n",
            count, runs, elapsed, elapsed / runs, tree.retainedBytes(), tree.scratchBytes(),
            tree.painted().size());
    }
}
