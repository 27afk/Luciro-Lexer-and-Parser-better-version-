#include "Parser.h" // for Parser class
#include <vector> // for clothesline
#include <stack> // for shunting yard algorithm
#include <queue> // for shunting yard algorithm
#include <iostream> // for error output
#include <string> // for some shenanigans

/*
	HELPER FUNCTIONS
	so i dont get lost :(
*/

bool Parser::match(TokenType type) {
    if (currentToken.type == type) {
        advance();
        return true;
    }
    return false;
}

Token Parser::Peek(int n) {
    if (pos + n >= tokens.size()) return tokens.back(); // Return EOF if out of bounds
    return tokens[pos + n];
}

void Parser::advance() {
    if (pos < tokens.size() - 1) {
        pos++;
        currentToken = tokens[pos];
    }
}

void Parser::error(const char* message) { // error handling
    std::cerr << "[Parser Error] Line " << currentToken.line << ", Column " << currentToken.column << ": " << message << std::endl;
    exit(1);
}

bool Parser::isType(TokenType type) {
    return type == TokenType::Integer ||
        type == TokenType::Double ||
        type == TokenType::Char ||
        type == TokenType::Bool;   // Add any others you have
}


Token Parser::consume(TokenType Tok) {
	if (currentToken.type == Tok) {
		Token consumedToken = currentToken; // Save the one we are on
		advance();                          // Move to the next one
		return consumedToken;               // Return the saved one
	}
	error("Unexpected token");
	return Token(TokenType::UNKNOWN, "", 0, -1, -1); // Shush compiler
}
// shunting yard ( helper functoin # 3)
int Parser::getPrec(TokenType type) {
	if (type == TokenType::Not) return 5; // Highest
	if (type == TokenType::OpStar || type == TokenType::OpSlash) return 4;
	if (type == TokenType::OpPlus || type == TokenType::OpMinus) return 3;

	// Comparisons (<, >, <=, >=)
	if (type == TokenType::OpLess || type == TokenType::OpGreater ||
		type == TokenType::OpIsLessEqual || type == TokenType::OpIsGreaterEqual) {
		return 2;
	}

	// Equality (==, !=)
	if (type == TokenType::OpIsEqual || type == TokenType::OpIsNotEqual) {
		return 1;
	}

	return 0;
}

bool Parser::isOperator(TokenType type) {
	return type == TokenType::OpPlus || type == TokenType::OpMinus ||
		type == TokenType::OpStar || type == TokenType::OpSlash ||
		type == TokenType::OpMod || type == TokenType::OpLess ||
		type == TokenType::OpGreater || type == TokenType::Not ||
		type == TokenType::OpIsLessEqual || type == TokenType::OpIsGreaterEqual ||
		type == TokenType::OpIsEqual || type == TokenType::OpIsNotEqual; // Added != and ==
}
// im shunting my yard here ( helper function # 1) THREE!!! :skull:
queue <Token> Parser::exprHelp(queue <Token> outputQueue, stack <Token> operatorStack) {
	while (operatorStack.size() > 0) {
		Token BufferToken = operatorStack.top();
		if (BufferToken.type == TokenType::LParen || BufferToken.type == TokenType::RParen) {
			error("Mismatched parentheses");
		}
		else {
			outputQueue.push(BufferToken);
			operatorStack.pop();
		}
	}
	return outputQueue;
}

/*
	EXPRESSION PARSING FUNCTIONS
*/

