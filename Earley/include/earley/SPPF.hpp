#pragma once

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "earley/Token.hpp"

namespace earley {

enum class NodeKind { Nonterminal, Terminal };

struct Node;

// One possible derivation of a Symbol node: the rule that produced it and
// the child nodes matching its right-hand side, in order (empty for an
// epsilon production). A Symbol node with more than one alternative is an
// ambiguity: the grammar derives that span in more than one way.
struct PackedAlt {
    size_t ruleIndex;
    std::vector<Node*> children;
};

// A node in the Shared Packed Parse Forest.
//  - Nonterminal nodes represent a non-terminal spanning tokens [start, end) and
//    own one PackedAlt per distinct derivation.
//  - Terminal nodes are leaves representing a single matched token at
//    [start, start + 1).
struct Node {
    NodeKind kind;
    std::string symbol; // non-terminal name, or terminal kind
    size_t start;
    size_t end;
    std::vector<PackedAlt> alternatives; // Nonterminal nodes only
    const Token* token = nullptr;        // Terminal nodes only

    bool ambiguous() const { return alternatives.size() > 1; }
};

// Owns every node created while building a forest, plus the root (the
// start symbol's node spanning the whole input), if parsing succeeded.
class Forest {
public:
    Node* root = nullptr;

    Node* makeNode(std::unique_ptr<Node> node) {
        nodes_.push_back(std::move(node));
        return nodes_.back().get();
    }

private:
    std::vector<std::unique_ptr<Node>> nodes_;
};

// True if any Symbol node reachable from `root` has more than one
// alternative, i.e. the input is ambiguous under the grammar.
bool isAmbiguous(const Node* root);

// Counts the number of distinct parse trees represented by the forest
// rooted at `node` (the product-of-sums over packed alternatives).
// Memoized, so this is safe even when the forest shares nodes extensively.
size_t countDerivations(const Node* node);

} // namespace earley
