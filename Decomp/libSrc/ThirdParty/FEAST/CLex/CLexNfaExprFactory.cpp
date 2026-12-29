//
//  CLexNfaExprFactory.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-30.
//  From FEAST FeastLexMain.cpp (Lexical Analysis).
//

#include "FeastInternal.h"

namespace FEAST {

typedef NDword dword;

class CLexNfaNode;
class CLexNfaExpr;

class CLexNfaExprFactory
{
public:
    dword numExprs, maxExprs;
    CLexNfaExpr* exprs;

    CLexNfaExprFactory(dword exprCount);
    ~CLexNfaExprFactory();
    CLexNfaExpr* AllocExpr();
    CLexNfaExpr* ExprForId(dword id);
    dword IdForExpr(CLexNfaExpr* expr);
};

class CLexNfaExpr
{
public:
    CLexNfaNode* first;
    CLexNfaNode* last;
};

/////////////// Lifecycle ///////////////

CLexNfaExprFactory::CLexNfaExprFactory(dword exprCount) { numExprs = 0; maxExprs = exprCount; exprs = LIB_Malloc(CLexNfaExpr, maxExprs); }
CLexNfaExprFactory::~CLexNfaExprFactory() { if (exprs) LIB_Free(exprs); }

/////////////// Expressions ///////////////

CLexNfaExpr* CLexNfaExprFactory::AllocExpr()
{
    if (numExprs >= maxExprs)
        LIB_Errorf("CLexNfaExprFactory: AllocExpr limit exceeded (%d)", maxExprs);
    numExprs++;
    return(&exprs[numExprs-1]);
}
CLexNfaExpr* CLexNfaExprFactory::ExprForId(dword id) { return(&exprs[id]); }
dword CLexNfaExprFactory::IdForExpr(CLexNfaExpr* expr) { return((dword)(expr - exprs)); }

} // namespace FEAST
