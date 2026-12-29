//
//  CPrsCSTNode.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-30.
//  From FEAST FeastPrsMain.cpp (Parsing).
//

#include "FeastInternal.h"

namespace FEAST {

class CPrsASTNode;

class CPrsCSTNode
{
public:
	CPrsASTNode* astNode; // abstract syntax tree node if applicable
    CPrsCSTNode* parent; // parent node, created by reduction
    CPrsCSTNode* firstChild; // first child of this parent, source of reduction
    CPrsCSTNode* nextSibling; // subsequent children in same parent
    SLexToken token; // used by terminals only, lexer token for this rule
    void* ruleInternal; // internal use only - left-side rule this node represents
    void* prodInternal; // internal use only - for nonterminals, production which led to this rule (null for terminals)

	void* operator new (size_t size);
	void operator delete (void* ptr);

	CPrsCSTNode();
	~CPrsCSTNode();

	NBool NodeDestroy();
	const NChar* NodeGetName();
	SLexToken* NodeGetToken();
};

class CPrsParseRule
{
public:
    char* ruleName; // rule name (left-hand side result)
	char* ruleNameOrg; // original rule name (no wacky prefixes etc)
	char* ruleAlias; // rule alias, if any
};

/////////////// Lifecycle ///////////////

CPrsCSTNode::CPrsCSTNode()
{
	astNode = NULL;
	parent = firstChild = nextSibling = NULL;
	token.mTag = 0;
	ruleInternal = prodInternal = NULL;
}

CPrsCSTNode::~CPrsCSTNode()
{
	while (firstChild)
	{
		CPrsCSTNode* next = firstChild->nextSibling;
		delete firstChild;
		firstChild = next;
	}
}

/////////////// IPrsNode ///////////////

NBool CPrsCSTNode::NodeDestroy()
{
	delete this;
	return(1);
}

const NChar* CPrsCSTNode::NodeGetName()
{
	if (!ruleInternal)
		return("");
	CPrsParseRule* rule = (CPrsParseRule*)ruleInternal;
	NChar* rname = rule->ruleAlias;
	if (!rname)
		rname = rule->ruleNameOrg;
	if (!rname)
		rname = rule->ruleName;
	return(rname);
}

SLexToken* CPrsCSTNode::NodeGetToken() { return(token.mTag ? &token : NULL); }

} // namespace FEAST
