#pragma once

#include <cstddef>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

namespace earley {

enum class SymbolKind { Terminal, NonTerminal };

// A symbol appearing on the right-hand side of a rule. Terminals are
// matched against Token::kind; non-terminals reference another rule's lhs.
struct Symbol {
    SymbolKind kind;
    std::string name;

    static Symbol terminal(std::string name) { return Symbol{SymbolKind::Terminal, std::move(name)}; }
    static Symbol nonTerminal(std::string name) { return Symbol{SymbolKind::NonTerminal, std::move(name)}; }

    bool isTerminal() const { return kind == SymbolKind::Terminal; }
    bool isNonTerminal() const { return kind == SymbolKind::NonTerminal; }

    bool operator==(const Symbol& other) const { return kind == other.kind && name == other.name; }
};

// A single production: lhs -> rhs[0] rhs[1] ... rhs[n-1]
// An empty rhs represents an epsilon (nullable) production.
struct Rule {
    std::string lhs;
    std::vector<Symbol> rhs;
};

class GrammarError : public std::runtime_error {
public:
    explicit GrammarError(const std::string& message) : std::runtime_error(message) {}
};

// A context-free grammar: a set of rules plus a designated start symbol.
class Grammar {
public:
    size_t addRule(const std::string& lhs, std::vector<Symbol> rhs);

    void setStart(const std::string& name) { start_ = name; }
    const std::string& start() const { return start_; }

    const std::vector<Rule>& rules() const { return rules_; }
    const Rule& rule(size_t index) const { return rules_.at(index); }

    // Indices of every rule whose lhs equals `name`, in declaration order.
    const std::vector<size_t>& rulesFor(const std::string& name) const;

    bool isNonTerminal(const std::string& name) const { return byLhs_.count(name) != 0; }

    // Finalizes derived data (nullable set). Must be called (or implicitly
    // happens on first use) before parsing; addRule() invalidates it again.
    void finalize() const;

    bool isNullable(const std::string& nonTerminal) const;

private:
    std::vector<Rule> rules_;
    std::string start_;
    std::unordered_map<std::string, std::vector<size_t>> byLhs_;

    mutable bool finalized_ = false;
    mutable std::unordered_map<std::string, bool> nullable_;

    static const std::vector<size_t> kEmptyIndices;
};

} // namespace earley
