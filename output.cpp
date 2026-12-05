#include "output.hpp"
#include <iostream>

namespace output {
    static const std::string child_prefix = "├──";
    static const std::string last_child_prefix = "└──";
    static const std::string child_indent = "│   ";
    static const std::string last_child_indent = "    ";

    /* Helper functions */

    static std::string toString(ast::BuiltInType type) {
        switch (type) {
            case ast::BuiltInType::INT:
                return "int";
            case ast::BuiltInType::BOOL:
                return "bool";
            case ast::BuiltInType::BYTE:
                return "byte";
            case ast::BuiltInType::VOID:
                return "void";
            case ast::BuiltInType::STRING:
                return "string";
            default:
                return "unknown";
        }
    }

    /* Error handling functions */

    void errorLex(int lineno) {
        std::cout << "line " << lineno << ": lexical error\n";
        exit(0);
    }

    void errorSyn(int lineno) {
        std::cout << "line " << lineno << ": syntax error\n";
        exit(0);
    }

    /* TreePrinter implementation */

    TreePrinter::TreePrinter() : indents({last_child_indent}), prefixes({last_child_prefix}) {}

    void TreePrinter::print_indented(const std::string &str) {
        for (auto it = indents.begin(); it != indents.end() - 1; ++it) {
            std::cout << *it;
        }
        std::cout << prefixes.back() << str << std::endl;
    }

    void TreePrinter::enter_child() {
        indents.emplace_back(child_indent);
        prefixes.emplace_back(child_prefix);
    }

    void TreePrinter::enter_last_child() {
        indents.emplace_back(last_child_indent);
        prefixes.emplace_back(last_child_prefix);
    }

    void TreePrinter::leave_child() {
        indents.pop_back();
        prefixes.pop_back();
    }
}

/* How each AST node prints itself */

namespace ast {
    using output::TreePrinter;

    void Num::print(TreePrinter &printer) {
        printer.print_indented("Num: " + std::to_string(value));
    }

    void NumB::print(TreePrinter &printer) {
        printer.print_indented("NumB: " + std::to_string(value));
    }

    void String::print(TreePrinter &printer) {
        printer.print_indented("String: " + value);
    }

    void Bool::print(TreePrinter &printer) {
        printer.print_indented("Bool: " + std::string((value ? "true" : "false")));
    }

    void ID::print(TreePrinter &printer) {
        printer.print_indented("ID: " + value);
    }

    void BinOp::print(TreePrinter &printer) {
        std::string text;

        switch (op) {
            case ast::BinOpType::ADD:
                text = "+";
                break;
            case ast::BinOpType::SUB:
                text = "-";
                break;
            case ast::BinOpType::MUL:
                text = "*";
                break;
            case ast::BinOpType::DIV:
                text = "/";
                break;
        }

        printer.print_indented("BinOp: " + text);

        printer.enter_child();
        left->print(printer);
        printer.leave_child();

        printer.enter_last_child();
        right->print(printer);
        printer.leave_child();
    }

    void RelOp::print(TreePrinter &printer) {
        std::string text;

        switch (op) {
            case ast::RelOpType::EQ:
                text = "==";
                break;
            case ast::RelOpType::NE:
                text = "!=";
                break;
            case ast::RelOpType::LT:
                text = "<";
                break;
            case ast::RelOpType::LE:
                text = "<=";
                break;
            case ast::RelOpType::GT:
                text = ">";
                break;
            case ast::RelOpType::GE:
                text = ">=";
                break;
        }

        printer.print_indented("RelOp: " + text);

        printer.enter_child();
        left->print(printer);
        printer.leave_child();


        printer.enter_last_child();
        right->print(printer);
        printer.leave_child();
    }

    void PrimitiveType::print(TreePrinter &printer) {
        printer.print_indented("PrimitiveType: " + output::toString(type));
    }

    void ArrayType::print(TreePrinter &printer) {
        printer.print_indented("ArrayType: " + output::toString(type) + "[" );
        printer.enter_child();
        length->print(printer);
        printer.print_indented("]");
        printer.leave_child();
    }

    void ArrayDereference::print(TreePrinter &printer) {
        printer.print_indented("ArrayDereference");

        printer.enter_child();
        id->print(printer);
        printer.leave_child();

        printer.enter_last_child();
        index->print(printer);
        printer.leave_child();
    }

    void Cast::print(TreePrinter &printer) {
        printer.print_indented("Cast");

        printer.enter_child();
        exp->print(printer);
        printer.leave_child();

        printer.enter_last_child();
        target_type->print(printer);
        printer.leave_child();
    }

    void Not::print(TreePrinter &printer) {
        printer.print_indented("Not");

        printer.enter_last_child();
        exp->print(printer);
        printer.leave_child();
    }

