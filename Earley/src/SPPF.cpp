#include "earley/SPPF.hpp"

#include <unordered_set>

namespace earley {

namespace {

bool isAmbiguousImpl(const Node* node, std::unordered_set<const Node*>& visited) {
    if (node == nullptr) return false;
    if (node->kind != NodeKind::Nonterminal) return false;
    if (!visited.insert(node).second) return false; // already checked (shared node)

    if (node->alternatives.size() > 1) return true;
    for (const PackedAlt& alt : node->alternatives) {
        for (const Node* child : alt.children) {
            if (isAmbiguousImpl(child, visited)) return true;
        }
    }
    return false;
}

size_t countDerivationsImpl(const Node* node, std::unordered_map<const Node*, size_t>& memo) {
    if (node == nullptr) return 1;
    if (node->kind != NodeKind::Nonterminal) return 1;

    auto it = memo.find(node);
    if (it != memo.end()) return it->second;

    // Guard against cycles (a nonterminal deriving itself over an empty
    // span): treat a node re-entered while still being computed as
    // contributing a single derivation rather than recursing forever.
    memo[node] = 1;

    size_t total = 0;
    for (const PackedAlt& alt : node->alternatives) {
        size_t product = 1;
        for (const Node* child : alt.children) {
            product *= countDerivationsImpl(child, memo);
        }
        total += product;
    }
    if (total == 0) total = 1;

    memo[node] = total;
    return total;
}

} // namespace

bool isAmbiguous(const Node* root) {
    std::unordered_set<const Node*> visited;
    return isAmbiguousImpl(root, visited);
}

size_t countDerivations(const Node* node) {
    std::unordered_map<const Node*, size_t> memo;
    return countDerivationsImpl(node, memo);
}

} // namespace earley
