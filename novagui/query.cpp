#include "models.h"
#include <mutex>
#include <thread>
#include <condition_variable>
#include <optional>
namespace tinygui::ui {
struct AsyncQuery::Impl {
    struct Key {
        const void *owner;
        size_t rows;
        uint64_t revision;
        int column;
        bool descending;
        std::string filter;
        bool operator==(const Key &) const = default;
    };
    struct Job {
        Key key;
        Model model;
        Table::StopToken stop;
    };
    std::mutex mutex;
    std::condition_variable cv;
    Table::StopSource cancel;
    std::optional<Key> requested;
    std::optional<Job> next;
    std::optional<Table> result;
    std::exception_ptr failure;
    bool quitting = false, running = false;
    std::thread worker;
    Impl() : worker([this] { run(); }) {}
    ~Impl() {
        {
            std::lock_guard lock(mutex);
            quitting = true;
            cancel.request_stop();
        }
        cv.notify_one();
        worker.join();
    }
    void run() {
        std::unique_lock lock(mutex);
        for (;;) {
            cv.wait(lock, [&] { return quitting || next.has_value(); });
            if (quitting)
                return;
            auto job = std::move(*next);
            next.reset();
            lock.unlock();
            Table tmp;
            tmp.column = job.key.column;
            tmp.descending = job.key.descending;
            std::exception_ptr error;
            try {
                tmp.build(job.model, job.key.filter, job.stop);
            } catch (const Table::Cancelled &) {
            } catch (...) {
                error = std::current_exception();
            }
            lock.lock();
            if (!job.stop.stop_requested()) {
                result = std::move(tmp);
                failure = error;
                running = false;
            }
        }
    }
};
AsyncQuery::AsyncQuery() : impl(std::make_unique<Impl>()) {}
AsyncQuery::~AsyncQuery() = default;
void AsyncQuery::cancel() {
    auto &p = *impl;
    std::lock_guard lock(p.mutex);
    p.cancel.request_stop();
    p.requested.reset();
    p.next.reset();
    p.result.reset();
    p.running = false;
    p.failure = {};
}
bool AsyncQuery::busy() const {
    std::lock_guard lock(impl->mutex);
    return impl->running;
}
bool AsyncQuery::refresh(Table &t, const Model &m, std::string_view filter) {
    auto &p = *impl;
    auto owner = m.identity ? m.identity : &m;
    Impl::Key k{owner, m.rows, m.revision, t.column, t.descending, std::string(filter)};
    std::lock_guard lock(p.mutex);
    if (p.requested != k) {
        p.cancel.request_stop();
        p.cancel = Table::StopSource{};
        p.result.reset();
        p.failure = {};
        p.next.reset();
        p.requested = k;
        if (t.column < 0 && filter.empty()) {
            p.running = false;
            t.refresh(m);
            return true;
        }
        if (t.source != owner || t.rows != m.rows || t.revision != m.revision) {
            t.selection.clear();
            t.order.clear();
            t.rows = 0;
            t.indexed = false;
            t.source = nullptr;
        }
        auto model = m;
        model.identity = owner;
        p.next.emplace(Impl::Job{std::move(k), std::move(model), p.cancel.get_token()});
        p.running = true;
        p.cv.notify_one();
    }
    if (p.failure)
        std::rethrow_exception(p.failure);
    if (!p.result)
        return false;
    auto &ready = *p.result;
    ready.selection = std::move(t.selection);
    ready.widths = std::move(t.widths);
    ready.multiple = t.multiple;
    t = std::move(ready);
    p.result.reset();
    return true;
}
} // namespace tinygui::ui
