//
//  CLexNfaNodeFactory.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-30.
//  From FEAST FeastLexMain.cpp (Lexical Analysis).
//

#include "FeastInternal.h"
#include <string.h>

namespace FEAST {

typedef NDword dword;
typedef NByte byte;

typedef void (*tokenInterceptFunc_t)(ILexLexer*, SLexToken*);

class CLexBitSet
{
public:
	byte *data;
	dword size, sizeInBytes;

    void Init(int s)
	{
		size = s;
		sizeInBytes = (s + 7) >> 3;
		data = LIB_Malloc(byte, sizeInBytes);
		memset(data, 0, sizeInBytes);
	}
    CLexBitSet(int s) { Init(s); }
    ~CLexBitSet() { if (data) LIB_Free(data); }
};

class CLexNfaNode;

class CLexNfaNodeFactory
{
public:
    dword numNodes, maxNodes;
    CLexNfaNode* nodes;

    CLexNfaNodeFactory(dword nodeCount);
    ~CLexNfaNodeFactory();
    CLexNfaNode* AllocNode();
    CLexNfaNode* NodeForId(dword id);
    dword IdForNode(CLexNfaNode* node);
};

class CLexNfaNode
{
public:
    dword flags; // NFANF_ flags
    dword tag; // token tag
    byte edge; // single-character edge if flags indicate, zero if unused (since zero edges are illegal)
    byte priority; // priority level
    CLexNfaNode* link1; // next node (null if none)
    CLexNfaNode* link2; // another node for epsilon edges, null if unused
    tokenInterceptFunc_t tokenFunc; // intercept function, null if unused
    CLexBitSet edgeSet; // multiple-character set if flags indicate
};

/////////////// Lifecycle ///////////////

CLexNfaNodeFactory::CLexNfaNodeFactory(dword nodeCount)
{
	numNodes = 0;
	maxNodes = nodeCount;
	nodes = LIB_Malloc(CLexNfaNode, maxNodes);
}
CLexNfaNodeFactory::~CLexNfaNodeFactory()
{
	if (nodes)
	{
		for (dword i=0;i<numNodes;++i)
			nodes[i].~CLexNfaNode();
		LIB_Free(nodes);
	}
}

/////////////// Nodes ///////////////

CLexNfaNode* CLexNfaNodeFactory::AllocNode()
{
    if (numNodes >= maxNodes)
        LIB_Errorf("CLexNfaNodeFactory: AllocNode limit exceeded (%d)", maxNodes);
    numNodes++;
    return(&nodes[numNodes-1]);
}
CLexNfaNode* CLexNfaNodeFactory::NodeForId(dword id) { return(&nodes[id]); }
dword CLexNfaNodeFactory::IdForNode(CLexNfaNode* node) { return((dword)(node - nodes)); }

} // namespace FEAST
