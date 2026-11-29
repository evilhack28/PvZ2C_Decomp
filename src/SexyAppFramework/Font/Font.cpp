//
//  Font.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-19.
//

#include "SexyAppFramework/Common.h"

#include "Font.h"
#include "ReflectionBuilder.h"
#include "ResourceManager.h"
#include "Graphics.h"

using namespace Sexy;

/////////////// Lifecycle ///////////////

Font::Font()
{
	mAscent = 0;
	mHeight = 0;
	mAscentPadding = 0;
	mLineSpacingOffset = 0;
}

Font::Font(const Font& theFont) :
	mAscent(theFont.mAscent),
	mAscentPadding(theFont.mAscentPadding),
	mHeight(theFont.mHeight),
	mLineSpacingOffset(theFont.mLineSpacingOffset)
{
}

Font::~Font()
{
}

/////////////// Accessors ///////////////

int Font::GetAscent()
{
	return mAscent;
}

int Font::GetAscentPadding()
{
	return mAscentPadding;
}

int Font::GetDescent()
{
	return mHeight - mAscent;
}

int Font::GetHeight()
{
	return mHeight;
}

int Font::GetLineSpacingOffset()
{
	return mLineSpacingOffset;
}

int Font::GetLineSpacing()
{
	return mHeight + mLineSpacingOffset;
}

/////////////// Measuring ///////////////

int Font::StringWidth(const SexyString& theString)
{
	return 0;
}

int Font::CharWidth(SexyChar theChar)
{
	SexyString aString(1, theChar);
	return StringWidth(aString);
}

int Font::CharWidthKern(SexyChar theChar, SexyChar thePrevChar)
{
	return CharWidth(theChar);
}

int Font::SizeString_Line(SexyString text)
{
	return StringWidth(text);
}

void Font::SizeString_Paragraph(SexyString text, int& x, int& y, float layoutWidth)
{
	x = 0;
	y = 0;
	for (size_t i = 0; i < text.length(); i++)
	{
		x += GetCharWidth(text[i]);
		if (x >= layoutWidth || text[i] == '\n')
		{
			x = 0;
			y += GetLineHeight() + GetLineSpacing();
		}
	}
}

float Font::GetLineHeight()
{
	return GetHeight();
}

float Font::GetCharWidth(SexyChar thisChar)
{
	return CharWidth(thisChar);
}

float Font::GetCharWidthKern(SexyChar curChar, SexyChar prevChar)
{
	return CharWidthKern(curChar, prevChar);
}

/////////////// Drawing ///////////////

void Font::DrawString_Simple(Sexy::Graphics* g, float x, float y, SexyString text, Sexy::Color color, PrimeTextExtraParameters* optionalParameters)
{
	g->PopState();
	g->SetFont(this);
	g->SetColor(color);
	g->WriteString(text, x, y);
	g->PushState();
}

void Font::DrawString_Line(Sexy::Graphics* g, float x, float y, float width, SexyString text, EA::Text::HAlignment alignment, Sexy::Color color, PrimeTextExtraParameters* optionalParameters)
{
	g->PopState();
	int aJustification = -1;
	if (alignment == EA::Text::kHACenter)
		aJustification = 0;
	else if (alignment == EA::Text::kHARight)
		aJustification = 1;
	g->SetFont(this);
	g->SetColor(color);
	g->WriteString(text, x, y, width, aJustification);
	g->PushState();
}

void Font::DrawString_Paragraph(Sexy::Graphics* g, float x, float y, float width, float height, SexyString text, EA::Text::HAlignment alignmentHorizontal, EA::Text::VAlignment alignmentVertical, Sexy::Color color, PrimeTextExtraParameters* optionalParameters)
{
	g->PopState();
	int aJustification = -1;
	if (alignmentHorizontal == EA::Text::kHACenter)
		aJustification = 0;
	else if (alignmentHorizontal == EA::Text::kHARight)
		aJustification = 1;
	g->SetFont(this);
	g->SetColor(color);
	g->WriteWordWrapped(Rect(x, y, width, height), text, -1, aJustification);
	g->PushState();
}

void Font::DrawString_Paragraph(Sexy::Graphics* g, Rect extents, SexyString text, EA::Text::HAlignment alignmentHorizontal, EA::Text::VAlignment alignmentVertical, Sexy::Color color, PrimeTextExtraParameters* optionalParameters)
{
	g->PopState();
	int aJustification = -1;
	if (alignmentHorizontal == EA::Text::kHACenter)
		aJustification = 0;
	else if (alignmentHorizontal == EA::Text::kHARight)
		aJustification = 1;
	g->SetFont(this);
	g->SetColor(color);
	g->WriteWordWrapped(extents, text, -1, aJustification);
	g->PushState();
}

void Font::DrawString(Graphics* g, int theX, int theY, const SexyString& theString, const Color& theColor, const Rect& theClipRect)
{
}

void Font::DrawString_Typesetter(Sexy::Graphics* g, EA::Text::Typesetter& typesetter, float fRectHeight, bool useTypesetterColorChanges)
{
}

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT_ABSTRACT(Font);

void Font::StaticClassInit()
{
	StaticGetClass()->SetInfoClass(InfoClass::StaticGetClass());
}
