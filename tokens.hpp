#ifndef TOKENS_HPP
#define TOKENS_HPP

/* The token codes the scanner returns -- carried forward from hw1.
 *
 * hw1 handed you this enum and a scanner that does `return VOID;`. Nothing
 * about that changes for hw2: the scanner still returns these codes, and this
 * enum stays the single place a token kind is named in C++.
 *
 * The one change hw2 needs is granularity. hw1 lumped the operators into two
 * codes, BINOP and RELOP, because printing them was all it had to do. The hw2
 * grammar has a precedence level per operator, so each one needs its own
 * terminal: ADD, SUB, MUL, DIV and EQ, NE, GE, LE, GT, LT below.
 *
 * COMMENT is also gone: hw1 printed comments, hw2 discards them. LBRACK and
 * RBRACK are new: the language of hw2 has arrays.
 */
enum tokentype {
    VOID = 1,
    INT,
    BYTE,
    BOOL,
    AND,
    OR,
    NOT,
    TRUE,
    FALSE,
    RETURN,
    IF,
    ELSE,
    WHILE,
    BREAK,
    CONTINUE,
    SC,
    COMMA,
    LPAREN,
    RPAREN,
    LBRACE,
    RBRACE,
    LBRACK,
    RBRACK,
    ASSIGN,
    /* hw1 returned a single RELOP here */
    EQ,
    NE,
    GE,
    LE,
    GT,
    LT,
    /* hw1 returned a single BINOP here */
    ADD,
    SUB,
    MUL,
    DIV,
    ID,
    NUM,
    NUM_B,
    STRING,

    TOKENTYPE_COUNT
};

extern int yylineno;
extern char *yytext;
extern int yyleng;

extern int yylex();

#endif //TOKENS_HPP
