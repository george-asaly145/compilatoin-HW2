/* parser.cpp -- the file you write in this exercise (besides scanner.lex).
 *
 * It holds two things:
 *
 *   1. the grammar of the language, as text
 *   2. the code that builds the AST from the parse tree of a program
 *
 * The Earley library itself (Earley/) and the code that runs it
 * (parser_driver.cpp) are supplied; you do not need to change them.
 */

#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>

#include "nodes.hpp"
#include "output.hpp"
#include "parser.hpp"

using earley::ParseTreeNode;

// ast::Node's constructor records the current value of yylineno as the node's
// line. Set it before constructing a node (see the tutorial slides).
extern int yylineno;

// ===========================================================================
// 1. the grammar
// ===========================================================================
//
// One rule per line:  Lhs -> Rhs1 'TERMINAL' Rhs2
// Terminals are written in single quotes, and their names are the ones in the
// KIND_NAMES table of parser_driver.cpp. The start symbol is the left-hand
// side of the first rule. '#' starts a comment.

const char *const LANGUAGE_GRAMMAR = R"GRAMMAR(
Program     -> Funcs

Funcs       ->

Funcs -> FuncDecl Funcs
FuncDecl -> RetType 'ID' 'LPAREN' Formals 'RPAREN' 'LBRACE' Statements 'RBRACE'

RetType -> Type
RetType -> 'VOID'
Formals ->

Formals -> FormalsList
FormalsList -> FormalDecl
FormalsList -> FormalDecl 'COMMA' FormalsList
FormalDecl -> Type 'ID'

Statements -> Statement
Statements -> Statements Statement

Statement -> Matched
Statement -> Open


Matched -> 'LBRACE' Statements 'RBRACE'
Matched -> Type 'ID' 'SC'
Matched -> Type 'ID' 'ASSIGN' Exp 'SC'
Matched -> 'ID' 'ASSIGN' Exp 'SC'
Matched -> 'ID' 'LBRACK' Exp 'RBRACK' 'ASSIGN' Exp 'SC'
Matched -> Type 'ID' 'LBRACK' Exp 'RBRACK' 'SC'
Matched -> Call 'SC'
Matched -> 'RETURN' 'SC'
Matched -> 'RETURN' Exp 'SC'
Matched -> 'BREAK' 'SC'
Matched -> 'CONTINUE' 'SC'

Matched -> 'IF' 'LPAREN' Exp 'RPAREN' Matched 'ELSE' Matched
Matched -> 'WHILE' 'LPAREN' Exp 'RPAREN' Matched


Open -> 'IF' 'LPAREN' Exp 'RPAREN' Statement
Open -> 'IF' 'LPAREN' Exp 'RPAREN' Matched 'ELSE' Open
Open -> 'WHILE' 'LPAREN' Exp 'RPAREN' Open

Call -> 'ID' 'LPAREN' ExpList 'RPAREN'
Call -> 'ID' 'LPAREN' 'RPAREN'

ExpList -> Exp
ExpList -> Exp 'COMMA' ExpList

Type -> 'INT'
Type -> 'BYTE'
Type -> 'BOOL'

Factor -> 'LPAREN' Exp 'RPAREN'
Factor -> 'ID' 'LBRACK' Exp 'RBRACK'
AddExp -> AddExp 'ADD' Term
AddExp -> AddExp 'SUB' Term

Exp -> AndExp
AndExp -> EqualityExp
EqualityExp -> RelExp
RelExp -> AddExp
AddExp -> Term
Term -> Unary
Unary -> Factor

Term -> Term 'MUL' Unary
Term -> Term 'DIV' Unary

