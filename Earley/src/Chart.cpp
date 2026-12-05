#include "earley/Chart.hpp"

namespace earley {

bool Column::add(const Item& item) {
    if (seen_.count(item)) return false;
    seen_.insert(item);
    items_.push_back(item);
    return true;
}

std::string itemToString(const Grammar& grammar, const Item& item) {
    const Rule& rule = grammar.rule(item.ruleIndex);
    std::string out = rule.lhs + " ->";
    for (size_t i = 0; i < rule.rhs.size(); ++i) {
        out += (i == item.dot) ? (i == 0 ? " •" : "•") : " ";
        const Symbol& sym = rule.rhs[i];
        out += sym.isTerminal() ? ("'" + sym.name + "'") : sym.name;
    }
    if (item.dot == rule.rhs.size()) {
        out += "•";
    }
    out += "   (origin " + std::to_string(item.origin) + ")";
    return out;
}

void printTable(const Grammar& grammar, const Chart& chart, std::ostream& out) {
    for (size_t i = 0; i < chart.numColumns(); ++i) {
        out << "S" << i << ":\n";
        for (const Item& item : chart[i].items()) {
            out << "  " << itemToString(grammar, item) << "\n";
        }
    }
}

} // namespace earley
