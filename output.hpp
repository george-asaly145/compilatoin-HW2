#ifndef OUTPUT_HPP
#define OUTPUT_HPP

#include <vector>
#include <string>
#include "nodes.hpp"

namespace output {
    /* Error handling functions */

    void errorLex(int lineno);

    void errorSyn(int lineno);


    /* TreePrinter class
     * Keeps track of the indentation while the AST prints itself.
     * Every ast:: node has a print(TreePrinter &) method (see nodes.hpp); to
     * print a whole tree, call it on the root:
     *
     *     output::TreePrinter printer;
     *     program->print(printer);
     */
    class TreePrinter {
    private:
        std::vector<std::string> indents;
        std::vector<std::string> prefixes;

    public:
        TreePrinter();

        /* Prints a string with the current indentation */
        void print_indented(const std::string &str);

        /* Functions to manage the indentation level */
        void enter_child();

        void enter_last_child();

        void leave_child();
    };
}

#endif //OUTPUT_HPP