Factor -> 'NUM'
Factor -> 'ID'
Factor -> Call
Factor -> 'NUM_B'
Factor -> 'STRING'
Factor -> 'TRUE'
Factor -> 'FALSE'
Unary -> 'NOT' Unary
AndExp -> AndExp 'AND' EqualityExp
Exp -> Exp 'OR' AndExp
EqualityExp -> EqualityExp 'EQ' RelExp
EqualityExp -> EqualityExp 'NE' RelExp
RelExp -> RelExp 'GE' AddExp
RelExp -> RelExp 'LE' AddExp
RelExp -> RelExp 'GT' AddExp
RelExp -> RelExp 'LT' AddExp
Unary -> 'LPAREN' Type 'RPAREN' Unary

# TODO: the rest of the grammar
)GRAMMAR";

// ===========================================================================
// 2. building the AST
// ===========================================================================

namespace {

    // The i-th symbol (counting from 0) of the right-hand side of the rule that
    // produced `n`.
    const ParseTreeNode &child(const ParseTreeNode &n, size_t i) {
        return *n.children[i];
    }

    std::shared_ptr<ast::Exp> buildExp(const ParseTreeNode &n);
    std::shared_ptr<ast::Statement> buildStatement(const ParseTreeNode &n);
    std::shared_ptr<ast::Statements> buildStatements(const ParseTreeNode &n);

    std::shared_ptr<ast::PrimitiveType> buildType(const ParseTreeNode &n) {
        const ParseTreeNode &tok = child(n, 0);
        yylineno = tok.token.location.start.line;
        if (tok.label == "INT") {
            return std::make_shared<ast::PrimitiveType>(ast::BuiltInType::INT);
        } else if (tok.label == "BYTE") {
            return std::make_shared<ast::PrimitiveType>(ast::BuiltInType::BYTE);
        } else {
            return std::make_shared<ast::PrimitiveType>(ast::BuiltInType::BOOL);
        }
    }

    std::shared_ptr<ast::PrimitiveType> buildRetType(const ParseTreeNode &n) {
        const ParseTreeNode &first = child(n, 0);
        if (first.isLeaf) {
            yylineno = first.token.location.start.line;
            return std::make_shared<ast::PrimitiveType>(ast::BuiltInType::VOID);
        }
        return buildType(first);
    }

    std::shared_ptr<ast::ExpList> buildExpList(const ParseTreeNode &n) {
        auto exp = buildExp(child(n, 0));
        if (n.children.size() == 1) {
            return std::make_shared<ast::ExpList>(exp);
        }
        auto rest = buildExpList(child(n, 2));
        rest->push_front(exp);
        return rest;
    }

    std::shared_ptr<ast::Call> buildCall(const ParseTreeNode &n) {
        const ParseTreeNode &idNode = child(n, 0);
        yylineno = idNode.token.location.start.line;
        auto id = std::make_shared<ast::ID>(idNode.token.value.c_str());

        if (n.children.size() == 3) {
            yylineno = id->line;
            return std::make_shared<ast::Call>(id);
        }
        auto args = buildExpList(child(n, 2));
        yylineno = id->line;
        return std::make_shared<ast::Call>(id, args);
    }

