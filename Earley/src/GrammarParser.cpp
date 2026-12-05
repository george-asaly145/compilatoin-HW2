#include "earley/GrammarParser.hpp"

#include <cctype>
#include <sstream>

namespace earley {

namespace {

bool isIdentStart(char c) { return std::isalpha(static_cast<unsigned char>(c)) || c == '_'; }
bool isIdentChar(char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_'; }

[[noreturn]] void fail(size_t lineNo, const std::string& message) {
    std::ostringstream oss;
    oss << "grammar parse error on line " << lineNo << ": " << message;
    throw GrammarError(oss.str());
}

// Strips a '#' comment that starts outside of a single-quoted terminal.
std::string stripComment(const std::string& line) {
    bool inQuote = false;
    for (size_t i = 0; i < line.size(); ++i) {
        char c = line[i];
        if (c == '\'') {
            inQuote = !inQuote;
        } else if (c == '#' && !inQuote) {
            return line.substr(0, i);
        }
    }
    return line;
}

std::string trim(const std::string& s) {
    size_t begin = s.find_first_not_of(" \t\r\n");
    if (begin == std::string::npos) return "";
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(begin, end - begin + 1);
}

// Splits `text` on top-level '|' characters, ignoring any '|' inside quotes.
std::vector<std::string> splitAlternatives(const std::string& text, size_t lineNo) {
    std::vector<std::string> parts;
    std::string current;
    bool inQuote = false;
    for (char c : text) {
        if (c == '\'') {
            inQuote = !inQuote;
            current += c;
        } else if (c == '|' && !inQuote) {
            parts.push_back(current);
            current.clear();
        } else {
            current += c;
        }
    }
    if (inQuote) {
        fail(lineNo, "unterminated quoted terminal");
    }
    parts.push_back(current);
    return parts;
}

std::vector<Symbol> parseAlternative(const std::string& alt, size_t lineNo) {
    std::vector<Symbol> symbols;
    size_t i = 0;
    size_t n = alt.size();
    while (i < n) {
        char c = alt[i];
        if (std::isspace(static_cast<unsigned char>(c))) {
            ++i;
            continue;
        }
        if (c == '\'') {
            size_t close = alt.find('\'', i + 1);
            if (close == std::string::npos) {
                fail(lineNo, "unterminated quoted terminal");
            }
            std::string name = alt.substr(i + 1, close - i - 1);
            if (name.empty()) {
                fail(lineNo, "empty terminal name ''");
            }
            symbols.push_back(Symbol::terminal(name));
            i = close + 1;
            continue;
        }
        if (isIdentStart(c)) {
            size_t start = i;
            ++i;
            while (i < n && isIdentChar(alt[i])) ++i;
            symbols.push_back(Symbol::nonTerminal(alt.substr(start, i - start)));
            continue;
        }
        fail(lineNo, std::string("unexpected character '") + c + "' in right-hand side");
    }
    return symbols;
}

} // namespace

Grammar parseGrammar(const std::string& text) {
    Grammar grammar;

    std::istringstream stream(text);
    std::string rawLine;
    size_t lineNo = 0;

    while (std::getline(stream, rawLine)) {
        ++lineNo;
        std::string line = trim(stripComment(rawLine));
        if (line.empty()) continue;

        size_t arrow = line.find("->");
        if (arrow == std::string::npos) {
            fail(lineNo, "expected '->' in rule '" + line + "'");
        }

        std::string lhs = trim(line.substr(0, arrow));
        if (lhs.empty()) {
            fail(lineNo, "missing left-hand side non-terminal");
        }
        if (!isIdentStart(lhs[0])) {
            fail(lineNo, "invalid left-hand side name '" + lhs + "'");
        }
        for (char c : lhs) {
            if (!isIdentChar(c)) {
                fail(lineNo, "invalid left-hand side name '" + lhs + "'");
            }
        }

        std::string rhsText = line.substr(arrow + 2);
        for (const std::string& alt : splitAlternatives(rhsText, lineNo)) {
            std::vector<Symbol> symbols = parseAlternative(alt, lineNo);
            grammar.addRule(lhs, std::move(symbols));
        }
    }

    if (grammar.rules().empty()) {
        fail(lineNo == 0 ? 1 : lineNo, "grammar is empty");
    }

    grammar.finalize();
    return grammar;
}

} // namespace earley
