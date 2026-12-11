#ifndef RDP_H
#define RDP_H

#include <vector>
#include <string>
#include <fstream>
#include "Lexer.h"

using namespace std;

struct SymbolEntry {
	string lexeme;
	int address;
	string type; // "integer" or "boolean"
};

struct Instruction {
	int address;
	string op;
	string operand;
};

class RDP {
public:
	RDP() {} // Default Constructor
	RDP(const vector<Token>& tokens, const string& filename) {
		Tokens = tokens;
		outputFile.open(filename);
	}

	void parse();
	void AdvanceToken();
	void DisplayCurrentToken();

	// Simplified Rat26F Grammar Rules (No Functions, No 'real' type)
	void RAT26F();
	string Qualifier();
	void OPTDeclarationsList();
	void DeclarationsList();
	void DeclarationsListPrime();
	void Declaration();
	void IDs(string mode, string declType = "");
	void IDsPrime(string mode, string declType = "");
	void StatementList();
	void StatementListPrime();
	void Statement();
	void Compound();
	void Assign();
	void If();
	void IfPrime(int jumpzAddr);
	void Print();
	void Scan();
	void While();
	void Condition();
	string Relop();
	string Expression();
	string ExpressionPrime(string leftType);
	string Term();
	string TermPrime(string leftType);
	string Factor();
	string Primary();

	// Symbol Table & Code Generation Helpers
	int lookupSymbol(string lexeme);
	string getSymbolType(string lexeme);
	void insertSymbol(string lexeme, string type);
	void printSymbolTable();
	void gen_instr(string op, string operand = "");
	void printInstructions();

private:
	void ErrorMessage(string message);
	void SemanticError(string message);

	ofstream outputFile;
	bool switch_ = false; // Set to false for clean Assignment 3 assembly + symbol table output
	bool hasError = false;
	vector<Token> Tokens;

	Token currentToken;
	size_t currentTokenindex = 0;

	// Symbol Table State
	vector<SymbolEntry> symbolTable;
	int Memory_address = 10000;

	// Assembly Instruction Table State (1-indexed, holds > 1000 instructions)
	Instruction instrTable[1005];
	int instr_address = 1;
};

#endif