    std::shared_ptr<ast::Exp> buildExp(const ParseTreeNode &n) {
        if (n.children.size() == 1) {
            const ParseTreeNode &only = child(n, 0);
            if (only.isLeaf) {
                yylineno = only.token.location.start.line;
                if (only.label == "NUM") {
                    return std::make_shared<ast::Num>(only.token.value.c_str());
                } else if (only.label == "NUM_B") {
                    return std::make_shared<ast::NumB>(only.token.value.c_str());
                } else if (only.label == "STRING") {
                    return std::make_shared<ast::String>(only.token.value.c_str());
                } else if (only.label == "TRUE") {
                    return std::make_shared<ast::Bool>(true);
                } else if (only.label == "FALSE") {
                    return std::make_shared<ast::Bool>(false);
                } else {
                    return std::make_shared<ast::ID>(only.token.value.c_str());
                }
            }
            if (only.label == "Call") {
                return buildCall(only);
            }
            return buildExp(only);
        }

        if (n.children.size() == 2) {
            auto exp = buildExp(child(n, 1));
            yylineno = child(n, 0).token.location.start.line;
            return std::make_shared<ast::Not>(exp);
        }

        if (n.children.size() == 3) {
            if (child(n, 0).label == "LPAREN") {
                return buildExp(child(n, 1));
            }

            auto left = buildExp(child(n, 0));
            auto right = buildExp(child(n, 2));
            const ParseTreeNode &opNode = child(n, 1);
            yylineno = opNode.token.location.start.line;
            const std::string &op = opNode.label;

            if (op == "OR") {
                return std::make_shared<ast::Or>(left, right);
            } else if (op == "AND") {
                return std::make_shared<ast::And>(left, right);
            } else if (op == "EQ") {
                return std::make_shared<ast::RelOp>(left, right, ast::RelOpType::EQ);
            } else if (op == "NE") {
                return std::make_shared<ast::RelOp>(left, right, ast::RelOpType::NE);
            } else if (op == "LT") {
                return std::make_shared<ast::RelOp>(left, right, ast::RelOpType::LT);
            } else if (op == "GT") {
                return std::make_shared<ast::RelOp>(left, right, ast::RelOpType::GT);
            } else if (op == "LE") {
                return std::make_shared<ast::RelOp>(left, right, ast::RelOpType::LE);
            } else if (op == "GE") {
                return std::make_shared<ast::RelOp>(left, right, ast::RelOpType::GE);
            } else if (op == "ADD") {
                return std::make_shared<ast::BinOp>(left, right, ast::BinOpType::ADD);
            } else if (op == "SUB") {
                return std::make_shared<ast::BinOp>(left, right, ast::BinOpType::SUB);
            } else if (op == "MUL") {
                return std::make_shared<ast::BinOp>(left, right, ast::BinOpType::MUL);
            } else {
                return std::make_shared<ast::BinOp>(left, right, ast::BinOpType::DIV);
            }
        }

        if (child(n, 0).label == "ID") {
            const ParseTreeNode &idNode = child(n, 0);
            yylineno = idNode.token.location.start.line;
            auto id = std::make_shared<ast::ID>(idNode.token.value.c_str());
            auto index = buildExp(child(n, 2));
            yylineno = id->line;
            return std::make_shared<ast::ArrayDereference>(id, index);
        }

        auto targetType = buildType(child(n, 1));
        auto exp = buildExp(child(n, 3));
        yylineno = child(n, 0).token.location.start.line;
        return std::make_shared<ast::Cast>(exp, targetType);
    }

    std::shared_ptr<ast::Statement> buildStatement(const ParseTreeNode &n) {
        if (n.label == "Statement") {
            return buildStatement(child(n, 0));
        }

        const ParseTreeNode &first = child(n, 0);

        if (first.label == "LBRACE") {
            return buildStatements(child(n, 1));
        } else if (first.label == "Type") {
            auto primType = buildType(first);
            const ParseTreeNode &idNode = child(n, 1);
            yylineno = idNode.token.location.start.line;
            auto id = std::make_shared<ast::ID>(idNode.token.value.c_str());

            if (n.children.size() == 3) {
                yylineno = id->line;
                return std::make_shared<ast::VarDecl>(id, primType);
            } else if (n.children.size() == 5) {
                auto initExp = buildExp(child(n, 3));
                yylineno = id->line;
                return std::make_shared<ast::VarDecl>(id, primType, initExp);
            } else {
                auto len = buildExp(child(n, 3));
                yylineno = id->line;
                auto arrType = std::make_shared<ast::ArrayType>(primType->type, len);
                return std::make_shared<ast::VarDecl>(id, arrType);
            }
        } else if (first.label == "ID") {
            yylineno = first.token.location.start.line;
            auto id = std::make_shared<ast::ID>(first.token.value.c_str());

            if (n.children.size() == 4) {
                auto exp = buildExp(child(n, 2));
                yylineno = id->line;
                return std::make_shared<ast::Assign>(id, exp);
            } else {
                auto index = buildExp(child(n, 2));
                auto exp = buildExp(child(n, 5));
                yylineno = id->line;
                return std::make_shared<ast::ArrayAssign>(id, exp, index);
            }
        } else if (first.label == "Call") {
            return buildCall(first);
        } else if (first.label == "RETURN") {
            if (n.children.size() == 2) {
                yylineno = first.token.location.start.line;
                return std::make_shared<ast::Return>();
            }
            auto exp = buildExp(child(n, 1));
            yylineno = first.token.location.start.line;
            return std::make_shared<ast::Return>(exp);
        } else if (first.label == "BREAK") {
            yylineno = first.token.location.start.line;
            return std::make_shared<ast::Break>();
        } else if (first.label == "CONTINUE") {
            yylineno = first.token.location.start.line;
            return std::make_shared<ast::Continue>();
        } else if (first.label == "IF") {
            auto cond = buildExp(child(n, 2));
            auto thenStmt = buildStatement(child(n, 4));
            std::shared_ptr<ast::Statement> elseStmt = nullptr;
            if (n.children.size() == 7) {
                elseStmt = buildStatement(child(n, 6));
            }
            yylineno = first.token.location.start.line;
            return std::make_shared<ast::If>(cond, thenStmt, elseStmt);
        } else {
            auto cond = buildExp(child(n, 2));
            auto body = buildStatement(child(n, 4));
            yylineno = first.token.location.start.line;
            return std::make_shared<ast::While>(cond, body);
        }
    }

