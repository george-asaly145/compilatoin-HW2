#include "nodes.hpp"
#include "output.hpp"
#include "parser.hpp"

int main() {
    // Parse the input. The result is stored in the global variable `program`.
    // (parse() lives in the supplied parser_driver.cpp; it uses the grammar and
    // the buildProgram() function you write in parser.cpp.)
    parse();

    // Print the AST: every node prints itself and its children
    output::TreePrinter printer;
    program->print(printer);
}
