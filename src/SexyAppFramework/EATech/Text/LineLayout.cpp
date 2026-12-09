//
//  LineLayout.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-23.
//

#include "SexyAppFramework/Common.h"

#include <EAText/EATextTypesetter.h>

namespace EA
{
namespace Text
{

/////////////// Lifecycle ///////////////

void LineLayout::Clear(bool bThisArgumentIsDeprecated)
{
    mCharScheduleIndex = 0;
    mLineCount = 0;
    NewLine();
}

void LineLayout::NewLine()
{
    mCharArray.clear();
    mAnalysisInfoArray.clear();
    NewGlyphs();
}

void LineLayout::NewGlyphs()
{
    mGlyphArray.clear();
    mGlyphInfoArray.clear();
    mGlyphLayoutInfoArray.clear();
    mGlyphIndexArray.clear();
    mCharIndexArray.clear();
    memset(&mLineMetrics, 0, sizeof(mLineMetrics));
    mbSimpleLayout = false;
}

/////////////// Layout ///////////////

void LineLayout::OffsetSegment(float fDeltaX, float fDeltaY, index_t iGlyphBegin, index_t iGlyphEnd)
{
    if (fabsf(fDeltaX) > 0.1f || fabsf(fDeltaY) > 0.1f)
    {
        GlyphLayoutInfo* p = mGlyphLayoutInfoArray.begin() + iGlyphBegin;
        GlyphLayoutInfo* pEnd = mGlyphLayoutInfoArray.begin() + iGlyphEnd;
        for (; p < pEnd; ++p)
        {
            p->mfPenX += fDeltaX;
            p->mfPenY += fDeltaY;
            p->mfX1 += fDeltaX;
            p->mfY1 += fDeltaY;
            p->mfX2 += fDeltaX;
            p->mfY2 += fDeltaY;
        }
    }
}

void LineLayout::CalculateVisibleSpace()
{
    index_t n = mLineMetrics.mnLineLength;
    while (n)
    {
        Char c = mCharArray[n - 1];
        if (c != 0x20 && c != 0xA0 && c != 0x3000)
            break;
        n--;
    }
    mLineMetrics.mnVisibleLineLength = n;
    index_t iGlyph = GetGlyphIndexFromCharIndex(n);
    if (iGlyph)
    {
        const GlyphLayoutInfo& first = mGlyphLayoutInfoArray[0];
        const GlyphLayoutInfo& last = mGlyphLayoutInfoArray[iGlyph - 1];
        float fEnd = last.mfAdvance > 0.f ? last.mfPenX + last.mfAdvance : last.mfPenX;
        mLineMetrics.mfVisibleSpace = fEnd - first.mfPenX;
    }
    else
        mLineMetrics.mfVisibleSpace = 0.f;
}

index_t LineLayout::GetTextPositionFromDisplayPosition(float xPosition, float /*yPosition*/,
                                                       bool bRequireGlyphHit, PickType pickType,
                                                       GlyphSide& glyphSide, Direction layoutDirection) const
{
    index_t iChar = kIndexInvalid;

    Span span = { FLT_MAX, -FLT_MAX };

    for(index_t iGlyph = 0, iGlyphEnd = mGlyphLayoutInfoArray.size(); iGlyph < iGlyphEnd; ++iGlyph)
    {
        const GlyphLayoutInfo* const pGlyphLayoutInfo = &mGlyphLayoutInfoArray[iGlyph];

        float       fRelativeLogicalPosition = -1.f;
        const float fPositionBegin           = pGlyphLayoutInfo->mfPenX;
        const float fPositionEnd             = pGlyphLayoutInfo->mfPenX + pGlyphLayoutInfo->mfAdvance;

        if(fPositionBegin < fPositionEnd) // If the glyph is LTR...
        {
            if(fPositionBegin < span.mfBegin)
                span.mfBegin = fPositionBegin;

            if(fPositionEnd > span.mfEnd)
                span.mfEnd = fPositionEnd;

            if((xPosition >= fPositionBegin) && (xPosition < fPositionEnd))
            {
                fRelativeLogicalPosition = ((xPosition - fPositionBegin) / (fPositionEnd - fPositionBegin));
                glyphSide = ((fRelativeLogicalPosition < 0.5f) ? kGlyphSideBefore : kGlyphSideAfter);
            }
        }
        else if(fPositionBegin > fPositionEnd) // If the glyph is RTL...
        {
            if(fPositionEnd < span.mfBegin)
                span.mfBegin = fPositionEnd;

            if(fPositionBegin > span.mfEnd)
                span.mfEnd = fPositionBegin;

            if((xPosition >= fPositionEnd) && (xPosition < fPositionBegin))
            {
                fRelativeLogicalPosition = (1.f - ((xPosition - fPositionEnd) / (fPositionBegin - fPositionEnd)));
                glyphSide = ((fRelativeLogicalPosition < 0.5f) ? kGlyphSideBefore : kGlyphSideAfter);
            }
        }

        if(fRelativeLogicalPosition != -1.f) // If a hit was achieved above...
        {
            if((pickType == kPickTypeInsertion) && (glyphSide == kGlyphSideAfter))
            {
                glyphSide = kGlyphSideBefore;
                ++iGlyph;
            }

            iChar = GetCharIndexFromGlyphIndex(iGlyph);
            return iChar;
        }
    }

    if(!bRequireGlyphHit)
    {
        if(xPosition < span.mfBegin) // If sPosition is to the left of the glyphs...
        {
            if(layoutDirection == kDirectionLTR)
            {
                glyphSide = kGlyphSideBefore;
                iChar     = 0;
            }
            else
            {
                glyphSide = kGlyphSideAfter;
                iChar     = mCharArray.size();
            }
        }
        else // xPosition > fXMax
        {
            if(layoutDirection == kDirectionLTR)
            {
                glyphSide = kGlyphSideAfter;
                iChar     = mCharArray.empty() ? 0 : mCharArray.size() - 1;
            }
            else
            {
                glyphSide = kGlyphSideBefore;
                iChar     = 0;
            }
        }
    }

    return iChar;
}

void LineLayout::GetBoundingBox(float& w, float& h, bool bVisible)
{
    if (bVisible)
        w = mLineMetrics.mfSpace;
    else
    {
        if (mLineMetrics.mfVisibleSpace == 0)
            CalculateVisibleSpace();
        w = mLineMetrics.mfVisibleSpace;
    }

    if (!mGlyphLayoutInfoArray.empty())
    {
        const GlyphLayoutInfo& gliFirst = mGlyphLayoutInfoArray.front();
        const GlyphLayoutInfo& gliLast = mGlyphLayoutInfoArray.back();
        const float fLineHeight = GetLineHeight();

        h = fabsf(gliFirst.mfPenY - gliLast.mfPenY);
        h += fLineHeight;
    }
    else
        h = 0;
}

void LineLayout::Append(const LineLayout& lineLayout, int componentFlags)
{
    mLineMetrics.mnVisibleLineLength = 0;
    mLineMetrics.mnLineLength += lineLayout.mLineMetrics.mnLineLength;
    mLineMetrics.mfSpace = std::max(mLineMetrics.mfSpace, lineLayout.mLineMetrics.mfSpace);
    mLineMetrics.mfVisibleSpace = std::max(mLineMetrics.mfVisibleSpace, lineLayout.mLineMetrics.mfVisibleSpace);
    mLineMetrics.mfBaseline = std::max(mLineMetrics.mfBaseline, lineLayout.mLineMetrics.mfBaseline);
    mLineMetrics.mfDescent = std::min(mLineMetrics.mfDescent, lineLayout.mLineMetrics.mfDescent);

    if ((componentFlags & (kComponentCharArray | kComponentGlyphArray | kComponentGlyphIndexArray)) ==
        (kComponentCharArray | kComponentGlyphArray | kComponentGlyphIndexArray))
    {
        index_t nGlyphs = mGlyphArray.size();
        index_t nOld = mGlyphIndexArray.size();
        mGlyphIndexArray.insert(mGlyphIndexArray.end(), lineLayout.mGlyphIndexArray.begin(), lineLayout.mGlyphIndexArray.end());
        index_t* p = mGlyphIndexArray.begin() + nOld;
        index_t* pEnd = p + lineLayout.mGlyphIndexArray.size();
        for (; p < pEnd; ++p)
            *p += nGlyphs;
    }

    if ((componentFlags & (kComponentCharArray | kComponentGlyphArray | kComponentCharIndexArray)) ==
        (kComponentCharArray | kComponentGlyphArray | kComponentCharIndexArray))
    {
        index_t nChars = mCharArray.size();
        index_t nOld = mCharIndexArray.size();
        mCharIndexArray.insert(mCharIndexArray.end(), lineLayout.mCharIndexArray.begin(), lineLayout.mCharIndexArray.end());
        index_t* p = mCharIndexArray.begin() + nOld;
        index_t* pEnd = p + lineLayout.mCharIndexArray.size();
        for (; p < pEnd; ++p)
            *p += nChars;
    }

    if (componentFlags & kComponentCharArray)
        mCharArray += lineLayout.mCharArray;
    if (componentFlags & kComponentCharAnalysis)
        mAnalysisInfoArray.insert(mAnalysisInfoArray.end(), lineLayout.mAnalysisInfoArray.begin(), lineLayout.mAnalysisInfoArray.end());
    if (componentFlags & kComponentGlyphArray)
        mGlyphArray.insert(mGlyphArray.end(), lineLayout.mGlyphArray.begin(), lineLayout.mGlyphArray.end());
    if (componentFlags & kComponentGlyphInfoArray)
        mGlyphInfoArray.insert(mGlyphInfoArray.end(), lineLayout.mGlyphInfoArray.begin(), lineLayout.mGlyphInfoArray.end());
    if (componentFlags & kComponentGlyphLayoutInfoArray)
        mGlyphLayoutInfoArray.insert(mGlyphLayoutInfoArray.end(), lineLayout.mGlyphLayoutInfoArray.begin(), lineLayout.mGlyphLayoutInfoArray.end());
}

}
}
