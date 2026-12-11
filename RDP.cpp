#include "RDP.h"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <cstdlib>

using namespace std;

void RDP::parse() {
	if (!Tokens.empty()) {
		currentTokenindex = 0;
		currentToken = Tokens[0];
		RAT26F();
		if (!hasError) {
			printInstructions();
			printSymbolTable();
		}
		outputFile.close();
	}
	else {
		outputFile << "No tokens to parse" << endl;
		outputFile.close();
	}
}

void RDP::DisplayCurrentToken() {
	if (switch_) {
		outputFile << "Token: " << currentToken.TokenType << "     Lexeme: " << currentToken.lexeme << endl;
	}
}

void RDP::AdvanceToken() {
	if (currentTokenindex < Tokens.size() - 1) {
		currentToken = Tokens[currentTokenindex + 1];
		currentTokenindex++;
	}
}

void RDP::ErrorMessage(string message) {
	hasError = true;
	outputFile << "SYNTAX ERROR: " << message << endl;
	outputFile << "Invalid Token is " << currentToken.TokenType << " " << currentToken.lexeme << endl;
}

void RDP::SemanticError(string message) {
	hasError = true;
	outputFile << "SEMANTIC ERROR: " << message << endl;
}

// ==========================================
// Symbol Table & Assembly Helper Procedures
// ==========================================

int RDP::lookupSymbol(string lexeme) {
	for (size_t i = 0; i < symbolTable.size(); i++) {
		if (symbolTable[i].lexeme == lexeme) {
			return symbolTable[i].address;
		}
	}
	return -1;
}

string RDP::getSymbolType(string lexeme) {
	for (size_t i = 0; i < symbolTable.size(); i++) {
		if (symbolTable[i].lexeme == lexeme) {
			return symbolTable[i].type;
		}
	}
	return "";
}

void RDP::insertSymbol(string lexeme, string type) {
	if (lookupSymbol(lexeme) != -1) {
		SemanticError("Identifier '" + lexeme + "' is already declared.");
	}
	symbolTable.push_back({ lexeme, Memory_address, type });
	Memory_address++;
}

void RDP::printSymbolTable() {
	outputFile << "\nSymbol Table" << endl;
	outputFile << left << setw(15) << "Identifier" << setw(20) << "Memory Location" << setw(15) << "Type" << endl;

	for (size_t i = 0; i < symbolTable.size(); i++) {
		outputFile << left << setw(15) << symbolTable[i].lexeme
			<< setw(20) << symbolTable[i].address
			<< setw(15) << symbolTable[i].type << endl;
	}
}

void RDP::gen_instr(string op, string operand) {
	if (instr_address >= 1005) {
		SemanticError("Instruction array capacity exceeded (max 1000 instructions).");
	}
	instrTable[instr_address] = { instr_address, op, operand };
	instr_address++;
}

void RDP::printInstructions() {
	outputFile << "Assembly Code Listing" << endl;
	for (int i = 1; i < instr_address; i++) {
		outputFile << left << setw(6) << instrTable[i].address
			<< setw(10) << instrTable[i].op
			<< instrTable[i].operand << endl;
	}
}

// ==========================================
// Simplified Rat26F Grammar Rules
// ==========================================

// R1. <Rat26F> -> @ <Opt Declaration List> @ <Statement List>
void RDP::RAT26F() {
	DisplayCurrentToken();
	if (switch_) {
		outputFile << "<Rat26F> -> @ <Opt Declaration List> @ <Statement List>" << endl;
	}
	if (currentToken.lexeme == "@") {
		AdvanceToken();
		OPTDeclarationsList();
		if (currentToken.lexeme == "@") {
			AdvanceToken();
			StatementList();
		}
		else {
			ErrorMessage("Expected '@' after declarations");
		}
	}
	else {
		ErrorMessage("Expected '@' at start of program");
	}
}

// R8. <Qualifier> -> integer | boolean
string RDP::Qualifier() {
	DisplayCurrentToken();
	if (switch_) {
		outputFile << "<Qualifier> -> integer | boolean" << endl;
	}
	if (currentToken.lexeme == "integer" || currentToken.lexeme == "boolean") {
		string matchedType = currentToken.lexeme;
		AdvanceToken();
		return matchedType;
	}
	else {
		ErrorMessage("Expected type integer or boolean");
		return "";
	}
}

