#pragma once

#include <memory>
#include <ostream>
#include <string>
#include <vector>

#include "earley/SPPF.hpp"
#include "earley/Token.hpp"

namespace earley {

// A single concrete parse tree (as opposed to the ambiguity-aware SPPF).
struct ParseTreeNode {
    bool isLeaf = false;
    std::string label; // non-terminal name, or terminal kind if a leaf
    Token token;        // valid only if isLeaf
    std::vector<std::unique_ptr<ParseTreeNode>> children;
};

// Extracts one concrete parse tree from an SPPF node by taking its first
// alternative at every ambiguous choice point. For an unambiguous
// derivation this is *the* parse tree; for an ambiguous one it is simply
// one of the valid trees.
std::unique_ptr<ParseTreeNode> extractFirstTree(const Node* sppfNode);

// Pretty-prints a parse tree as an indented outline.
void printTree(const ParseTreeNode& node, std::ostream& out, int indent = 0);

} // namespace earley
