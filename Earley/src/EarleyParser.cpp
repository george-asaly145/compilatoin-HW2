#include "earley/EarleyParser.hpp"

#include <algorithm>
#include <map>
#include <set>
#include <sstream>
#include <tuple>
#include <unordered_set>

namespace earley {

std::string toString(const ParseError& error) {
    std::ostringstream oss;
    if (error.atEnd) {
        oss << "unexpected end of input";
    } else {
        oss << "unexpected token at position " << error.position;
    }
    if (!error.expected.empty()) {
        oss << ", expected one of: ";
        for (size_t i = 0; i < error.expected.size(); ++i) {
            if (i > 0) oss << ", ";
            oss << "'" << error.expected[i] << "'";
        }
    }
    return oss.str();
}

namespace {

// Builds a Shared Packed Parse Forest from a completed Earley chart, using
// the standard chart-driven reconstruction: for a completed item
// (X -> a b c ., origin=i) sitting in column j, recursively split [i,j)
// among a, b, c by consulting the chart for the intermediate items that
// must have existed along the way. Every split that the chart admits is
// kept, so ambiguity in the input shows up as multiple PackedAlt entries
// (or multiple ways to split a rule's suffix) on the resulting nodes.
class SPPFBuilder {
public:
    SPPFBuilder(const Grammar& grammar, const Chart& chart, const std::vector<Token>& tokens)
        : grammar_(grammar), chart_(chart), tokens_(tokens) {}

    std::unique_ptr<Forest> build() {
        auto forest = std::make_unique<Forest>();
        forest_ = forest.get();
        forest_->root = buildSymbolNode(grammar_.start(), 0, tokens_.size());
        return forest;
    }

private:
    const Grammar& grammar_;
    const Chart& chart_;
    const std::vector<Token>& tokens_;
    Forest* forest_ = nullptr;

    using SymbolKey = std::tuple<std::string, size_t, size_t>;   // (name, i, j)
    using SuffixKey = std::tuple<size_t, size_t, size_t, size_t>; // (ruleIndex, dot, i, j)

    std::map<SymbolKey, Node*> symbolMemo_;
    std::map<SuffixKey, std::vector<std::vector<Node*>>> suffixMemo_;
    std::map<size_t, Node*> terminalMemo_;
    std::set<SymbolKey> inProgress_;

    Node* terminalLeaf(size_t k) {
        auto it = terminalMemo_.find(k);
        if (it != terminalMemo_.end()) return it->second;
        auto owned = std::make_unique<Node>();
        owned->kind = NodeKind::Terminal;
        owned->symbol = tokens_[k].kind;
        owned->start = k;
        owned->end = k + 1;
        owned->token = &tokens_[k];
        Node* node = forest_->makeNode(std::move(owned));
        terminalMemo_[k] = node;
        return node;
    }

    // Every way to match rule.rhs[0..dot) over the span [i, j): each entry
    // is an ordered list of `dot` child nodes for that one derivation.
    const std::vector<std::vector<Node*>>& matchSuffix(size_t ruleIndex, size_t dot, size_t i, size_t j) {
        SuffixKey key{ruleIndex, dot, i, j};
        auto it = suffixMemo_.find(key);
        if (it != suffixMemo_.end()) return it->second;

        auto& result = suffixMemo_[key]; // inserted now so recursive lookups see "in progress" as empty

        if (dot == 0) {
            if (i == j) result.push_back({});
            return result;
        }

        const Rule& rule = grammar_.rule(ruleIndex);
        const Symbol& sym = rule.rhs[dot - 1];

        if (sym.isTerminal()) {
            if (j == 0 || i > j - 1) return result;
            size_t k = j - 1;
            if (tokens_[k].kind != sym.name) return result;
            if (!chart_[k].contains(Item{ruleIndex, dot - 1, i})) return result;
            Node* leaf = terminalLeaf(k);
            for (const auto& prefix : matchSuffix(ruleIndex, dot - 1, i, k)) {
                std::vector<Node*> way = prefix;
                way.push_back(leaf);
                result.push_back(std::move(way));
            }
        } else {
            for (size_t k = i; k <= j; ++k) {
                if (!chart_[k].contains(Item{ruleIndex, dot - 1, i})) continue;
                Node* symNode = buildSymbolNode(sym.name, k, j);
                if (symNode == nullptr) continue;
                for (const auto& prefix : matchSuffix(ruleIndex, dot - 1, i, k)) {
                    std::vector<Node*> way = prefix;
                    way.push_back(symNode);
                    result.push_back(std::move(way));
                }
            }
        }
        return result;
    }

