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

void CompiledMap::DebugPrint_rescurive(Node* realNode, const std::vector<char>& i_Buffer, std::vector<char>& o_Buffer)
{
	if (realNode == NULL)
		return;

	std::vector<char> aBuffer(i_Buffer);
	char_t c = realNode->ch();
	if (c == 0)
	{
		aBuffer.push_back('=');
		o_Buffer.insert(o_Buffer.end(), aBuffer.begin(), aBuffer.end());
uint32* aValue = (uint32*)((size_t)realNode + sizeof(Node));
int a = -1, b = -1, d = -1;
if (aValue != NULL)
{
a = aValue[0];
b = aValue[1];
d = aValue[2];
}
		std::string aStr = StrFormat("<%d-%d-%d>;\n", a, b, d);
		o_Buffer.insert(o_Buffer.end(), aStr.begin(), aStr.end());
	}
	else
	{
		aBuffer.push_back(c);
		DebugPrint_rescurive(realNode + 1, aBuffer, o_Buffer);
	}

	if (realNode->alt() != 0)
		DebugPrint_rescurive(mNodes + realNode->alt(), aBuffer, o_Buffer);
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
