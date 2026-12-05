#include "earley/ParseTree.hpp"

#include <stdexcept>
#include <unordered_set>

namespace earley {

// PathTracker: introduces a visited set of SPPF nodes along a path
// (identifying nodes by address is sufficient)
using PathTracker = std::unordered_set<const Node*>;

std::unique_ptr<ParseTreeNode> extractFirstTreeAux(const Node* sppfNode, PathTracker& current_path) {
    if (sppfNode == nullptr) {
        throw std::invalid_argument("extractFirstTree: null SPPF node");
    }

    if (current_path.find(sppfNode) != current_path.end())
        return nullptr;  // cycle detected

    auto node = std::make_unique<ParseTreeNode>();

    if (sppfNode->kind == NodeKind::Terminal) {
        node->isLeaf = true;
        node->label = sppfNode->symbol;
        node->token = *sppfNode->token;
        return node;
    }

    node->isLeaf = false;
    node->label = sppfNode->symbol;
    if (!sppfNode->alternatives.empty()) {
        bool ok = false;
        current_path.insert(sppfNode);

        // Break after the first alternative that produces a valid sequence
        // (i.e. no nulls)
        for (const PackedAlt& chosen : sppfNode->alternatives) {
            ok = true;
            for (const Node* child : chosen.children) {
                auto subtree = extractFirstTreeAux(child, current_path);
                if (subtree == nullptr) { ok = false; node->children.clear(); break; }
                else node->children.push_back(std::move(subtree));
            }
            if (ok) break;
        }

        current_path.erase(sppfNode);
        if (!ok) return nullptr;
    }
    return node;
}

std::unique_ptr<ParseTreeNode> extractFirstTree(const Node* sppfNode) {
    PathTracker path;
    return extractFirstTreeAux(sppfNode, path);
}

void printTree(const ParseTreeNode& node, std::ostream& out, int indent) {
    for (int i = 0; i < indent; ++i) out << "  ";
    if (node.isLeaf) {
        out << node.label << " '" << node.token.value << "'\n";
    } else {
        out << node.label << "\n";
        for (const auto& child : node.children) {
            printTree(*child, out, indent + 1);
        }
    }
}

} // namespace earley