ExpressionNode* Parser::ExpressionParse() {
    std::stack<ExpressionNode*> nodeStack;
    std::stack<Token> operatorStack;

    // Helper to collapse an operator from the stack into an AST node
    auto processOperator = [&]() {
        if (operatorStack.empty()) return;
        Token op = operatorStack.top();
        operatorStack.pop();

        if (op.type == TokenType::Not) {
            // Unary: Pop 1 child
            if (nodeStack.empty()) { error("Expected operand for '!'"); return; }
            ExpressionNode* child = nodeStack.top(); nodeStack.pop();
            auto* node = new UnaryOpNode(child, op.type);
            clothesline.push_back(node);
            nodeStack.push(node);
        }
        else {
            // Binary: Pop 2 children
            if (nodeStack.size() < 2) { error("Insufficient operands for operator"); return; }
            ExpressionNode* right = nodeStack.top(); nodeStack.pop();
            ExpressionNode* left = nodeStack.top(); nodeStack.pop();
            auto* node = new BinaryOpNode(op.type, left, right);
            clothesline.push_back(node);
            nodeStack.push(node);
        }
        };

    while (currentToken.type != TokenType::Semicolon && currentToken.type != TokenType::RParen) {
        // 1. Handle Operands
        if (currentToken.type == TokenType::Identifier || currentToken.type == TokenType::Integer ||
            currentToken.type == TokenType::Double || currentToken.type == TokenType::Char) {

            // This handles index
            nodeStack.push(parsePrimary());
            // parsePrimary() calls advance(), 
            continue;
        }

        // 2. Handle Operators
        else if (isOperator(currentToken.type)) {
            while (!operatorStack.empty() && operatorStack.top().type != TokenType::LParen &&
                getPrec(operatorStack.top().type) >= getPrec(currentToken.type)) {
                processOperator();
            }
            operatorStack.push(currentToken);
        }

        // 3. Handle Parentheses
        else if (currentToken.type == TokenType::LParen) {
            operatorStack.push(currentToken);
        }
        else if (currentToken.type == TokenType::RParen) {
            while (!operatorStack.empty() && operatorStack.top().type != TokenType::LParen) {
                processOperator();
            }
            if (!operatorStack.empty()) operatorStack.pop(); // Pop the '('
        }
        else {
            break; // Likely a token that ends an expression (like '}')
        }
        advance();
    }

    // Final cleanup of the operator stack
    while (!operatorStack.empty()) {
        if (operatorStack.top().type == TokenType::LParen) {
            error("Mismatched Parentheses");
            break;
        }
        processOperator();
    }

    return nodeStack.empty() ? nullptr : nodeStack.top();
}


	// handles baseline identifiers
ExpressionNode* Parser::parsePrimary() {
    ExpressionNode* node = nullptr;

    // --- 1. Base Cases ---
    if (match(TokenType::LParen)) {
        node = ExpressionParse();
        consume(TokenType::RParen);
    }
    else if (currentToken.type == TokenType::Integer || currentToken.type == TokenType::Double) {
        node = new LiteralNode(currentToken.type, { currentToken.value, currentToken.Vsize });
        advance();
        clothesline.push_back(node);
    }
    else if (currentToken.type == TokenType::Identifier) {
        node = new VariableExprNode({ currentToken.value, currentToken.Vsize });
        advance();
        clothesline.push_back(node);
    }

    // --- 2. The Postfix Chain (The "Big Project" Secret) ---
    while (true) {
        if (match(TokenType::LBrack)) { // Array Indexing
            ExpressionNode* index = ExpressionParse();
            consume(TokenType::RBrack);
            // Wrap current node: the old node is now the 'base'
            node = new ArrayIndexNode(node, index);
            clothesline.push_back(node);
        }
        else if (match(TokenType::Dot)) { // Struct Member Access
            Token member = consume(TokenType::Identifier);
            node = new MemberAccessNode(node, { member.value, member.Vsize });
            clothesline.push_back(node);
        }
        else if (match(TokenType::LParen)) { // Function Call
            std::vector<ExpressionNode*> args;
            if (currentToken.type != TokenType::RParen) {
                do { args.push_back(ExpressionParse()); } while (match(TokenType::Comma));
            }
            consume(TokenType::RParen);
            node = new FunctionCallNode(node, args);
            clothesline.push_back(node);
        }
        else {
            break;
        }
    }
    return node;
}

/*
		STATEMENT PARSERS
		so i dont get lost
*/

StatementNode* Parser::AssignmentParse() {
	ExpressionNode* target = parsePrimary();    // Get the variable or array
	consume(TokenType::OpAssign);               // Get the '='
	ExpressionNode* value = ExpressionParse();  // Get the math result
	consume(TokenType::Semicolon);              // Get the ';'

	auto* node = new AssignmentNode(target, value);

	// Add to clothesline 
	clothesline.push_back(node);

	return node;
}

