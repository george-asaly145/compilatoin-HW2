#pragma once

#include <cstddef>
#include <functional>
#include <ostream>
#include <unordered_set>
#include <vector>

#include "earley/Grammar.hpp"

namespace earley {

// An Earley item: "rule `ruleIndex`, dot before rhs[dot], started at column
// `origin`". dot == rule.rhs.size() means the item is complete.
struct Item {
    size_t ruleIndex;
    size_t dot;
    size_t origin;

    bool operator==(const Item& other) const {
        return ruleIndex == other.ruleIndex && dot == other.dot && origin == other.origin;
    }
};

struct ItemHash {
    size_t operator()(const Item& item) const {
        size_t h = std::hash<size_t>()(item.ruleIndex);
        h = h * 31 + std::hash<size_t>()(item.dot);
        h = h * 31 + std::hash<size_t>()(item.origin);
        return h;
    }
};

// One Earley state set S[i]. Items are kept in discovery order (needed for
// the index-based work-list loop that grows the set while iterating it) and
// mirrored into a hash set for O(1) membership tests.
class Column {
public:
    // Returns true if the item was newly added (false if it was a duplicate).
    bool add(const Item& item);

    const std::vector<Item>& items() const { return items_; }
    bool contains(const Item& item) const { return seen_.count(item) != 0; }
    size_t size() const { return items_.size(); }

private:
    std::vector<Item> items_;
    std::unordered_set<Item, ItemHash> seen_;
};

// The full Earley table: one Column per input position, 0..n (n = number of
// tokens), i.e. n+1 columns.
class Chart {
public:
    explicit Chart(size_t numColumns) : columns_(numColumns) {}

    Column& operator[](size_t i) { return columns_[i]; }
    const Column& operator[](size_t i) const { return columns_[i]; }
    size_t numColumns() const { return columns_.size(); }

private:
    std::vector<Column> columns_;
};

// Pretty-prints the full Earley table, e.g.:
//   S0:
//     Sum -> . Sum '+' Product   (origin 0)
//     ...
void printTable(const Grammar& grammar, const Chart& chart, std::ostream& out);

// Renders a single item as "Lhs -> a . b c   (origin k)".
std::string itemToString(const Grammar& grammar, const Item& item);

} // namespace earley