    // Returns the (memoized, shared) Symbol node for `name` over [i, j), or
    // nullptr if the chart shows no rule for `name` completes over exactly
    // that span.
    Node* buildSymbolNode(const std::string& name, size_t i, size_t j) {
        SymbolKey key{name, i, j};
        auto memoIt = symbolMemo_.find(key);
        if (memoIt != symbolMemo_.end()) return memoIt->second;

        std::vector<size_t> matchingRules;
        for (size_t ruleIndex : grammar_.rulesFor(name)) {
            const Rule& rule = grammar_.rule(ruleIndex);
            if (chart_[j].contains(Item{ruleIndex, rule.rhs.size(), i})) {
                matchingRules.push_back(ruleIndex);
            }
        }
        if (matchingRules.empty()) {
            symbolMemo_[key] = nullptr;
            return nullptr;
        }

        if (inProgress_.count(key)) {
            // A cyclic derivation (e.g. hidden left recursion collapsing to
            // an empty span). Not fully supported; break the cycle instead
            // of recursing forever. Not memoized, so the outer call still
            // completes using whichever other splits are acyclic.
            return nullptr;
        }
        inProgress_.insert(key);

        auto owned = std::make_unique<Node>();
        owned->kind = NodeKind::Nonterminal;
        owned->symbol = name;
        owned->start = i;
        owned->end = j;
        Node* node = forest_->makeNode(std::move(owned));
        symbolMemo_[key] = node;

        for (size_t ruleIndex : matchingRules) {
            size_t len = grammar_.rule(ruleIndex).rhs.size();
            for (const auto& way : matchSuffix(ruleIndex, len, i, j)) {
                node->alternatives.push_back(PackedAlt{ruleIndex, way});
            }
        }

        inProgress_.erase(key);
        return node;
    }
};

} // namespace

ParseResult EarleyParser::parse(const std::vector<Token>& tokens) const {
    size_t n = tokens.size();
    ParseResult result(n + 1);
    Chart& chart = result.chart;

    for (size_t ruleIdx : grammar_.rulesFor(grammar_.start())) {
        chart[0].add(Item{ruleIdx, 0, 0});
    }

    bool haveError = false;
    size_t errorPos = 0;
    std::unordered_set<std::string> expectedAtError;

    auto recordExpectation = [&](size_t pos, const std::string& terminalName) {
        if (!haveError || pos > errorPos) {
            errorPos = pos;
            expectedAtError.clear();
            haveError = true;
        }
        if (pos == errorPos) {
            expectedAtError.insert(terminalName);
        }
    };

    for (size_t i = 0; i <= n; ++i) {
        Column& col = chart[i];
        for (size_t idx = 0; idx < col.items().size(); ++idx) {
            Item item = col.items()[idx];
            const Rule& rule = grammar_.rule(item.ruleIndex);

            if (item.dot < rule.rhs.size()) {
                const Symbol& sym = rule.rhs[item.dot];
                if (sym.isNonTerminal()) {
                    for (size_t predIdx : grammar_.rulesFor(sym.name)) {
                        col.add(Item{predIdx, 0, i});
                    }
                    // Aycock & Horspool's nullable fix: advance straight
                    // past a nullable non-terminal instead of relying on a
                    // same-column completion to discover it later.
                    if (grammar_.isNullable(sym.name)) {
                        col.add(Item{item.ruleIndex, item.dot + 1, item.origin});
                    }
                } else {
                    if (i < n && tokens[i].kind == sym.name) {
                        chart[i + 1].add(Item{item.ruleIndex, item.dot + 1, item.origin});
                    } else {
                        recordExpectation(i, sym.name);
                    }
                }
            } else {
                Column& originCol = chart[item.origin];
                for (size_t j = 0; j < originCol.items().size(); ++j) {
                    Item item2 = originCol.items()[j];
                    const Rule& rule2 = grammar_.rule(item2.ruleIndex);
                    if (item2.dot < rule2.rhs.size() && rule2.rhs[item2.dot].isNonTerminal() &&
                        rule2.rhs[item2.dot].name == rule.lhs) {
                        col.add(Item{item2.ruleIndex, item2.dot + 1, item2.origin});
                    }
                }
            }
        }
    }

    bool accepted = false;
    for (const Item& item : chart[n].items()) {
        const Rule& rule = grammar_.rule(item.ruleIndex);
        if (rule.lhs == grammar_.start() && item.dot == rule.rhs.size() && item.origin == 0) {
            accepted = true;
            break;
        }
    }
    result.accepted = accepted;

    if (accepted) {
        SPPFBuilder builder(grammar_, chart, tokens);
        result.forest = builder.build();
    } else {
        ParseError err;
        err.position = haveError ? errorPos : 0;
        err.atEnd = err.position == n;
        err.expected.assign(expectedAtError.begin(), expectedAtError.end());
        std::sort(err.expected.begin(), err.expected.end());
        result.error = err;
    }

    return result;
}

} // namespace earley
