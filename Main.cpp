#include <iostream>
#include <vector>
#include <typeinfo>
#include "Lexer/Lexer.h"
#include "Parser/Parser.h"
#include "Parser/AST.h"

void printAST(ASTNode* node) {
    if (!node) return;

    // Check if it's the root ProgramNode
    if (auto* prog = dynamic_cast<ProgramNode*>(node)) {
        std::cout << "--- AST PROGRAM START ---" << std::endl;
        for (auto* decl : prog->declarations) {
            printAST(decl);
        }
        std::cout << "--- AST PROGRAM END ---" << std::endl;
    }
    // Check for Function Declarations
    else if (auto* func = dynamic_cast<FunctionDeclNode*>(node)) {
        std::string name(func->name.data, func->name.size);
        std::cout << "[Function] Name: " << name << " | Params: " << func->parameters.size() << std::endl;
    }
    // Check for Variable Declarations
    else if (auto* var = dynamic_cast<VarDeclNode*>(node)) {
        std::string name(var->name.data, var->name.size);
        std::cout << "[Variable] Name: " << name << std::endl;
    }
    // Check for Structs
    else if (auto* str = dynamic_cast<StructDeclNode*>(node)) {
        std::string name(str->name.data, str->name.size);
        std::cout << "[Struct] Name: " << name << " | Members: " << str->members.size() << std::endl;
    }
}

int main() {
    // Test code: mixture of global vars, functions (with and without types), and structs
    const char* code =
        "struct Player { int health; int mana; }; "
        "int globalScore = 100; "
        "int main() { return 0; } "               // Test Case: main() as keyword/implicit
        "int add(int a, int b) {return a + b; }";

    std::cout << "Starting Lexer..." << std::endl;
    Lexer lexer(code);

    std::cout << "Starting Parser..." << std::endl;
    Parser parser(lexer);

    try {
        ASTNode* root = parser.ParseProgram();
        printAST(root);
    }
    catch (...) {
        std::cerr << "A fatal error occurred during parsing." << std::endl;
    }

    return 0;
}