// R10. <Opt Declaration List> -> <Declaration List> | <Empty>
void RDP::OPTDeclarationsList() {
	DisplayCurrentToken();
	if (switch_) {
		outputFile << "<Opt Declaration List> -> <Declaration List> | <Empty>" << endl;
	}
	if (currentToken.lexeme == "integer" || currentToken.lexeme == "boolean") {
		DeclarationsList();
	}
}

// R11. <Declaration List> -> <Declaration>; <Declaration List Prime>
void RDP::DeclarationsList() {
	DisplayCurrentToken();
	if (switch_) {
		outputFile << "<Declaration List> -> <Declaration>; <Declaration List Prime>" << endl;
	}
	Declaration();
	if (currentToken.lexeme == ";") {
		AdvanceToken();
		DeclarationsListPrime();
	}
	else {
		ErrorMessage("Expected ';'");
	}
}

// R11'. <Declaration List Prime> -> <Declaration List> | <Empty>
void RDP::DeclarationsListPrime() {
	DisplayCurrentToken();
	if (switch_) {
		outputFile << "<Declaration List Prime> -> <Declaration List>" << endl;
	}
	if (currentToken.lexeme == "integer" || currentToken.lexeme == "boolean") {
		DeclarationsList();
	}
}

// R12. <Declaration> -> <Qualifier> <IDs>
void RDP::Declaration() {
	DisplayCurrentToken();
	if (switch_) {
		outputFile << "<Declaration> -> <Qualifier> <IDs>" << endl;
	}
	string declType = Qualifier();
	IDs("DECLARE", declType);
}

// R13. <IDs> -> <Identifier> <IDs Prime>
void RDP::IDs(string mode, string declType) {
	DisplayCurrentToken();
	if (switch_) {
		outputFile << "<IDs> -> <Identifier> <IDs'>" << endl;
	}
	if (currentToken.TokenType == "Identifier") {
		if (mode == "DECLARE") {
			insertSymbol(currentToken.lexeme, declType);
		}
		else if (mode == "SCAN") {
			int addr = lookupSymbol(currentToken.lexeme);
			if (addr == -1) {
				SemanticError("Undeclared identifier in get(): " + currentToken.lexeme);
			}
			gen_instr("STDIN");
			gen_instr("POPM", to_string(addr));
		}
		AdvanceToken();
		IDsPrime(mode, declType);
	}
	else {
		ErrorMessage("Expected Identifier");
	}
}

// R13'. <IDs Prime> -> , <IDs> | <Empty>
void RDP::IDsPrime(string mode, string declType) {
	if (currentToken.lexeme == ",") {
		DisplayCurrentToken();
		if (switch_) {
			outputFile << "<IDs Prime> -> , <IDs>" << endl;
		}
		AdvanceToken();
		IDs(mode, declType);
	}
}

// R14. <Statement List> -> <Statement> <Statement List Prime>
void RDP::StatementList() {
	if (switch_) {
		outputFile << "<Statement List> -> <Statement> <Statement List Prime>" << endl;
	}
	Statement();
	StatementListPrime();
}

// R14'. <Statement List Prime> -> <Statement List> | <Empty>
void RDP::StatementListPrime() {
	if (currentToken.lexeme == "{" || currentToken.TokenType == "Identifier" || currentToken.lexeme == "if"
		|| currentToken.lexeme == "put" || currentToken.lexeme == "get" || currentToken.lexeme == "while") {
		if (switch_) {
			outputFile << "<Statement List Prime> -> <Statement List>" << endl;
		}
		StatementList();
	}
}

// R15. <Statement> -> <Compound> | <Assign> | <If> | <Print> | <Scan> | <While>
void RDP::Statement() {
	if (currentToken.lexeme == "{") {
		if (switch_) outputFile << "<Statement> -> <Compound>" << endl;
		Compound();
	}
	else if (currentToken.TokenType == "Identifier") {
		if (switch_) outputFile << "<Statement> -> <Assign>" << endl;
		Assign();
	}
	else if (currentToken.lexeme == "if") {
		if (switch_) outputFile << "<Statement> -> <If>" << endl;
		If();
	}
	else if (currentToken.lexeme == "put") {
		if (switch_) outputFile << "<Statement> -> <Print>" << endl;
		Print();
	}
	else if (currentToken.lexeme == "get") {
		if (switch_) outputFile << "<Statement> -> <Scan>" << endl;
		Scan();
	}
	else if (currentToken.lexeme == "while") {
		if (switch_) outputFile << "<Statement> -> <While>" << endl;
		While();
	}
	else {
		ErrorMessage("Invalid statement start");
	}
}

