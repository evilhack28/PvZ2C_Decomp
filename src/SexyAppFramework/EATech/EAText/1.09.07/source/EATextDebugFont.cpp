//
//  EATextDebugFont.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-20.
//
/*
Copyright (C) 2004, 2009, 2010, 2012 Electronic Arts, Inc.  All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions
are met:

1.  Redistributions of source code must retain the above copyright
    notice, this list of conditions and the following disclaimer.
2.  Redistributions in binary form must reproduce the above copyright
    notice, this list of conditions and the following disclaimer in the
    documentation and/or other materials provided with the distribution.
3.  Neither the name of Electronic Arts, Inc. ("EA") nor the names of
    its contributors may be used to endorse or promote products derived
    from this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY ELECTRONIC ARTS AND ITS CONTRIBUTORS "AS IS" AND ANY
EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
DISCLAIMED. IN NO EVENT SHALL ELECTRONIC ARTS OR ITS CONTRIBUTORS BE LIABLE FOR ANY
DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
(INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
(INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF
THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*/

///////////////////////////////////////////////////////////////////////////////
// EATextDebugFont.cpp
// By Paul Pedriana - 2007
//
///////////////////////////////////////////////////////////////////////////////

#include <EAText/EATextDebugFont.h>
#include EA_ASSERT_HEADER

namespace EA
{

namespace Text
{

///////////////////////////////////////////////////////////////////////////////
// DebugFont
///////////////////////////////////////////////////////////////////////////////

// bool DebugFont::Close()
// {
//     bool bReturnValue = OutlineFont::Close();
// 
//     // Do something here?
// 
//     return bReturnValue;
// }

// bool DebugFont::RenderGlyphBitmap(const GlyphBitmap** pGlyphBitmap, GlyphId glyphId, uint32_t renderFlags, float fXFraction, float fYFraction)
// {
//     bool bReturnValue = OutlineFont::RenderGlyphBitmap(pGlyphBitmap, glyphId, renderFlags, fXFraction, fYFraction);
// 
//     // Do something here?
// 
//     return bReturnValue;
// }

// void DebugFont::DoneGlyphBitmap(const GlyphBitmap* pGlyphBitmap)
// {
//     OutlineFont::DoneGlyphBitmap(pGlyphBitmap);
// }

OutlineFont::OutlineFont(Allocator::ICoreAllocator* pCoreAllocator)
  : Font(pCoreAllocator),
    mFontDescription(),
    mFontMetrics(),
    mGlyphMetricsMap(EA::Allocator::EASTLICoreAllocator(EATEXT_ALLOC_PREFIX "OutlineFont/GlyphMetricsMap", mpCoreAllocator)),
    mGlyphBitmap(),
    mnRenderCount(0),
    mDPI(EATEXT_DPI),
    mbEffectsInitialized(false),
    mbFontMetricsCalculated(false),
    mbEnableHinting(true),
    mbUseAutoHinting(false),
    mbLCD(false),
    mbOpened(false),
    mbFontHasUsefulHinting(true),
    mpEffectsProcessor(NULL),
    mpFaceData(NULL),
    mSupportedChars(EA::Allocator::EASTLICoreAllocator(EATEXT_ALLOC_PREFIX "OutlineFont/SupportedChars", mpCoreAllocator))
{
    #if EATEXT_OPENTYPE_ENABLED
        mbOTFEnabled = false;
        mOTF.SetAllocator(mpCoreAllocator);
    #endif

    #if EATEXT_USE_FREETYPE
        mpFTSize  = NULL;
    #else
        mpFFMemObject = NULL;
        mpFFT2K       = NULL;
        mnFFError     = 0;

        #if !EATEXT_SHARED_FF_SFNT_ENABLED
            mpFFFont = NULL;
        #endif
    #endif
}

} // namespace Text

} // namespace EA
