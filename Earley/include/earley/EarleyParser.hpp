#pragma once

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "earley/Chart.hpp"
#include "earley/Grammar.hpp"
#include "earley/SPPF.hpp"
#include "earley/Token.hpp"

namespace earley {

// Describes why parsing failed: the furthest input position the parser
// managed to reach, and which terminal kinds would have been accepted
// there.
struct ParseError {
    size_t position = 0;
    std::vector<std::string> expected;
    bool atEnd = false;
};

std::string toString(const ParseError& error);

struct ParseResult {
    explicit ParseResult(size_t numColumns) : chart(numColumns) {}

    bool accepted = false;
    Chart chart;
    std::unique_ptr<Forest> forest;    // non-null iff accepted
    std::optional<ParseError> error;   // set iff !accepted
};

// A from-scratch Earley parser: builds the full Earley table for a token
// sequence against a Grammar, and, on success, a Shared Packed Parse Forest
// (SPPF) capturing every derivation (there may be more than one if the
// grammar is ambiguous for that input).
class EarleyParser {
public:
    explicit EarleyParser(const Grammar& grammar) : grammar_(grammar) { grammar_.finalize(); }

    ParseResult parse(const std::vector<Token>& tokens) const;

private:
    const Grammar& grammar_;
};

} // namespace earley