// R16. <Compound> -> { <Statement List> }
void RDP::Compound() {
	if (switch_) {
		outputFile << "<Compound> -> { <Statement List> }" << endl;
	}
	if (currentToken.lexeme == "{") {
		DisplayCurrentToken();
		AdvanceToken();
		StatementList();
		if (currentToken.lexeme == "}") {
			DisplayCurrentToken();
			AdvanceToken();
		}
		else {
			ErrorMessage("Expected '}'");
		}
	}
	else {
		ErrorMessage("Expected '{'");
	}
}

// R17. <Assign> -> <Identifier> = <Expression> ;
void RDP::Assign() {
	if (switch_) {
		outputFile << "<Assign> -> <Identifier> = <Expression> ;" << endl;
	}
	if (currentToken.TokenType == "Identifier") {
		string lhsLexeme = currentToken.lexeme;
		int addr = lookupSymbol(lhsLexeme);
		if (addr == -1) {
			SemanticError("Undeclared identifier in assignment: " + lhsLexeme);
		}
		string lhsType = getSymbolType(lhsLexeme);

		DisplayCurrentToken();
		AdvanceToken();
		if (currentToken.lexeme == "=") {
			DisplayCurrentToken();
			AdvanceToken();
			string rhsType = Expression();
			if (lhsType != rhsType) {
				SemanticError("Type mismatch in assignment to '" + lhsLexeme + "' (" + lhsType + " = " + rhsType + ")");
			}
			gen_instr("POPM", to_string(addr));

			if (currentToken.lexeme == ";") {
				DisplayCurrentToken();
				AdvanceToken();
			}
			else {
				ErrorMessage("Expected ';'");
			}
		}
		else {
			ErrorMessage("Expected '='");
		}
	}
	else {
		ErrorMessage("Expected identifier at start of assignment");
	}
}


// R18. <If> -> if ( <Condition> ) <Statement> <If Prime>
void RDP::If() {
	if (switch_) {
		outputFile << "<If> -> if ( <Condition> ) <Statement> <If Prime>" << endl;
	}
	if (currentToken.lexeme == "if") {
		DisplayCurrentToken();
		AdvanceToken();
		if (currentToken.lexeme == "(") {
			DisplayCurrentToken();
			AdvanceToken();
			Condition();
			if (currentToken.lexeme == ")") {
				DisplayCurrentToken();
				AdvanceToken();

				int jumpzAddr = instr_address;
				gen_instr("JUMPZ", "0"); // Backpatched in IfPrime()

				Statement();
				IfPrime(jumpzAddr); // <-- FIXED LINE
			}
			else {
				ErrorMessage("Expected ')' after condition");
			}
		}
		else {
			ErrorMessage("Expected '(' after 'if'");
		}
	}
}

// Helper for R18' with backpatching: <If Prime> -> fi | else <Statement> fi
// (Update IfPrime signature in RDP.h to: void IfPrime(int jumpzAddr);)
void RDP::IfPrime(int jumpzAddr) {
	if (currentToken.lexeme == "fi") {
		DisplayCurrentToken();
		if (switch_) {
			outputFile << "<If Prime> -> fi" << endl;
		}
		AdvanceToken();
		instrTable[jumpzAddr].operand = to_string(instr_address);
	}
	else if (currentToken.lexeme == "else") {
		DisplayCurrentToken();
		if (switch_) {
			outputFile << "<If Prime> -> else <Statement> fi" << endl;
		}
		AdvanceToken();

		int jumpEndAddr = instr_address;
		gen_instr("JUMP", "0");
		instrTable[jumpzAddr].operand = to_string(instr_address);

		Statement();
		if (currentToken.lexeme == "fi") {
			DisplayCurrentToken();
			AdvanceToken();
			instrTable[jumpEndAddr].operand = to_string(instr_address);
		}
		else {
			ErrorMessage("Expected 'fi' to close");
		}
	}
	else {
		ErrorMessage("Expected 'fi' or 'else' in if statement");
	}
}

// R20. <Print> -> put ( <Expression> ) ;
void RDP::Print() {
	if (switch_) {
		outputFile << "<Print> -> put ( <Expression> ) ;" << endl;
	}
	if (currentToken.lexeme == "put") {
		DisplayCurrentToken();
		AdvanceToken();
		if (currentToken.lexeme == "(") {
			DisplayCurrentToken();
			AdvanceToken();
			Expression();
			gen_instr("STDOUT");
			if (currentToken.lexeme == ")") {
				DisplayCurrentToken();
				AdvanceToken();
				if (currentToken.lexeme == ";") {
					DisplayCurrentToken();
					AdvanceToken();
				}
				else {
					ErrorMessage("Expected ';' after 'put'");
				}
			}
			else {
				ErrorMessage("Expected ')' after put expression");
			}
		}
		else {
			ErrorMessage("Expected '(' after 'put'");
		}
	}
}

