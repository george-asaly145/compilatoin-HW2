#ifndef PARSER_HPP
#define PARSER_HPP

#include <memory>

#include "earley/ParseTree.hpp"
#include "nodes.hpp"

/* The contract between the supplied driver and the one file you write.
 *
 * parser_driver.cpp (supplied) runs the scanner and the Earley parser.
 * parser.cpp (yours) says what the language looks like -- the grammar -- and
 * what to build from a program written in it -- the AST.
 */

// Root of the AST. Set by parse(), used by the rest of the compiler.
extern std::shared_ptr<ast::Node> program;

// ---------------------------------------------------------------- supplied
// Runs the scanner to completion, parses the token stream with Earley, and
// hands the resulting parse tree to buildProgram() below, leaving the result
// in `program`. Reports a syntax error through output::errorSyn and exits if
// the input does not parse.
//
// Implemented in parser_driver.cpp. You do not need to change it.
void parse();

// ------------------------------------------------------- you write these
// The grammar of the language, in the text format earley::parseGrammar()
// accepts (see Earley/include/earley/GrammarParser.hpp).
extern const char *const LANGUAGE_GRAMMAR;

// Turns the finished parse tree into the ast:: tree, and returns its root.
// `root` is the node of the grammar's start symbol.
std::shared_ptr<ast::Node> buildProgram(const earley::ParseTreeNode &root);

#endif //PARSER_HPP
