//
//  PrimeTextPotentialText.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-10-19.
//

#include "SexyAppFramework/Common.h"
#include "SexyAppFramework/PrimeText/PrimeTextPotentialText.h"
#include "SexyAppFramework/PrimeText/PrimeTypeface.h"
#include "SexyAppFramework/PrimeText/PrimeGlyphMesh.h"

using namespace Sexy;

/////////////// Lifecycle ///////////////

PrimeText_PotentialText::PrimeText_PotentialText()
{
	mTypeface = NULL;
	mRegion = TextRegionInvalid;
	mWidth = 0;
	mHeight = 0;
}

PrimeText_PotentialText::~PrimeText_PotentialText()
{
}

/////////////// Accessors ///////////////

void PrimeText_PotentialText::SetOptionalParameters(PrimeTextExtraParameters* optionalParameters)
{
	if (optionalParameters)
	{
		mOptionalParameters = *optionalParameters;
		mHasOptionalParameters = true;
	}
	else
		mHasOptionalParameters = false;
}

/////////////// Prepare ///////////////

PrimeGlyphMesh* PrimeText_PotentialText::Prepare()
{
	PrimeGlyphMesh* aMesh = NULL;
	switch (mRegion)
	{
	case TextRegionSimple:
		aMesh = mTypeface->PrepareString_Simple(mX, mY, mText, mColor);
		break;
	case TextRegionLine:
		aMesh = mTypeface->PrepareString_Line(mX, mY, mWidth, mText, mHorizAlign, mColor);
		break;
	case TextRegionParagraph:
		aMesh = mTypeface->PrepareString_Paragraph(mX, mY, mWidth, mHeight, mText, mHorizAlign, mVertAlign, mColor);
		break;
	default:
		break;
	}

	if (mHasOptionalParameters)
		mTypeface->ApplyOptionalParameters(aMesh, &mOptionalParameters, mX, mY, mWidth, mHeight);
	return aMesh;
}

/////////////// Builders ///////////////

PrimeText_PotentialText* Sexy::BuildPotentialText_Simple(PrimeTypeface* typeface, int x, int y, SexyString text, Color color)
{
	PrimeText_PotentialText* aPotentialText = new PrimeText_PotentialText();
	aPotentialText->mTypeface = typeface;
	aPotentialText->mX = x;
	aPotentialText->mY = y;
	aPotentialText->mText = text;
	aPotentialText->mColor = color;
	aPotentialText->mRegion = PrimeText_PotentialText::TextRegionSimple;
	return aPotentialText;
}

PrimeText_PotentialText* Sexy::BuildPotentialText_Line(PrimeTypeface* typeface, float x, float y, float width, SexyString text, EA::Text::HAlignment alignment, Color color)
{
	PrimeText_PotentialText* aPotentialText = new PrimeText_PotentialText();
	aPotentialText->mTypeface = typeface;
	aPotentialText->mX = x;
	aPotentialText->mY = y;
	aPotentialText->mWidth = width;
	aPotentialText->mText = text;
	aPotentialText->mHorizAlign = alignment;
	aPotentialText->mColor = color;
	aPotentialText->mRegion = PrimeText_PotentialText::TextRegionLine;
	return aPotentialText;
}

PrimeText_PotentialText* Sexy::BuildPotentialText_Paragraph(PrimeTypeface* typeface, float x, float y, float width, float height, SexyString text, EA::Text::HAlignment alignmentHorizontal, EA::Text::VAlignment alignmentVertical, Color color)
{
	PrimeText_PotentialText* aPotentialText = new PrimeText_PotentialText();
	aPotentialText->mTypeface = typeface;
	aPotentialText->mX = x;
	aPotentialText->mY = y;
	aPotentialText->mWidth = width;
	aPotentialText->mHeight = height;
	aPotentialText->mText = text;
	aPotentialText->mHorizAlign = alignmentHorizontal;
	aPotentialText->mVertAlign = alignmentVertical;
	aPotentialText->mColor = color;
	aPotentialText->mRegion = PrimeText_PotentialText::TextRegionParagraph;
	return aPotentialText;
}

PrimeText_PotentialText* Sexy::BuildPotentialText_Paragraph(PrimeTypeface* typeface, Rect location, SexyString text, EA::Text::HAlignment alignmentHorizontal, EA::Text::VAlignment alignmentVertical, Color color)
{
	PrimeText_PotentialText* aPotentialText = new PrimeText_PotentialText();
	aPotentialText->mTypeface = typeface;
	aPotentialText->mX = location.mX;
	aPotentialText->mY = location.mY;
	aPotentialText->mWidth = location.mWidth;
	aPotentialText->mHeight = location.mHeight;
	aPotentialText->mText = text;
	aPotentialText->mHorizAlign = alignmentHorizontal;
	aPotentialText->mVertAlign = alignmentVertical;
	aPotentialText->mColor = color;
	aPotentialText->mRegion = PrimeText_PotentialText::TextRegionParagraph;
	return aPotentialText;
}