// R21. <Scan> -> get ( <IDs> ) ;
void RDP::Scan() {
	if (switch_) {
		outputFile << "<Scan> -> get ( <IDs> ) ;" << endl;
	}
	if (currentToken.lexeme == "get") {
		DisplayCurrentToken();
		AdvanceToken();
		if (currentToken.lexeme == "(") {
			DisplayCurrentToken();
			AdvanceToken();
			IDs("SCAN");
			if (currentToken.lexeme == ")") {
				DisplayCurrentToken();
				AdvanceToken();
				if (currentToken.lexeme == ";") {
					DisplayCurrentToken();
					AdvanceToken();
				}
				else {
					ErrorMessage("Expected ';' after get statement");
				}
			}
			else {
				ErrorMessage("Expected ')' after <IDs>");
			}
		}
		else {
			ErrorMessage("Expected '(' after 'get'");
		}
	}
}

// R22. <While> -> while ( <Condition> ) <Statement>
void RDP::While() {
	if (switch_) {
		outputFile << "<While> -> while ( <Condition> ) <Statement>" << endl;
	}
	if (currentToken.lexeme == "while") {
		DisplayCurrentToken();
		AdvanceToken();
		if (currentToken.lexeme == "(") {
			DisplayCurrentToken();
			AdvanceToken();

			int loopStartAddr = instr_address;
			gen_instr("LABEL");

			Condition();
			if (currentToken.lexeme == ")") {
				DisplayCurrentToken();
				AdvanceToken();

				int jumpzAddr = instr_address;
				gen_instr("JUMPZ", "0");

				Statement();

				gen_instr("JUMP", to_string(loopStartAddr));
				instrTable[jumpzAddr].operand = to_string(instr_address);
			}
			else {
				ErrorMessage("Expected ')' after while condition");
			}
		}
		else {
			ErrorMessage("Expected '(' after 'while'");
		}
	}
}

// R23. <Condition> -> <Expression> <Relop> <Expression>
void RDP::Condition() {
	if (switch_) {
		outputFile << "<Condition> -> <Expression> <Relop> <Expression>\n";
	}
	string leftType = Expression();
	string op = Relop();
	string rightType = Expression();

	if (leftType != rightType) {
		SemanticError("Type mismatch in condition (" + leftType + " " + op + " " + rightType + ")");
	}

	if (op == "==") gen_instr("EQU");
	else if (op == "!=") gen_instr("NEQ");
	else if (op == ">") gen_instr("GRT");
	else if (op == "<") gen_instr("LES");
	else if (op == "<=") gen_instr("LEQ");
	else if (op == ">=") gen_instr("GEQ");
}

// R24. <Relop> -> == | != | > | < | <= | >=
string RDP::Relop() {
	if (currentToken.lexeme == "==" || currentToken.lexeme == "!=" || currentToken.lexeme == ">"
		|| currentToken.lexeme == "<" || currentToken.lexeme == "<=" || currentToken.lexeme == ">=") {
		string op = currentToken.lexeme;
		if (switch_) {
			outputFile << "<Relop> -> " << op << "\n";
		}
		DisplayCurrentToken();
		AdvanceToken();
		return op;
	}
	else {
		ErrorMessage("Expected relational operator ==, !=, >, <, <=, >=");
		return "";
	}
}

// R25. <Expression> -> <Term> <Expression Prime>
string RDP::Expression() {
	if (switch_) {
		outputFile << "<Expression> -> <Term> <Expression Prime>\n";
	}
	string leftType = Term();
	return ExpressionPrime(leftType);
}

