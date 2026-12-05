#pragma once

#include <string>

#include "earley/Grammar.hpp"

namespace earley {

// Parses a small BNF-like text format into a Grammar:
//
//   # comments start with '#' and run to end of line
//   Sum     -> Sum '+' Product | Product
//   Product -> Product '*' Factor | Factor
//   Factor  -> '(' Sum ')' | 'NUM'
//   Empty   ->
//
// - Bare identifiers (letters/digits/underscore, starting with a letter or
//   underscore) on the right-hand side are non-terminals.
// - Single-quoted strings (e.g. 'NUM', '+') are terminals; the quoted text
//   is the terminal name, matched against Token::kind.
// - Alternatives for the same left-hand side may be separated by '|' on one
//   line and/or spread across multiple lines.
// - A right-hand side with no symbols (nothing between '->' and the next
//   '|' or end of line) denotes an epsilon (empty) production.
// - The start symbol defaults to the left-hand side of the first rule; call
//   Grammar::setStart() afterwards to override it.
//
// Throws GrammarError (with a 1-based line number in the message) on
// malformed input.
Grammar parseGrammar(const std::string& text);

} // namespace earley
