//
//  IPrsParser.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-30.
//  From FEAST FeastPrsMain.cpp (Parsing).
//

#include "FeastInternal.h"

namespace FEAST {

typedef NDword dword;

class CPrsParseProd;

class CPrsParseRule
{
public:
    char* ruleName; // rule name (left-hand side result)
	char* ruleNameOrg; // original rule name (no wacky prefixes etc)
	char* ruleAlias; // rule alias, if any
    dword flags; // RULEF_ flags
    dword index; // index in rule pool
    dword lexTag; // lexer tag (terminals only)
    CPrsParseProd* firstProduction; // first in list of productions (nonterminals only)
	NDword termAstNodeTag; // tag of AST node to generate (terminals only, since terminals don't have any productions)

    CPrsParseRule();
    ~CPrsParseRule();
};

class CPrsParseStateProd
{
public:
    CPrsParseStateProd* next; // next kernel item production
    CPrsParseProd* prod; // actual rule production
    dword dotPos; // closure dot position (0=start, prod->numItems=end)
    int closureFlag; // closure has been performance (used during state generation)
};

class CPrsParseState
{
public:
    CPrsParseStateProd* firstProd; // first kernel item production
    CPrsParseState** nextRuleStates; // [numRules]
    bool partitioningFlag; // used during partitioning stage
};

class CPrsParser
: public IPrsParser
{
public:
	void* operator new(size_t size);
	void operator delete(void* ptr);

    CPrsParseRule rulePool[512];
    dword rulePoolIndex;
    CPrsParseState statePool[1024];
    dword statePoolIndex;
    CPrsParseStateProd stateProdPool[16384];
    dword stateProdPoolIndex;
	ILexLexer* prodLexer;
	NChar errorStr[1024];
	NDword errorLine, errorColumn;
    ILexLexer* lexer;
    bool finalized;
	dword lookaheadLimit;

	CPrsParser();
	~CPrsParser();

	// IPrsParser
	NBool PrsDestroy();
	ILexLexer* PrsGetLexer();
	bool PrsRegisterT(const char* inRule, unsigned long inLexTag, unsigned long inNodeTag);
	bool PrsRegisterNT(const char* inRule, const char* inProduction, unsigned long inNodeTag);
	bool PrsBuild();
	bool PrsSetRuleAlias(const char* inRule, const char* inAlias);
	IPrsNode* PrsExecute(const char* inText, unsigned long inTabSpacing);
	char* PrsGetLastError(unsigned long* outLine, unsigned long* outColumn);
};

/////////////// CPrsParseRule ///////////////

CPrsParseRule::CPrsParseRule()
{
	ruleName = ruleNameOrg = ruleAlias = NULL;
	firstProduction = NULL;
	flags = index = lexTag = termAstNodeTag = 0;
}

/////////////// IPrsParser ///////////////

IPrsParser* IPrsParser::PrsCreate(unsigned long inLookAhead)
{
	CPrsParser* prs = new CPrsParser;
	prs->lookaheadLimit = inLookAhead;
	return(prs);
}

} // namespace FEAST
