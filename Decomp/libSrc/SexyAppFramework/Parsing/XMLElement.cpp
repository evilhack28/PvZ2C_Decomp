//
//  XMLElement.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-08.
//

#include "SexyAppFramework/Common.h"

#include "XMLParser.h"

using namespace Sexy;

/////////////// Accessors ///////////////

bool XMLElement::GetAttributeBool(const SexyString& theKey, bool theDefaultValue)
{
	XMLParamMap::iterator anItr = mAttributes.find(theKey);
	if (anItr == mAttributes.end())
		return theDefaultValue;

	const SexyString& aValue = anItr->second;
	if (aValue.empty())
		return true;

	if (sexystricmp(aValue.c_str(), _S("true")) == 0 || sexystricmp(aValue.c_str(), _S("1")) == 0)
		return true;

	if (sexystricmp(aValue.c_str(), _S("false")) == 0 || sexystricmp(aValue.c_str(), _S("0")) == 0)
		return false;

	return theDefaultValue;
}