// parse variable and array declartions

StatementNode* Parser::ParseDeclaration() {
    Token typeToken = currentToken;
    advance(); // Move past type
    Token nameToken = consume(TokenType::Identifier);
    StringView nameView = { nameToken.value, nameToken.Vsize };

    int size = -1; // -1 means "Not an array"
    bool inferredSize = false;

    // 1. Check for Array Brackets
    if (match(TokenType::LBrack)) {
        if (currentToken.type == TokenType::Integer) {
            size = std::stoi(std::string(currentToken.value, currentToken.Vsize));
            advance();
        }
        else {
            inferredSize = true; // They typed []
        }
        consume(TokenType::RBrack);
    }

    // 2. Handle Initialization
    ExpressionNode* singleInitializer = nullptr;
    std::vector<ExpressionNode*> arrayInitializers;

    if (match(TokenType::OpAssign)) {
        if (Check(TokenType::LBrace)) { // Array list: {1, 2, 3}
            advance();
            if (!Check(TokenType::RBrace)) {
                do {
                    arrayInitializers.push_back(ExpressionParse());
                } while (match(TokenType::Comma));
            }
            consume(TokenType::RBrace);

            // If they did [], the size is now however many items we found
            if (inferredSize) {
                size = (int)arrayInitializers.size();
            }
        }
        else {
            // Normal variable or single-expression array init
            singleInitializer = ExpressionParse();
        }
    }

    consume(TokenType::Semicolon);

    // 3. Node Creation
    if (size != -1 || inferredSize) {
        // If it's an array, we use the ArrayDeclNode
        auto* node = new ArrayDeclNode(typeToken.type, nameView, size, arrayInitializers);
        clothesline.push_back(node);
        return node;
    }
    else {
        // Regular variable
        auto* node = new VarDeclNode(typeToken.type, nameView, singleInitializer);
        clothesline.push_back(node);
        return node;
    }
}

StatementNode* Parser::ParseBlock() {
    consume(TokenType::LBrace);
    std::vector<StatementNode*> blockStatements;

    while (currentToken.type != TokenType::RBrace && currentToken.type != TokenType::Eof) {
        StatementNode* stmt = ParseStatement();
        if (stmt) {
            blockStatements.push_back(stmt);
        }
        else {
			// error handling if needed
            advance();
        }
    }

    if (currentToken.type == TokenType::RBrace) {
        consume(TokenType::RBrace);
    }
    else {
        error("Expected '}' at end of block");
    }

    auto* blockNode = new BlockNode(blockStatements);
    clothesline.push_back(blockNode);
    return blockNode;
}

StatementNode* Parser::ParseIfStatement() {
    consume(TokenType::If);
    consume(TokenType::LParen);
    ExpressionNode* condition = ExpressionParse();
    consume(TokenType::RParen);

    // If ParseBlock() handles its own { }, just call it!
    BlockNode* thenBranch = static_cast<BlockNode*>(ParseBlock());

    BlockNode* elseBranch = nullptr;
    if (currentToken.type == TokenType::Else) {
        advance(); // consume 'else'
        elseBranch = static_cast<BlockNode*>(ParseBlock());
    }

    auto* node = new IfStatementNode(condition, thenBranch, elseBranch);
    clothesline.push_back(node);
    return node;
}

StatementNode* Parser::ParseWhileStatement() {
    consume(TokenType::While);
    consume(TokenType::LParen);
    ExpressionNode* condition = ExpressionParse();
    consume(TokenType::RParen);
    // If ParseBlock() handles its own { }, just call it!
    BlockNode* body = static_cast<BlockNode*>(ParseBlock());
    auto* node = new WhileStatementNode(condition, body);
    clothesline.push_back(node);
    return node;
}

StatementNode* Parser::ParseReturnStatement() {
    consume(TokenType::Return);
    ExpressionNode* value = nullptr;
    if (currentToken.type != TokenType::Semicolon) { // handle null returns if its void type
        value = ExpressionParse();
    }
    consume(TokenType::Semicolon);
    auto* node = new ReturnStatementNode(value);
    clothesline.push_back(node);
    return node;
}