    std::shared_ptr<ast::Statements> buildStatements(const ParseTreeNode &n) {
        if (n.children.size() == 1) {
            return std::make_shared<ast::Statements>(buildStatement(child(n, 0)));
        }
        auto stmts = buildStatements(child(n, 0));
        stmts->push_back(buildStatement(child(n, 1)));
        return stmts;
    }

    std::shared_ptr<ast::Formal> buildFormalDecl(const ParseTreeNode &n) {
        auto type = buildType(child(n, 0));
        const ParseTreeNode &idNode = child(n, 1);
        yylineno = idNode.token.location.start.line;
        auto id = std::make_shared<ast::ID>(idNode.token.value.c_str());
        return std::make_shared<ast::Formal>(id, type);
    }

    std::shared_ptr<ast::Formals> buildFormalsList(const ParseTreeNode &n) {
        auto formal = buildFormalDecl(child(n, 0));
        if (n.children.size() == 1) {
            return std::make_shared<ast::Formals>(formal);
        }
        auto rest = buildFormalsList(child(n, 2));
        rest->push_front(formal);
        return rest;
    }

    std::shared_ptr<ast::Formals> buildFormals(const ParseTreeNode &n) {
        if (n.children.empty()) {
            return std::make_shared<ast::Formals>();
        }
        return buildFormalsList(child(n, 0));
    }

    std::shared_ptr<ast::FuncDecl> buildFuncDecl(const ParseTreeNode &n) {
        auto retType = buildRetType(child(n, 0));
        const ParseTreeNode &idNode = child(n, 1);
        yylineno = idNode.token.location.start.line;
        auto id = std::make_shared<ast::ID>(idNode.token.value.c_str());
        auto formals = buildFormals(child(n, 3));
        auto body = buildStatements(child(n, 6));
        yylineno = id->line;
        return std::make_shared<ast::FuncDecl>(id, retType, formals, body);
    }

    // Funcs -> <epsilon> | FuncDecl Funcs
    std::shared_ptr<ast::Funcs> buildFuncs(const ParseTreeNode &n) {
        if (n.children.empty()) {
            return std::make_shared<ast::Funcs>();
        }
        auto func = buildFuncDecl(child(n, 0));
        auto rest = buildFuncs(child(n, 1));
        rest->push_front(func);
        return rest;
    }

} // namespace

// Program -> Funcs
std::shared_ptr<ast::Node> buildProgram(const ParseTreeNode &root) {
    return buildFuncs(child(root, 0));
}