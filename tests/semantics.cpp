#include "novagui/semantics.h"
#include <chrono>
#include <iostream>
using namespace tinygui;
int main() {
    sem::Session s;
    Rect viewport{0, 0, 800, 600};
    s.begin(viewport, {}, {});
    if (s.frame)
        return 1;
    s.enabled = true;
    s.begin(viewport, {50, 20}, {1.25, 1.5});
    sem::Node n;
    n.id = 1;
    n.parent = sem::root;
    n.role = "edit";
    n.name = "Test";
    n.bounds = {40, 20, 120, 32};
    n.clip = {40, 20, 80, 32};
    n.sensitive = true;
    n.actions = sem::Focus | sem::Type;
    n.value = "private";
    n.description = "hidden";
    auto *p = s.frame->add(n);
    if (!p || p->screen.x != 100 || p->screen.y != 50 || !p->clipped || !p->visible || !p->value.empty() ||
        !p->description.empty() || p->allowed(sem::Type) || !p->allowed(sem::Focus))
        return 2;
    if (s.frame->add(n) || s.frame->duplicates != 1)
        return 3;
    s.finish();
    auto saved = s.snapshot;
    s.begin(viewport, {}, {1, 1});
    s.frame->add(n);
    auto child = n;
    child.parent = n.id;
    child.id = 2;
    child.role = "slider";
    child.sensitive = false;
    child.actions = sem::Focus | sem::Set;
    auto *slider = s.frame->add(child);
    if (!slider || !slider->sensitive || slider->allowed(sem::Set))
        return 5;
    slider->number = 42;
    slider->max = 100;
    slider->value = "42";
    slider->selected = true;
    s.finish();
    auto *published = s.snapshot->find(child.id);
    if (!published || published->name != "slider" || !published->value.empty() ||
        !published->description.empty() || published->number || published->max || published->selected)
        return 6;
    n.sensitive = false;
    n.value.clear();
    n.description.clear();
    for (int count : {100, 1000, 10000}) {
        auto collect = [&] {
            s.begin(viewport, {}, {1, 1});
            for (int i = 0; i < count; ++i) {
                n.id = i + 1;
                s.frame->add(n);
            }
            s.finish();
        };
        collect();
        auto start = std::chrono::steady_clock::now();
        constexpr int samples = 100;
        for (int i = 0; i < samples; ++i)
            collect();
        double ms =
            std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count() /
            samples;
        if (s.snapshot->find(sem::root)->children.size() != size_t(count))
            return 4;
        std::cout << count << " nodes mean_ms " << ms << " samples " << samples << "\n";
    }
    return saved->nodes.size() != 2;
}
