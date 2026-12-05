#include "earley/Grammar.hpp"

namespace earley {

const std::vector<size_t> Grammar::kEmptyIndices;

size_t Grammar::addRule(const std::string& lhs, std::vector<Symbol> rhs) {
    size_t index = rules_.size();
    rules_.push_back(Rule{lhs, std::move(rhs)});
    byLhs_[lhs].push_back(index);
    if (start_.empty()) {
        start_ = lhs;
    }
    finalized_ = false;
    return index;
}

const std::vector<size_t>& Grammar::rulesFor(const std::string& name) const {
    auto it = byLhs_.find(name);
    if (it == byLhs_.end()) {
        return kEmptyIndices;
    }
    return it->second;
}

void Grammar::finalize() const {
    if (finalized_) return;

    for (const auto& [name, indices] : byLhs_) {
        nullable_[name] = false;
    }

    bool changed = true;
    while (changed) {
        changed = false;
        for (const auto& rule : rules_) {
            if (nullable_[rule.lhs]) continue;
            bool allNullable = true;
            for (const auto& sym : rule.rhs) {
                if (sym.isTerminal() || !nullable_[sym.name]) {
                    allNullable = false;
                    break;
                }
            }
            if (allNullable) {
                nullable_[rule.lhs] = true;
                changed = true;
            }
        }
    }

    finalized_ = true;
}

bool Grammar::isNullable(const std::string& nonTerminal) const {
    finalize();
    auto it = nullable_.find(nonTerminal);
    return it != nullable_.end() && it->second;
}

} // namespace earley