    void And::print(TreePrinter &printer) {
        printer.print_indented("And");

        printer.enter_child();
        left->print(printer);
        printer.leave_child();

        printer.enter_last_child();
        right->print(printer);
        printer.leave_child();
    }

    void Or::print(TreePrinter &printer) {
        printer.print_indented("Or");

        printer.enter_child();
        left->print(printer);
        printer.leave_child();

        printer.enter_last_child();
        right->print(printer);
        printer.leave_child();
    }

    void ExpList::print(TreePrinter &printer) {
        printer.print_indented("ExpList");

        for (auto it = exps.rbegin(); it != exps.rend(); ++it) {
            if (it != exps.rend() - 1) {
                printer.enter_child();
            } else {
                printer.enter_last_child();
            }
            (*it)->print(printer);
            printer.leave_child();
        }
    }

    void Call::print(TreePrinter &printer) {
        printer.print_indented("Call");

        printer.enter_child();
        func_id->print(printer);
        printer.leave_child();

        printer.enter_last_child();
        args->print(printer);
        printer.leave_child();
    }

    void Statements::print(TreePrinter &printer) {
        printer.print_indented("Statements");

        for (auto it = statements.begin(); it != statements.end(); ++it) {
            if (it != statements.end() - 1) {
                printer.enter_child();
            } else {
                printer.enter_last_child();
            }
            (*it)->print(printer);
            printer.leave_child();
        }
    }

    void Break::print(TreePrinter &printer) {
        printer.print_indented("Break");
    }

    void Continue::print(TreePrinter &printer) {
        printer.print_indented("Continue");
    }

    void Return::print(TreePrinter &printer) {
        printer.print_indented("Return");

        if (exp) {
            printer.enter_last_child();
            exp->print(printer);
            printer.leave_child();
        }
    }

    void If::print(TreePrinter &printer) {
        printer.print_indented("If");

        printer.enter_child();
        condition->print(printer);
        printer.leave_child();

        if (otherwise) {
            printer.enter_child();
        } else {
            printer.enter_last_child();
        }
        then->print(printer);
        printer.leave_child();

        if (otherwise) {
            printer.enter_last_child();
            otherwise->print(printer);
            printer.leave_child();
        }
    }

    void While::print(TreePrinter &printer) {
        printer.print_indented("While");

        printer.enter_child();
        condition->print(printer);
        printer.leave_child();

        printer.enter_last_child();
        body->print(printer);
        printer.leave_child();
    }

    void VarDecl::print(TreePrinter &printer) {
        printer.print_indented("VarDecl");

        printer.enter_child();
        id->print(printer);
        printer.leave_child();

        if (init_exp) {
            printer.enter_child();
        } else {
            printer.enter_last_child();
        }
        type->print(printer);
        printer.leave_child();

        if (init_exp) {
            printer.enter_last_child();
            init_exp->print(printer);
            printer.leave_child();
        }
    }

    void Assign::print(TreePrinter &printer) {
        printer.print_indented("Assign");

        printer.enter_child();
        id->print(printer);
        printer.leave_child();

        printer.enter_last_child();
        exp->print(printer);
        printer.leave_child();
    }

    void ArrayAssign::print(TreePrinter &printer) {
        printer.print_indented("ArrayAssign");

        printer.enter_child();
        id->print(printer);
        printer.leave_child();

        printer.enter_child();
        index->print(printer);
        printer.leave_child();

        printer.enter_last_child();
        exp->print(printer);
        printer.leave_child();
    }

    void Formal::print(TreePrinter &printer) {
        printer.print_indented("Formal");

        printer.enter_child();
        id->print(printer);
        printer.leave_child();

        printer.enter_last_child();
        type->print(printer);
        printer.leave_child();
    }

    void Formals::print(TreePrinter &printer) {
        printer.print_indented("Formals");

        for (auto it = formals.rbegin(); it != formals.rend(); ++it) {
            if (it != formals.rend() - 1) {
                printer.enter_child();
            } else {
                printer.enter_last_child();
            }
            (*it)->print(printer);
            printer.leave_child();
        }
    }

    void FuncDecl::print(TreePrinter &printer) {
        printer.print_indented("FuncDecl");

        printer.enter_child();
        id->print(printer);
        printer.leave_child();

        printer.enter_child();
        return_type->print(printer);
        printer.leave_child();

        printer.enter_child();
        formals->print(printer);
        printer.leave_child();

        printer.enter_last_child();
        body->print(printer);
        printer.leave_child();
    }

    void Funcs::print(TreePrinter &printer) {
        printer.print_indented("Funcs");

        for (auto it = funcs.begin(); it != funcs.end(); ++it) {
            if (it != funcs.end() - 1) {
                printer.enter_child();
            } else {
                printer.enter_last_child();
            }
            (*it)->print(printer);
            printer.leave_child();
        }
    }
}
