#ifndef NODES_HPP
#define NODES_HPP

#include <memory>
#include <string>
#include <vector>

// The printer of output.hpp; every node knows how to print itself with it.
namespace output {
    class TreePrinter;
}

namespace ast {

    /* Arithmetic operations */
    enum BinOpType {
        ADD, // Addition
        SUB, // Subtraction
        MUL, // Multiplication
        DIV  // Division
    };

    /* Relational operations */
    enum RelOpType {
        EQ, // Equal
        NE, // Not equal
        LT, // Less than
        GT, // Greater than
        LE, // Less than or equal
        GE  // Greater than or equal
    };

    /* Built-in types */
    enum BuiltInType {
        VOID,
        BOOL,
        BYTE,
        INT,
        STRING
    };

    /* Base class for all AST nodes */
    class Node {
    public:
        // Line number in the source code
        int line;

        // Use this constructor only while building the AST
        Node();

        virtual ~Node() = default;

        // Prints this node and everything under it (implemented in output.cpp)
        virtual void print(output::TreePrinter &printer) = 0;
    };

    /* Base class for all expressions */
    class Exp : virtual public Node {
    public:
        Exp() = default;
    };

    /* Base class for all statements */
    class Statement : virtual public Node {
    };

    /* Number literal */
    class Num : public Exp {
    public:
        // Value of the number
        int value;

        // Constructor that receives a C-style string that represents the number
        explicit Num(const char *str);

        void print(output::TreePrinter &printer) override;
    };

    /* Byte literal */
    class NumB : public Exp {
    public:
        // Value of the number
        int value;

        // Constructor that receives a C-style (including b character) string that represents the number
        explicit NumB(const char *str);

        void print(output::TreePrinter &printer) override;
    };

    /* String literal */
    class String : public Exp {
    public:
        // Value of the string
        std::string value;

        // Constructor that receives a C-style string that represents the string *including quotes*
        explicit String(const char *str);

        void print(output::TreePrinter &printer) override;
    };

    /* Boolean literal */
    class Bool : public Exp {
    public:
        // Value of the boolean
        bool value;

        // Constructor that receives the boolean value
        explicit Bool(bool value);

        void print(output::TreePrinter &printer) override;
    };

    /* Identifier */
    class ID : public Exp {
    public:
        // Name of the identifier
        std::string value;

        // Constructor that receives a C-style string that represents the identifier
        explicit ID(const char *str);

        void print(output::TreePrinter &printer) override;
    };

    /* Binary arithmetic operation */
    class BinOp : public Exp {
    public:
        // Left operand
        std::shared_ptr<Exp> left;
        // Right operand
        std::shared_ptr<Exp> right;
        // Operation
        BinOpType op;

        // Constructor that receives the left and right operands and the operation
        BinOp(std::shared_ptr<Exp> left, std::shared_ptr<Exp> right, BinOpType op);

        void print(output::TreePrinter &printer) override;
    };

    /* Binary relational operation */
    class RelOp : public Exp {
    public:
        // Left operand
        std::shared_ptr<Exp> left;
        // Right operand
        std::shared_ptr<Exp> right;
        // Operation
        RelOpType op;

        // Constructor that receives the left and right operands and the operation
        RelOp(std::shared_ptr<Exp> left, std::shared_ptr<Exp> right, RelOpType op);

        void print(output::TreePrinter &printer) override;
    };

    /* Unary logical NOT operation */
    class Not : public Exp {
    public:
        // Operand
        std::shared_ptr<Exp> exp;

        // Constructor that receives the operand
        explicit Not(std::shared_ptr<Exp> exp);

        void print(output::TreePrinter &printer) override;
    };

    /* Binary logical AND operation */
    class And : public Exp {
    public:
        // Left operand
        std::shared_ptr<Exp> left;
        // Right operand
        std::shared_ptr<Exp> right;

        // Constructor that receives the left and right operands
        And(std::shared_ptr<Exp> left, std::shared_ptr<Exp> right);

        void print(output::TreePrinter &printer) override;
    };

    /* Binary logical OR operation */
    class Or : public Exp {
    public:
        // Left operand
        std::shared_ptr<Exp> left;
        // Right operand
        std::shared_ptr<Exp> right;

        // Constructor that receives the left and right operands
        Or(std::shared_ptr<Exp> left, std::shared_ptr<Exp> right);