// struct declaration parser ( im tired coach ToT )
StructDeclNode* Parser::ParseStructDeclaration() {
	consume(TokenType::Struct);

    // Get Struct Name
	Token nameToken = consume(TokenType::Identifier);
	StringView nameView = { nameToken.value, nameToken.Vsize };

	consume(TokenType::LBrace);
	std::vector<std::pair<TokenType, StringView>> members;

	// Parse Members
    while (currentToken.type != TokenType::RBrace && currentToken.type != TokenType::Eof) {
        Token typeToken = currentToken;
        advance(); // Move past type
        Token memberNameToken = consume(TokenType::Identifier);
        StringView memberNameView = { memberNameToken.value, memberNameToken.Vsize };
        consume(TokenType::Semicolon);
        members.emplace_back(typeToken.type, memberNameView);
	}

	// close struct body and return node
	consume(TokenType::RBrace);
	StructDeclNode* node = new StructDeclNode(nameView, members);
	clothesline.push_back(node);
	return node;
}

StatementNode* Parser::ParseFunctionDeclaration() {
    Token typeToken = currentToken;
    advance(); // e.g., 'int'

    Token nameToken = consume(TokenType::Identifier);
    consume(TokenType::LParen);

    std::vector<std::pair<TokenType, StringView>> params;
    if (currentToken.type != TokenType::RParen) {
        do {
            TokenType pType = currentToken.type;
            advance();
            Token pName = consume(TokenType::Identifier);
            params.emplace_back(pType, StringView{ pName.value, pName.Vsize });
        } while (match(TokenType::Comma));
    }
    consume(TokenType::RParen);

    // Reuse your beautiful ParseBlock!
    BlockNode* body = static_cast<BlockNode*>(ParseBlock());

    auto* node = new FunctionDeclNode({ nameToken.value, nameToken.Vsize }, params, typeToken.type, body);
    clothesline.push_back(node);
    return node;
}

StatementNode* Parser::ParseStatement() {
    // 1. Control Flow & Blocks
    if (currentToken.type == TokenType::LBrace) return ParseBlock();
    if (currentToken.type == TokenType::If)     return ParseIfStatement();
    if (currentToken.type == TokenType::While)  return ParseWhileStatement();
    if (currentToken.type == TokenType::Return) return ParseReturnStatement();

    // 2. Local Variable Declarations (int x = 10;)
    if (isType(currentToken.type)) {
        return ParseDeclaration();
    }

    // 3. Everything Else (x = 5; or myFunction();)
    // We parse it as an expression, then wrap it in a Statement node.
    ExpressionNode* expr = ExpressionParse();
    consume(TokenType::Semicolon);

    auto* node = new ExpressionStatementNode(expr);
    clothesline.push_back(node);
    return node;
}

ASTNode* Parser::ParseProgram() {
    auto* program = new ProgramNode();
    clothesline.push_back(program);

    while (currentToken.type != TokenType::Eof) {
        // 1. Struct Definitions
        if (currentToken.type == TokenType::Struct) {
            program->declarations.push_back(ParseStructDeclaration());
        }

        // 2. Functions (int main() OR main())
        // Case A: Type + Name + '('  -> Peek(2) is '('
        // Case B: Name + '('        -> Peek(1) is '('
        else if ((isType(currentToken.type) && Peek(2).type == TokenType::LParen) ||
            (currentToken.type == TokenType::Identifier && Peek(1).type == TokenType::LParen)) {

            program->declarations.push_back(ParseFunctionDeclaration());
        }

        // 3. Global Variables (int x = 5;)
        else if (isType(currentToken.type)) {
            program->declarations.push_back(ParseDeclaration());
        }

        // 4. Fallback / Global Expressions
        else {
            ExpressionNode* expr = ExpressionParse();
            if (expr) {
                consume(TokenType::Semicolon);
                auto* wrapped = new ExpressionStatementNode(expr);
                clothesline.push_back(wrapped);
                program->declarations.push_back(wrapped);
            }
            else {
                advance();
            }
        }
    }
    return program;
}