//
//  CompiledMap.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-03.
//

#include "SexyAppFramework/Common.h"

#include "SexyAppFramework/CompiledMap.h"

namespace Sexy
{

/////////////// Lifecycle ///////////////

CompiledMap::CompiledMap()
	: mNodes(NULL)
	, mNumNodes(0)
{
}

CompiledMap::CompiledMap(uint8* theBuffer, uint32 theSize)
{
	Init(theBuffer, theSize);
}

void CompiledMap::Init(uint8* theBuffer, uint32 theSize)
{
	mNodes = (Node*)theBuffer;
	mNumNodes = theSize / sizeof(Node);
}

/////////////// Accessors ///////////////

bool CompiledMap::Initialized()
{
	return mNodes != NULL;
}

/////////////// Lookup ///////////////

uint8* CompiledMap::Find(const char* theString)
{
	if (mNumNodes == 0)
		return NULL;

	return FindFast((const char_t*)theString);
}

uint8* CompiledMap::Find(const wchar_t* theString)
{
	return NULL;
}

uint8* CompiledMap::FindFast(const char_t* word)
{
	Node* node = mNodes;
	if (node == NULL)
		return NULL;

	while (node != NULL)
	{
		char_t c = toupper(*word);
		if (c == node->ch())
		{
			if (c == 0)
				return (uint8*)(node + 1);
			node++;
			word++;
		}
		else if (c < node->ch())
			return NULL;
		else
		{
			index_t alt = node->alt();
			node = mNodes + alt;
			if (alt == 0)
				return NULL;
		}
	}

	return NULL;
}

void CompiledMap::DebugPrint(std::string& o_str)
{
	OutputDebugStrF("==== DebugPrint Begin =====\n");
	std::vector<char> aBuffer;
	std::vector<char> aPrefix;
	DebugPrint_rescurive(mNodes, aPrefix, aBuffer);
	aBuffer.push_back(0);
	o_str = StrFormat("(mNumNodes=%d)", mNumNodes);
	o_str += aBuffer.data();
	OutputDebugStrF("%s\n", o_str.c_str());
	OutputDebugStrF("==== DebugPrint End =====\n");
}

} // namespace Sexy