// R25'. <Expression Prime> -> + <Term> <Expression Prime> | - <Term> <Expression Prime> | <Empty>
string RDP::ExpressionPrime(string leftType) {
	if (currentToken.lexeme == "+") {
		if (switch_) {
			outputFile << "<Expression Prime> -> + <Term> <Expression Prime>\n";
		}
		DisplayCurrentToken();
		AdvanceToken();
		string rightType = Term();
		if (leftType != "integer" || rightType != "integer") {
			SemanticError("Arithmetic '+' requires integer operands (no booleans or conversions allowed).");
		}
		gen_instr("ADD");
		return ExpressionPrime("integer");
	}
	else if (currentToken.lexeme == "-") {
		if (switch_) {
			outputFile << "<Expression Prime> -> - <Term> <Expression Prime>\n";
		}
		DisplayCurrentToken();
		AdvanceToken();
		string rightType = Term();
		if (leftType != "integer" || rightType != "integer") {
			SemanticError("Arithmetic '-' requires integer operands (no booleans or conversions allowed).");
		}
		gen_instr("SUB");
		return ExpressionPrime("integer");
	}
	else {
		if (switch_) {
			outputFile << "<Expression Prime> -> ε\n";
		}
		return leftType;
	}
}

// R26. <Term> -> <Factor> <Term Prime>
string RDP::Term() {
	DisplayCurrentToken();
	if (switch_) {
		outputFile << "<Term> -> <Factor> <Term Prime>" << endl;
	}
	string leftType = Factor();
	return TermPrime(leftType);
}

// R26'. <Term Prime> -> * <Factor> <Term Prime> | / <Factor> <Term Prime> | <Empty>
string RDP::TermPrime(string leftType) {
	if (currentToken.lexeme == "*") {
		DisplayCurrentToken();
		if (switch_) {
			outputFile << "<Term Prime> -> * <Factor> <Term Prime>" << endl;
		}
		AdvanceToken();
		string rightType = Factor();
		if (leftType != "integer" || rightType != "integer") {
			SemanticError("Arithmetic '*' requires integer operands (no booleans or conversions allowed).");
		}
		gen_instr("MUL");
		return TermPrime("integer");
	}
	else if (currentToken.lexeme == "/") {
		DisplayCurrentToken();
		if (switch_) {
			outputFile << "<Term Prime> -> / <Factor> <Term Prime>" << endl;
		}
		AdvanceToken();
		string rightType = Factor();
		if (leftType != "integer" || rightType != "integer") {
			SemanticError("Arithmetic '/' requires integer operands (no booleans or conversions allowed).");
		}
		gen_instr("DIV");
		return TermPrime("integer");
	}
	else {
		if (switch_) {
			outputFile << "<Term Prime> -> ε" << endl;
		}
		return leftType;
	}
}

// R27. <Factor> -> - <Primary> | <Primary>
string RDP::Factor() {
	if (currentToken.lexeme == "-") {
		DisplayCurrentToken();
		if (switch_) {
			outputFile << "<Factor> -> - <Primary>" << endl;
		}
		AdvanceToken();
		gen_instr("PUSHI", "0");
		string primType = Primary();
		if (primType != "integer") {
			SemanticError("Unary '-' requires an integer operand.");
		}
		gen_instr("SUB");
		return "integer";
	}
	else {
		DisplayCurrentToken();
		if (switch_) {
			outputFile << "<Factor> -> <Primary>" << endl;
		}
		return Primary();
	}
}

// R28. <Primary> -> <Identifier> | <Integer> | ( <Expression> ) | true | false
string RDP::Primary() {
	DisplayCurrentToken();
	if (switch_) {
		outputFile << "<Primary> -> <Identifier> | <Integer> | ( <Expression> ) | true | false" << endl;
	}

	if (currentToken.TokenType == "Identifier") {
		int addr = lookupSymbol(currentToken.lexeme);
		if (addr == -1) {
			SemanticError("Undeclared identifier: " + currentToken.lexeme);
		}
		string idType = getSymbolType(currentToken.lexeme);
		gen_instr("PUSHM", to_string(addr));
		AdvanceToken();
		return idType;
	}
	else if (currentToken.TokenType == "Integer") {
		gen_instr("PUSHI", currentToken.lexeme);
		AdvanceToken();
		return "integer";
	}
	else if (currentToken.lexeme == "(") {
		AdvanceToken();
		string exprType = Expression();
		if (currentToken.lexeme == ")") {
			AdvanceToken();
			return exprType;
		}
		else {
			ErrorMessage("Expected ')'");
			return "";
		}
	}
	else if (currentToken.lexeme == "true") {
		gen_instr("PUSHI", "1");
		AdvanceToken();
		return "boolean";
	}
	else if (currentToken.lexeme == "false") {
		gen_instr("PUSHI", "0");
		AdvanceToken();
		return "boolean";
	}
	else {
		ErrorMessage("Invalid Primary");
		return "";
	}
}