        void print(output::TreePrinter &printer) override;
    };

    class ArrayDereference : public Exp {
    public:
        // Identifier of the array
        std::shared_ptr<ID> id;
        // Index expression of the array
        std::shared_ptr<Exp> index;

        // Constructor that receives the identifier and the index expression
        ArrayDereference(std::shared_ptr<ID> id, std::shared_ptr<Exp> index);

        void print(output::TreePrinter &printer) override;
    };

    class Type : virtual public Node {
        public:
            Type() = default;
        };    

    /* Type symbol */
    class PrimitiveType : public Type {
    public:
        // Type
        BuiltInType type;

        // Constructor that receives the typeSS
        explicit PrimitiveType(BuiltInType type);

        void print(output::TreePrinter &printer) override;
    };

    /* Type symbol For Array*/
    class ArrayType : public Type {
        public:
            BuiltInType type;
            std::shared_ptr<Exp> length;
            
            // Constructor that receives the type
            explicit ArrayType(BuiltInType type, std::shared_ptr<Exp> length);
    
            void print(output::TreePrinter &printer) override;
    };



    /* Type cast */
    class Cast : public Exp {
    public:
        // Expression to be cast
        std::shared_ptr<Exp> exp;
        // Target type
        std::shared_ptr<PrimitiveType> target_type;

        // Constructor that receives the expression and the target type
        Cast(std::shared_ptr<Exp> exp, std::shared_ptr<PrimitiveType> type);

        void print(output::TreePrinter &printer) override;
    };

    /* List of expressions */
    class ExpList : public Node {
    public:
        // List of expressions
        std::vector<std::shared_ptr<Exp>> exps;

        // Constructor that receives no expressions
        ExpList() = default;

        // Constructor that receives the first expression
        explicit ExpList(std::shared_ptr<Exp> exp);

        // Method to add an expression at the beginning of the list
        void push_front(const std::shared_ptr<Exp> &exp);

        // Method to add an expression at the end of the list
        void push_back(const std::shared_ptr<Exp> &exp);

        void print(output::TreePrinter &printer) override;
    };

    /* Function call */
    class Call : public Exp, public Statement {
    public:
        // Function identifier
        std::shared_ptr<ID> func_id;
        // List of arguments as expressions
        std::shared_ptr<ExpList> args;

        // Constructor that receives the function identifier and the list of arguments
        Call(std::shared_ptr<ID> func_id, std::shared_ptr<ExpList> args);

        // Constructor that receives only the function identifier (for parameterless functions)
        explicit Call(std::shared_ptr<ID> func_id);

        void print(output::TreePrinter &printer) override;
    };

    /* List of statements */
    class Statements : public Statement {
    public:
        // List of statements
        std::vector<std::shared_ptr<Statement>> statements;

        // Constructor that receives no statements
        Statements() = default;

        // Constructor that receives the first statement
        explicit Statements(std::shared_ptr<Statement> statement);

        // Method to add a statement at the beginning of the list
        void push_front(const std::shared_ptr<Statement> &statement);

        // Method to add a statement at the end of the list
        void push_back(const std::shared_ptr<Statement> &statement);

        void print(output::TreePrinter &printer) override;
    };

    /* Break statement */
    class Break : public Statement {
    public:
        void print(output::TreePrinter &printer) override;
    };

    /* Continue statement */
    class Continue : public Statement {
    public:
        void print(output::TreePrinter &printer) override;
    };

    /* Return statement */
    class Return : public Statement {
    public:
        // Expression to be returned. If the return is expressionless, this field is nullptr
        std::shared_ptr<Exp> exp;

        // Constructor that receives the expression to be returned
        explicit Return(std::shared_ptr<Exp> exp = nullptr);

        void print(output::TreePrinter &printer) override;
    };

    /* If statement */
    class If : public Statement {
    public:
        // Condition expression
        std::shared_ptr<Exp> condition;
        // Statement to be executed if the condition is true
        std::shared_ptr<Statement> then;
        // Statement to be executed if the condition is false. For an if statement without else, this field is nullptr
        std::shared_ptr<Statement> otherwise;

        // Constructor that receives the condition, the statement to be executed if the condition is true, and the statement to be executed if the condition is false
        If(std::shared_ptr<Exp> condition, std::shared_ptr<Statement> then,
           std::shared_ptr<Statement> otherwise = nullptr);

