#pragma once
/*
	I have a lot of pseudo code so i dont forget what my code is for since htis project is taking a while
*/
#include "../Lexer/Token.h"
#include <iostream>
#include <vector>

class ExpressionNode;
class StatementNode;

struct StringView {
	const char* data; // pointer to store data
	size_t size; // how many characters in data
};

struct Parameter {
	TokenType type; // could be primitive type or array or even struct type (user defined) :))
	StringView name; // name of parameter 
};


// Base class for all AST nodes
class ASTNode {
	public:
	virtual ~ASTNode() = default;
};

// Base class for all
class ProgramNode : public ASTNode {
public:
	// A list of everything at the top level: Structs, Functions, Globals
	std::vector<ASTNode*> declarations;

	ProgramNode() = default;
};

// statement node and its children :)
class StatementNode : public ASTNode {
};

class BlockNode : public StatementNode { // block of statements
public:
	std::vector <StatementNode*> statements;
	BlockNode(std::vector<StatementNode*> stmts)
		: statements(stmts) {
	}
};

class IfStatementNode : public StatementNode { // if-else statement
public:
	ExpressionNode* condition;
	BlockNode* thenBranch;
	BlockNode* elseBranch;
	IfStatementNode(ExpressionNode* cond, BlockNode* thenB, BlockNode* elseB)
		: condition(cond), thenBranch(thenB), elseBranch(elseB) {
	}
};

class WhileStatementNode : public StatementNode { // while loop
public:
	ExpressionNode* condition;
	BlockNode* body;
	WhileStatementNode(ExpressionNode* cond, BlockNode* b)
		: condition(cond), body(b) {
	}
};

class ReturnStatementNode : public StatementNode { // return statement
public:
	ExpressionNode* value;
	ReturnStatementNode(ExpressionNode* val)
		:  value(val) {
	}
};

class FunctionDeclNode : public StatementNode { // function declaration
public:
	StringView name;
	std::vector <std::pair<TokenType,StringView>> parameters; // type and name
	TokenType returnType;
	BlockNode* body;
	FunctionDeclNode(StringView n, std::vector<std::pair<TokenType, StringView>> params, TokenType retType, BlockNode* b)
		: name(n), parameters(params), returnType(retType), body(b) {
	}
};

class VarDeclNode : public StatementNode { // variable declaration
public:
	TokenType type;
	StringView name;
	ExpressionNode* initializer;
	VarDeclNode(TokenType t, StringView n, ExpressionNode* init)
		: type(t), name(n), initializer(init) {
	}
};

class StructDeclNode : public StatementNode {
public:
	StringView name;
	std::vector <std::pair<TokenType, StringView>> members; // type and name
	StructDeclNode(StringView n, std::vector<std::pair<TokenType, StringView>> mems)
		: name(n), members(mems) {
	}
};

class AssignmentNode : public StatementNode { // variable assignment
public:
	ExpressionNode* target;
	ExpressionNode* value;
	AssignmentNode(ExpressionNode* target, ExpressionNode* value)
		: target(target), value(value) {}
};

// Variable expressions :)
class ExpressionNode : public ASTNode {
};

class LiteralNode : public ExpressionNode { // holds raw numbers, bools, chars
public:
	TokenType type;
	StringView value;
	LiteralNode(TokenType t, StringView val) : type(t), value(val) {}
};

class BinaryOpNode : public ExpressionNode { // +, -, *, /, etc.
public:
	TokenType op; // operator type
	ExpressionNode* left; // note: left and right operands MUST be uploaded to clothesline so memoryleak doesn't explode my computer
	ExpressionNode* right;
	BinaryOpNode(TokenType oper, ExpressionNode* lhs, ExpressionNode* rhs)
		: op(oper), left(lhs), right(rhs) {
	}
};

class UnaryOpNode : public ExpressionNode { // !, - (negation)
public:
	TokenType op;              // To store TokenType::OpNot (!)
	ExpressionNode* expression;  // expression gets unary op applied to
	UnaryOpNode(ExpressionNode* expr, TokenType opp) : expression(expr), op(opp) {}
};

class VariableExprNode : public ExpressionNode { // get value of variable named name
public:
	// The name of the variable being referenced (e.g., "truck" or "x")
	StringView name;
	VariableExprNode(StringView n) : name(n) {}
};
class ArrayIndexNode : public ExpressionNode {
public:
	ExpressionNode* base;  // This could be a Variable, another Array, or a Function Call
	ExpressionNode* index; // The value inside the [ ]

	ArrayIndexNode(ExpressionNode* b, ExpressionNode* i) : base(b), index(i) {}
};

class MemberAccessNode : public ExpressionNode { // struct member access
public:
	StringView memberName;
	ExpressionNode* structExpr;
	MemberAccessNode(ExpressionNode* stpr, StringView mname)
		: structExpr(stpr), memberName(mname) {
	}
};

class FunctionCallNode : public ExpressionNode {
public:
	ExpressionNode* callee; // Usually a VariableExprNode for the function name
	std::vector<ExpressionNode*> arguments;

	FunctionCallNode(ExpressionNode* c, std::vector<ExpressionNode*> a)
		: callee(c), arguments(a) {
	}
};

class ArrayDeclNode : public StatementNode {
public:
	TokenType type;      // int, double, etc.
	StringView name;     // the identifier
	int size;            // the fixed size (or an ExpressionNode* if dynamic)
	std::vector<ExpressionNode*> initializers; // optional initial values
	ArrayDeclNode(TokenType t, StringView n, int s, std::vector<ExpressionNode*> init)
		: type(t), name(n), size(s) ,initializers(std::move(init)) { // apparenlty std::move is more efficeint so why not
	}
	ArrayDeclNode(TokenType t, StringView n, int s) // without initializers
		: type(t), name(n), size(s) {
	}
};

class ExpressionStatementNode : public StatementNode {
public:
	ExpressionNode* expression;
	ExpressionStatementNode(ExpressionNode* expr) : expression(expr) {}
};