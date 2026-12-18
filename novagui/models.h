#pragma once
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <functional>
#include <numeric>
#include <set>
#include <span>
#include <string>
#include <string_view>
#include <vector>
#include <version>
#if defined(__cpp_lib_jthread)
#include <stop_token>
#else
#include <atomic>
#endif
#include <memory>
namespace tinygui::ui {
inline bool matchesText(std::string_view value, std::string_view query) {
    return query.empty() || std::search(value.begin(), value.end(), query.begin(), query.end(),
                                        [](unsigned char a, unsigned char b) {
                                            return std::tolower(a) == std::tolower(b);
                                        }) != value.end();
}
struct Model {
    size_t rows = 0;
    std::span<const std::string_view> headers;
    // Views refer to storage owned by the model provider.
    std::function<std::string_view(size_t, size_t)> cell;
    std::uint64_t revision = 0;
    std::function<bool(size_t, size_t, size_t)> less{};
    // Optional stable identity for a view reconstructed each frame.
    const void *identity = nullptr;
};
struct Table {
    std::vector<size_t> order;
    std::vector<float> widths;
    std::set<size_t> selection;
    size_t cursor = 0;
    int column = -1;
    bool descending = false, multiple = true;
    float scroll = 0;
    size_t visible = 0;
    void sort(int col) {
        descending = column == col ? !descending : false;
        column = col;
    }
    void refresh(const Model &m, std::string_view filter = {}) { build(m, filter, {}); }

  private:
    friend class AsyncQuery;
    struct Cancelled {};
#if defined(__cpp_lib_jthread)
    using StopToken = std::stop_token;
    using StopSource = std::stop_source;
#else
    // Each submitted job retains its own flag even after the next request starts.
    struct StopToken {
        std::shared_ptr<std::atomic_bool> flag;
        bool stop_requested() const { return flag && flag->load(std::memory_order_relaxed); }
    };
    struct StopSource {
        StopToken token{std::make_shared<std::atomic_bool>(false)};
        StopToken get_token() const { return token; }
        void request_stop() { token.flag->store(true, std::memory_order_relaxed); }
    };
#endif
    void build(const Model &m, std::string_view filter, StopToken stop) {
        if (column >= int(m.headers.size()))
            column = -1;
        const void *owner = m.identity ? m.identity : &m;
        if (source == owner && revision == m.revision && rows == m.rows && filter == query &&
            column == sorted && descending == reverse)
            return;
        if (source != owner || revision != m.revision || rows != m.rows)
            selection.clear();
        // Only cache a completed index. A provider can throw during filtering or sorting.
        source = nullptr;
        revision = m.revision;
        rows = m.rows;
        query = filter;
        sorted = column;
        reverse = descending;
        cursor = 0;
        scroll = 0;
        order.clear();
        indexed = column >= 0 || !filter.empty();
        if (!indexed) {
            source = owner;
            return;
        }
        for (size_t i = 0; i < m.rows; ++i) {
            if (stop.stop_requested())
                throw Cancelled{};
            bool match = query.empty();
            for (size_t j = 0; !match && j < m.headers.size(); ++j)
                match = matchesText(m.cell(i, j), query);
            if (match)
                order.push_back(i);
        }
        if (column >= 0)
            std::stable_sort(order.begin(), order.end(), [&](size_t a, size_t b) {
                if (stop.stop_requested())
                    throw Cancelled{};
                if (descending)
                    std::swap(a, b);
                return m.less ? m.less(a, b, column) : m.cell(a, column) < m.cell(b, column);
            });
        source = owner;
    }

  public:
    size_t count() const { return indexed ? order.size() : rows; }
    size_t row(size_t i) const { return indexed ? order.at(i) : i; }
    void select(size_t index, bool additive = false, bool range = false) {
        if (index >= count())
            return;
        if (!multiple || !additive)
            selection.clear();
        if (multiple && range) {
            for (size_t j = std::min(cursor, index); j <= std::max(cursor, index); ++j)
                selection.insert(row(j));
        } else if (!additive || !multiple || !selection.erase(row(index)))
            selection.insert(row(index));
        cursor = index;
    }

  private:
    const void *source = nullptr;
    size_t rows = 0;
    std::uint64_t revision = 0;
    int sorted = -1;
    bool reverse = false, indexed = false;
    std::string query;
};
// Keep referenced data immutable and alive until this object is destroyed.
// A new request supersedes both the running job and any queued result.
class AsyncQuery {
    struct Impl;
    std::unique_ptr<Impl> impl;

  public:
    AsyncQuery();
    ~AsyncQuery();
    bool refresh(Table &, const Model &, std::string_view filter = {});
    void cancel();
    bool busy() const;
};
struct TreeNode {
    std::string_view label;
    unsigned depth;
};
struct TreeView {
    Table list;
    std::set<size_t> expanded;
    std::vector<size_t> indices;
};
} // namespace tinygui::ui
