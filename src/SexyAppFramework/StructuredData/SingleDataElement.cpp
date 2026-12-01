//
//  SingleDataElement.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-01.
//

#include "SexyAppFramework/Common.h"
#include "SexyAppFramework/DescParser.h"

namespace Sexy
{

/////////////// Lifecycle ///////////////

SingleDataElement::SingleDataElement()
{
	mIsList = false;
	mValue = NULL;
}

SingleDataElement::SingleDataElement(const SexyString& theString) :
	mString(theString)
{
	mIsList = false;
	mValue = NULL;
}

SingleDataElement::~SingleDataElement()
{
	if (mValue != NULL)
		delete mValue;
}

DataElement* SingleDataElement::Duplicate()
{
	SingleDataElement* aSingleDataElement = new SingleDataElement(*this);
	if (mValue != NULL)
		aSingleDataElement->mValue = mValue->Duplicate();
	return aSingleDataElement;
}

}