        void print(output::TreePrinter &printer) override;
    };

    /* While statement */
    class While : public Statement {
    public:
        // Condition expression
        std::shared_ptr<Exp> condition;
        // Statement to be executed while the condition is true
        std::shared_ptr<Statement> body;

        // Constructor that receives the condition and the statement to be executed while the condition is true
        While(std::shared_ptr<Exp> condition, std::shared_ptr<Statement> body);

        void print(output::TreePrinter &printer) override;
    };

    /* Variable declaration */
    class VarDecl : public Statement {
    public:
        // Identifier of the variable
        std::shared_ptr<ID> id;
        // Type of the variable
        std::shared_ptr<Type> type;
        // Initial value of the variable. If the variable is not initialized, this field is nullptr
        std::shared_ptr<Exp> init_exp;

        // Constructor that receives the identifier, the type, and the initial value expression
        VarDecl(std::shared_ptr<ID> id, std::shared_ptr<Type> type, std::shared_ptr<Exp> init_exp = nullptr);

        void print(output::TreePrinter &printer) override;
    };

    /* Assignment statement */
    class Assign : public Statement {
    public:
        // Identifier of the variable
        std::shared_ptr<ID> id;
        // Expression to be assigned
        std::shared_ptr<Exp> exp;

        // Constructor that receives the identifier and the expression to be assigned
        Assign(std::shared_ptr<ID> id, std::shared_ptr<Exp> exp);

        void print(output::TreePrinter &printer) override;
    };

    class ArrayAssign : public Statement {
    public:
        // Identifier of the variable
        std::shared_ptr<ID> id;
        // Index expression of the array
        std::shared_ptr<Exp> index;
        // Expression to be assigned
        std::shared_ptr<Exp> exp;

        // Constructor that receives the identifier and the expression to be assigned
        ArrayAssign(std::shared_ptr<ID> id, std::shared_ptr<Exp> exp, std::shared_ptr<Exp> index);

        void print(output::TreePrinter &printer) override;
    };

    /* Formal parameter */
    class Formal : public Node {
    public:
        // Identifier of the parameter
        std::shared_ptr<ID> id;
        // Type of the parameter
        std::shared_ptr<Type> type;

        // Constructor that receives the identifier and the type
        Formal(std::shared_ptr<ID> id, std::shared_ptr<Type> type);

        void print(output::TreePrinter &printer) override;
    };

    /* List of formal parameters */
    class Formals : public Node {
    public:
        // List of formal parameters
        std::vector<std::shared_ptr<Formal>> formals;

        // Constructor that receives no parameters
        Formals() = default;

        // Constructor that receives the first formal parameter
        explicit Formals(std::shared_ptr<Formal> formal);

        // Method to add a formal parameter at the beginning of the list
        void push_front(const std::shared_ptr<Formal> &formal);

        // Method to add a formal parameter at the end of the list
        void push_back(const std::shared_ptr<Formal> &formal);

        void print(output::TreePrinter &printer) override;
    };

    /* Function declaration */
    class FuncDecl : public Node {
    public:
        // Identifier of the function
        std::shared_ptr<ID> id;
        // Return type of the function
        std::shared_ptr<Type> return_type;
        // List of formal parameters
        std::shared_ptr<Formals> formals;
        // Body of the function
        std::shared_ptr<Statements> body;

        // Constructor that receives the identifier, the return type, the list of formal parameters, and the body
        FuncDecl(std::shared_ptr<ID> id, std::shared_ptr<Type> return_type, std::shared_ptr<Formals> formals, std::shared_ptr<Statements> body);

        void print(output::TreePrinter &printer) override;
    };

    /* List of function declarations */
    class Funcs : public Node {
    public:
        // List of function declarations
        std::vector<std::shared_ptr<FuncDecl>> funcs;

        // Constructor that receives no function declarations
        Funcs() = default;

        // Constructor that receives the first function declaration
        explicit Funcs(std::shared_ptr<FuncDecl> func);

        // Method to add a function declaration at the beginning of the list
        void push_front(const std::shared_ptr<FuncDecl> &func);

        // Method to add a function declaration at the end of the list
        void push_back(const std::shared_ptr<FuncDecl> &func);

        void print(output::TreePrinter &printer) override;
    };
}


#endif //NODES_HPP
