/* The parser driver -- supplied with the exercise.
 *
 * Earley is a library, not a program: something has to feed it the tokens and
 * the grammar, run it, and deal with the result. That plumbing is the same for
 * everybody, so it is written out once, here:
 *
 *     1. drain the scanner into a vector of earley::Token
 *     2. parse the grammar text your parser.cpp defines
 *     3. run the Earley parser over the tokens
 *     4. on failure, report a syntax error and exit
 *     5. on success, extract a parse tree and hand it to your buildProgram()
 *
 * You should not need to change anything in this file.
 *
 * Debugging aid: compile with -DPARSER_DEBUG to get, on stderr, what the parser
 * expected at a syntax error and a warning when your grammar is ambiguous for
 * the input. With -DPARSER_DEBUG=2 the parse tree is printed as well. Nothing
 * is ever added to stdout, so the output of your compiler does not change.
 */

#include <cstdlib>
#include <iostream>
#include <memory>
#include <vector>

#include "earley/EarleyParser.hpp"
#include "earley/GrammarParser.hpp"
#include "earley/ParseTree.hpp"

#include "output.hpp"
#include "parser.hpp"
#include "tokens.hpp"

// Root of the AST (declared in parser.hpp).
std::shared_ptr<ast::Node> program;

// ---------------------------------------------------------------------------
// token codes -> terminal names
// ---------------------------------------------------------------------------
// The grammar matches terminals by name, while scanner.lex returns the token
// codes of tokens.hpp. This is the one place the two are tied together: the
// names below are exactly the terminals you may write, in quotes, in your
// grammar.
//
// Indexed by tokentype, so entry 0 is unused (the enum starts at 1).
static const char *const KIND_NAMES[] = {
    nullptr,
    "VOID", "INT", "BYTE", "BOOL",
    "AND", "OR", "NOT",
    "TRUE", "FALSE",
    "RETURN", "IF", "ELSE", "WHILE", "BREAK", "CONTINUE",
    "SC", "COMMA",
    "LPAREN", "RPAREN", "LBRACE", "RBRACE", "LBRACK", "RBRACK",
    "ASSIGN",
    "EQ", "NE", "GE", "LE", "GT", "LT",
    "ADD", "SUB", "MUL", "DIV",
    "ID", "NUM", "NUM_B", "STRING",
};

static_assert(sizeof(KIND_NAMES) / sizeof(*KIND_NAMES) == TOKENTYPE_COUNT,
              "KIND_NAMES and enum tokentype have drifted apart");

const char *tokenKindName(int token) {
    if (token <= 0 || token >= TOKENTYPE_COUNT) {
        return nullptr;
    }
    return KIND_NAMES[token];
}

int tokenKindCount() {
    return TOKENTYPE_COUNT;
}

std::vector<earley::Token> tokenize() {
    std::vector<earley::Token> tokens;

    // scanner.lex returns a token code from tokens.hpp, and 0 at end of input;
    // its rules for whitespace, newlines and comments do not return at all.
    int code;
    while ((code = yylex()) != 0) {
        const char *kind = tokenKindName(code);
        if (kind == nullptr) {
            std::cerr << "internal error: scanner.lex returned " << code
                      << ", which is not a token code from tokens.hpp" << std::endl;
            std::exit(1);
        }
        earley::Token token;
        token.kind = kind;
        token.value.assign(yytext, yyleng);
        token.location.start.line = yylineno;
        token.location.end.line = yylineno;
        tokens.push_back(std::move(token));
    }

    return tokens;
}

// ---------------------------------------------------------------------------
// parse()
// ---------------------------------------------------------------------------

void parse() {
    std::vector<earley::Token> tokens = tokenize();

    // The line the scanner came to rest on, for an error at end of input.
    const int lineAtEndOfInput = yylineno;

    earley::Grammar grammar = earley::parseGrammar(LANGUAGE_GRAMMAR);
    earley::EarleyParser parser(grammar);
    earley::ParseResult result = parser.parse(tokens);

    if (!result.accepted) {
        // ParseError::position is an index into the token vector, not a line
        // number, so map it back through that token's recorded location. When
        // the parser ran out of input there is no token at that index, and the
        // line the scanner stopped on is reported instead.
        int line = lineAtEndOfInput;
        if (!result.error->atEnd && result.error->position < tokens.size()) {
            line = tokens[result.error->position].location.start.line;
        }
#ifdef PARSER_DEBUG
        std::cerr << "[parser] " << earley::toString(*result.error);
        if (!result.error->atEnd && result.error->position < tokens.size()) {
            const earley::Token &bad = tokens[result.error->position];
            std::cerr << "; found '" << bad.kind << "' (" << bad.value << ")";
        }
        std::cerr << " on line " << line << std::endl;
#endif
        output::errorSyn(line);      // exits
        return;
    }

#ifdef PARSER_DEBUG
    {
        // isAmbiguous() decides; the count is only for the message (for a long
        // ambiguous expression it is astronomically large and wraps around).
        const size_t derivations = earley::countDerivations(result.forest->root);
        if (earley::isAmbiguous(result.forest->root)) {
            std::cerr << "[parser] WARNING: the grammar is ambiguous for this input ("
                      << derivations << " derivations); the tree that gets built is "
                      << "an arbitrary one of them" << std::endl;
        } else {
            std::cerr << "[parser] accepted, 1 derivation" << std::endl;
        }
    }
#endif

    std::unique_ptr<earley::ParseTreeNode> tree =
            earley::extractFirstTree(result.forest->root);
    if (tree == nullptr) {
        std::cerr << "internal error: parse succeeded but no tree could be extracted"
                  << std::endl;
        std::exit(1);
    }

#if defined(PARSER_DEBUG) && PARSER_DEBUG + 0 >= 2
    earley::printTree(*tree, std::cerr);
#endif

    program = buildProgram(*tree);
}
