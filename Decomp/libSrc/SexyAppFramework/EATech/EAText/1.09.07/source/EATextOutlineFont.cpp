//
//  EATextOutlineFont.cpp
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
// EATextOutlineFont.cpp
//
// By Paul Pedriana
//
///////////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
// FreeType Settings
// 
//     Setting                                      Explanation
//     ------------------------------------------------------------------------
//     FT_CONFIG_OPTION_SUBPIXEL_RENDERING          Needed if you want to do LCD-specific smoothing. Note that there are Microsoft patent issues related to this.
//     TT_CONFIG_OPTION_BYTECODE_INTERPRETER        Needed if you want to use hinting present in TrueType-based fonts.
//     TT_CONFIG_OPTION_UNPATENTED_HINTING          Needed if you want to draw certain unusual Asian fonts but you have TT_CONFIG_OPTION_BYTECODE_INTERPRETER disabled. 
//
//
///////////////////////////////////////////////////////////////////////////////

#include <EAText/EATextOutlineFont.h>
#include <EAText/EATextScript.h>
#include <EAText/EATextFontServer.h>
#include <EAStdC/EAString.h>
using namespace EA::StdC;
#include <EAIO/EAStreamFixedMemory.h>
#include <coreallocator/icoreallocatormacros.h>
#include <math.h>
#include EA_ASSERT_HEADER

#if EATEXT_EFFECTS_ENABLED
    #include <EAText/EATextEffects.h>
#endif

#if EATEXT_USE_FREETYPE
    #include <ft2build.h>
    #include FT_FREETYPE_H      // #include <freetype/freetype.h>
    #include FT_SIZES_H         // #include <freetype/ftsizes.h>
    #include FT_SFNT_NAMES_H    // #include <freetype/ftsnames.h>
    #include FT_TRUETYPE_IDS_H  // #include <freetype/ttnameid.h>
#endif

#define FTFontUnitsToFloat(x) (FFFixed26ToFloat(FT_MulFix((x), mpFaceData->mpFTFace->size->metrics.x_scale)))

#define FFFloatToFixed16(x) ((int32_t)((x) * 65536.f))
#define FFFloatToFixed26(x) ((int32_t)((x) * 64.f))

#define FFFixed16ToFloat(x) (((float)(x) * (1.f / 65536.f))) // 1/65536 optimizes to an exact floating point constant, as 65536 is a power of 2.
#define FFFixed26ToFloat(x) (((float)(x) * (1.f / 64.f)))    // 1/64 optimizes to an exact floating point constant, as 65536 is a power of 2.

namespace EA
{

namespace Text
{

#if EATEXT_USE_FREETYPE
    extern volatile FT_Library gFTLibrary;

    static unsigned long FT_Stream_Io(FT_Stream stream, unsigned long offset, unsigned char* buffer, unsigned long count)
    {
        IO::IStream* const pStream = (IO::IStream*)stream->descriptor.pointer;

        if(pStream->SetPosition((IO::off_type)offset) && count)  // count is zero when FreeType wants to simply seek to a position.
        {
            const uint32_t nActualSize = (uint32_t)pStream->Read(buffer, (IO::size_type)count);

            if(nActualSize == (uint32_t)count)
                return nActualSize;
        }

        return 0;  // FreeType doesn't document what an error return value should be.
    }

    static void FT_Stream_Close(FT_Stream /*stream*/)
    {
        // We don't close the stream here, because we manage stream 
        // lifetime at a higher level. We do this because two fonts 
        // could be sharing the same stream and we don't want one
        // font to close the stream of another font.
    }
#endif

///////////////////////////////////////////////////////////////////////////////
// FaceData
///////////////////////////////////////////////////////////////////////////////

    #if EATEXT_USE_FREETYPE
    #endif

    #if EATEXT_USE_FREETYPE
     #endif

FaceData::FaceData(Allocator::ICoreAllocator* pCoreAllocator)
  : mpFFMemObject(NULL),
    mpFFInputStream(NULL),
    mpCoreAllocator(pCoreAllocator),
    mRefCount(0)
{
}

FaceData::~FaceData()
{
    int nFFError = 0;

    if(mpFFInputStream)
    {
        Delete_InputStream(mpFFInputStream, &nFFError);
        mpFFInputStream = NULL;
    }

    if(mpFFMemObject)
    {
        tsi_DeleteMemhandler(mpFFMemObject);
        mpFFMemObject = NULL;
    }
}

int FaceData::AddRef()
{
    EA_ASSERT(mRefCount < 5000); // Sanity check.
    return ++mRefCount;
}

int FaceData::Release()
{
    int32_t rc = mRefCount.Decrement();
    if(rc)
        return rc;

    this->~FaceData();
    mpCoreAllocator->Free(this);

    return 0;
}

///////////////////////////////////////////////////////////////////////////////
// OutlineFont
///////////////////////////////////////////////////////////////////////////////

    #if EATEXT_OPENTYPE_ENABLED
    #endif
    #if EATEXT_USE_FREETYPE
     #endif

OutlineFont::OutlineFont(const OutlineFont& outlineFont)
  : Font(outlineFont)
{
    operator=(outlineFont);
}

OutlineFont& OutlineFont::operator=(const OutlineFont&)
{
    EA_FAIL(); // This is not yet supported.
    return *this;
}

OutlineFont::~OutlineFont()
{
    OutlineFont::Close(); // Call OutlineFont::Close instead of just Close because Close may be a virtual function, and this is a destructor and vtables don't work in destructors.
}

static int ReadFileDataFunc(void* id, uint8* dest_ram, uint32 offset, int32 numBytes)
{
    IO::IStream* const pStream = (IO::IStream*)id;

    if(!pStream->SetPosition(offset))
        return -1;

    return ((int32)pStream->Read(dest_ram, numBytes) == numBytes) ? 0 : -1;
}

FaceData* OutlineFont::CreateFaceData(Allocator::ICoreAllocator* pAllocator, IO::IStream* pStream,
                                                 const void* pSourceData, uint32_t nSourceSize, int nFaceIndex)
{
    FaceData* pFaceData = (FaceData*)pAllocator->Alloc(sizeof(FaceData), EATEXT_ALLOC_PREFIX "FaceData", 0);

    if(pFaceData)
    {
        new(pFaceData) FaceData(pAllocator);
        pFaceData->AddRef();

        int nFFError = 0;

        pFaceData->mpFFMemObject = tsi_NewCustomSizeMemhandler(&nFFError, 16);

        if(pStream)
            pFaceData->mpFFInputStream = New_NonRamInputStream(pFaceData->mpFFMemObject, pStream, ReadFileDataFunc, pStream->GetSize(), &nFFError);
        else
            pFaceData->mpFFInputStream = New_InputStream3(pFaceData->mpFFMemObject, (uint8*)pSourceData, nSourceSize, &nFFError);
    }

    return pFaceData;
}

bool OutlineFont::Open(const void* pSourceData, uint32_t nSourceSize, int nFaceIndex)
{
    bool bReturnValue;

    if(mbOpened)
        bReturnValue = true;
    else
    {
        bReturnValue = false;

        if(pSourceData)
        {
            if(!mpFaceData)
                mpFaceData = CreateFaceData(mpCoreAllocator, NULL, pSourceData, nSourceSize, nFaceIndex);

            if(mpFaceData)
            {
                mpFaceData->mMutex.Lock();
                bReturnValue = OpenInternal(nFaceIndex);
                if(mpFaceData)
                    mpFaceData->mMutex.Unlock();
            }
        }

        if(!bReturnValue)
            Close();

        mbOpened = bReturnValue;
    }

    return bReturnValue;
}

bool OutlineFont::SetTransform(float f00, float f01, float f10, float f11)
{
    EA::Thread::AutoFutex autoMutex(mpFaceData->mMutex);

    if(!mpFFT2K)
        return false;

    T2K_TRANS_MATRIX trans;
    trans.t00 = (F16Dot16)(f00 * 65536.f);
    trans.t01 = (F16Dot16)(f01 * 65536.f);
    trans.t10 = (F16Dot16)(f10 * 65536.f);
    trans.t11 = (F16Dot16)(f11 * 65536.f);

    T2K_NewTransformation(mpFFT2K, true, mDPI, mDPI, &trans, true, &mnFFError);

    if(mnFFError == 0)
    {
        mFontMetrics.mfSize         = 0.f;
        mFontMetrics.mPitch         = mFontDescription.mPitch;
        mFontMetrics.mfHAdvanceXMax = mpFFT2K->xMaxLinearAdvanceWidth / 65536.f;
        mFontMetrics.mfAscent       = mpFFT2K->yAscender / 65536.f;

        if(mpFFT2K->yDescender > 0)
            mpFFT2K->yDescender = -mpFFT2K->yDescender;

        mFontMetrics.mfDescent      = mpFFT2K->yDescender / 65536.f;
        mFontMetrics.mfLeading      = mpFFT2K->yLineGap / 65536.f;
        mFontMetrics.mfBaseline     = (mpFFT2K->yAscender + mpFFT2K->yLineGap) / 65536.f;
        mFontMetrics.mfLineHeight   = (mpFFT2K->yAscender + mpFFT2K->yLineGap - mpFFT2K->yDescender) / 65536.f;

        if((mFontMetrics.mfBaseline != (float)(int)mFontMetrics.mfBaseline) || (mFontMetrics.mfDescent != (float)(int)mFontMetrics.mfDescent))
            mFontMetrics.mfLineHeight += 1.f;

        mFontMetrics.mfXHeight              = mFontMetrics.mfAscent * 0.5f;
        mFontMetrics.mfCapsHeight           = mFontMetrics.mfAscent;
        mFontMetrics.mfUnderlinePosition    = mpFFT2K->yUnderlinePosition / 65536.f;
        mFontMetrics.mfUnderlineThickness   = mpFFT2K->xUnderlineThickness / 65536.f;
        mFontMetrics.mfLinethroughPosition  = mFontMetrics.mfAscent * 0.5f;
        mFontMetrics.mfLinethroughThickness = mFontMetrics.mfUnderlineThickness;
        mFontMetrics.mfOverlinePosition     = mFontMetrics.mfAscent + 1.f + mFontMetrics.mfUnderlineThickness * 0.5f;
        mFontMetrics.mfOverlineThickness    = mFontMetrics.mfUnderlineThickness;

        if(mpFFT2K->horizontalFontMetricsAreValid && (mpFFT2K->vert_yMaxLinearAdvanceWidth > 0))
            mFontMetrics.mfVAdvanceYMax = mpFFT2K->vert_yMaxLinearAdvanceWidth / 65536.f;
        else
            mFontMetrics.mfVAdvanceYMax = mFontMetrics.mfLineHeight;

        mbFontMetricsCalculated = (mFontDescription.mEffect == kEffectNone);
    }

    return (mnFFError == 0);
}

bool OutlineFont::SetTransform(float fSize, float /*fAngle*/, float /*fSkew*/)
{
    EA::Thread::AutoFutex autoMutex(mpFaceData->mMutex);

    bool bResult = SetTransform(fSize, 0.f, 0.f, fSize);

    if(bResult)
    {
        mFontDescription.mfSize = fSize;
        mFontMetrics.mfSize     = fSize;

        if(mFontMetrics.mfUnderlineThickness == 0)
            mFontMetrics.mfUnderlineThickness = ceilf(fSize / 16);
        if(mFontMetrics.mfLinethroughThickness == 0)
            mFontMetrics.mfLinethroughThickness = ceilf(fSize / 16);
        if(mFontMetrics.mfOverlineThickness == 0)
            mFontMetrics.mfOverlineThickness = ceilf(fSize / 16);
    }

    return bResult;
}

bool OutlineFont::GetKerning(GlyphId g1, GlyphId g2, Kerning& kerning, int direction, bool /*bHorizontalLayout*/)
{
    EA::Thread::AutoFutex autoMutex(mpFaceData->mMutex);

    if(!mpFFT2K)
        return false;

    bool bReturnValue = false;

    if(mpFFT2K->font->kern && (mFontMetrics.mPitch != kPitchFixed))
    {
        if(EA_UNLIKELY(direction % 2)) // If RTL...
            eastl::swap(g1, g2);

        int16 xKern, yKern;
        GetSfntClassKernValue(mpFFT2K->font, g1, g2, &xKern, &yKern);

        if(xKern)
        {
            F16Dot16 x, y;
            T2K_TransformXFunits(mpFFT2K, xKern, &x, &y);

            kerning.mfKernX = x * (1.f / 65536.f);
            kerning.mfKernY = y * (1.f / 65536.f);
            bReturnValue = true;
        }
    }

    if(!bReturnValue)
    {
        kerning.mfKernX = 0.f;
        kerning.mfKernY = 0.f;
    }

    return bReturnValue;
}

bool OutlineFont::Close()
{
    if(mpEffectsProcessor)
    {
        CORE_DELETE(mpCoreAllocator, mpEffectsProcessor);
        mpEffectsProcessor = NULL;
    }

    if(mpFFT2K)
    {
        DeleteT2K(mpFFT2K, &mnFFError);
        mpFFT2K = NULL;
    }

    if(mpFFFont)
    {
        FF_Delete_sfntClass(mpFFFont, &mnFFError);
        mpFFFont = NULL;
    }

    if(mpFaceData)
    {
        mpFaceData->Release();
        mpFaceData = NULL;
    }

    if(mpFFMemObject)
    {
        tsi_DeleteMemhandler(mpFFMemObject);
        mpFFMemObject = NULL;
    }

    if(mpStream)
    {
        mpStream->Release();
        mpStream = NULL;
    }

    mSupportedChars.clear();
    mnRenderCount = 0;

    return true;
}

void OutlineFont::SetAllocator(Allocator::ICoreAllocator* pCoreAllocator)
{
    Font::SetAllocator(pCoreAllocator);

    mGlyphMetricsMap.get_allocator().set_allocator(pCoreAllocator);
    mSupportedChars.get_container().get_allocator().set_allocator(pCoreAllocator);

    #if EATEXT_OPENTYPE_ENABLED
        mOTF.SetAllocator(pCoreAllocator);
    #endif
}

void OutlineFont::SetFaceData(FaceData* pFaceData)
{
    if(mpFaceData != pFaceData)
    {
        if(pFaceData)
            pFaceData->AddRef();

        if(mpFaceData)
            mpFaceData->Release();

        mpFaceData = pFaceData;
    }
}

        #if EATEXT_USE_FREETYPE
                #ifdef EA_DEBUG // We won't be using mpFTStream, so zero it in debug builds so it doesn't confuse us while looking at it in a debugger.
                #endif
        #endif

                #if EATEXT_OPENTYPE_ENABLED
                #endif

void OutlineFont::SetOption(int32_t option, int32_t value)
{
    // We don't lock any mutex because these options must be used before the font is opened.

    switch (option)
    {
        #if EATEXT_OPENTYPE_ENABLED
        case kOptionOpenTypeFeatures:
            mbOTFEnabled = (value != 0);
            break;
        #endif

        case kOptionDPI:
            EA_ASSERT(value > 0);
            mDPI = (int16_t)value;
            break;

        case kOptionEnableHinting:
            // Note that the font might lack hinting or have useless hinting, in which case this option has no effect.
            mbEnableHinting = (value != 0);
            break;

        case kOptionUseAutoHinting:
            mbUseAutoHinting = (value != 0);
            break;

        case kOptionLCD:
            mbLCD = (value != 0);
            break;

        //case kOptionEnableDirectGlyphCacheUse:
        //    // Doesn't apply to OutlineFonts
        //    break;
    }
}

    #if EATEXT_WEAK_HINTING_DETECTION_ENABLED
    #endif
    #if EATEXT_USE_FREETYPE
            #if EATEXT_WEAK_HINTING_DETECTION_ENABLED
            #endif
    #endif

    #if EATEXT_EFFECTS_ENABLED
    #endif
    #if EATEXT_USE_FREETYPE
     #endif

FontType OutlineFont::GetFontType()
{
    return (mbOpened ? kFontTypeOutline : kFontTypeUnknown);
}

OutlineFont::BitmapFormat OutlineFont::GetBitmapFormat() const
{
    if(mFontDescription.mEffect == kEffectNone)
        return (mFontDescription.mSmooth == kSmoothEnabled) ? kBFGrayscale : kBFMonochrome;

    // As of this writing, effects are always done as ARGB and not RGBA or something else.
    return kBFARGB;
}

bool OutlineFont::GetFontDescription(FontDescription& fontDescription)
{
    if(GetFontType() != kFontTypeUnknown)
    {
        fontDescription = mFontDescription;
        return true;
    }

    return false;
}

        #if EATEXT_EFFECTS_ENABLED
        #endif

        #if EATEXT_USE_FREETYPE
        #endif
            #if EATEXT_EFFECTS_ENABLED
            #else
            #endif
            #if EATEXT_USE_FREETYPE
            #endif

    #if EATEXT_USE_FREETYPE
            #if EATEXT_VERTICAL_ENABLED
            #endif
    #endif

    #if EATEXT_USE_FREETYPE
    #endif
        #if EATEXT_USE_FREETYPE
        #endif

    #if EATEXT_USE_FREETYPE
    #endif
        #if EATEXT_USE_FREETYPE
        #endif

bool OutlineFont::IsCharSupported(Char c, Script /*script*/)
{
    return mSupportedChars.test((eastl_size_t)c, false);

    /* Reference implementation which is slower:
    #if EATEXT_USE_FREETYPE
        EA_ASSERT(gFTLibrary && mpFaceData->mpFTFace);  // If this fails then Open wasn't successfully executed.
        if(!gFTLibrary || !mpFaceData->mpFTFace)
            return false;
        // FreeType returns 0 for a non-existing glyph. Which is a problem since it doesn't tell you if there was an error.
        return FT_Get_Char_Index(mpFaceData->mpFTFace, c) != 0;
     #endif
    */
}

    #if EATEXT_USE_FREETYPE
    #endif
    #if (EATEXT_KERNING_SUPPORT > 0)
        #if EATEXT_USE_FREETYPE
        #endif
    #endif

float OutlineFont::GetSize() const
{
    return mFontDescription.mfSize;
}

     #if EATEXT_USE_FREETYPE
    #endif

    #if EATEXT_USE_FREETYPE
    #endif

void OutlineFont::SetSmoothing(Smooth smooth)
{
    EA_ASSERT_MESSAGE(mnRenderCount == 0, "OutlineFont::SetSmoothing: Should not set smoothing after glyphs have been rendered. Use a different font.");

    // Find a way to assert that we haven't started rendering characters yet.
    // If we have started rendering characters, the result is that glyph metrics might become inaccurate.
    mFontDescription.mSmooth = smooth;
}

    #if EATEXT_EFFECTS_ENABLED
    #endif

void OutlineFont::SetEffect(uint32_t effect, float fParamX, float fParamY, Color BaseColor, Color EffectColor, Color HighlightColor)
{
    mFontDescription.mEffect          = effect;
    mFontDescription.mfEffectX        = fParamX;
    mFontDescription.mfEffectY        = fParamY;
    mFontDescription.mEffectBaseColor = BaseColor;
    mFontDescription.mEffectColor     = EffectColor;
    mFontDescription.mHighLightColor  = HighlightColor;

    #if EATEXT_EFFECTS_ENABLED
        if(effect)
        {
            if(!mpEffectsProcessor)
            {
                mpEffectsProcessor = CORE_NEW(mpCoreAllocator, EATEXT_ALLOC_PREFIX "EffectsProcessor", 0) EffectsProcessor(mpCoreAllocator);
                EA_ASSERT(mpEffectsProcessor);
                mbFontMetricsCalculated = false;
            }
        }
    #endif
}

void OutlineFont::InitEffectsProcessor()
{
    #if EATEXT_EFFECTS_ENABLED
        EA_ASSERT(mpEffectsProcessor);

        mbEffectsInitialized = true;

        // Possibly create an effects processor.
        if(!mpEffectsProcessor)
        {
            mpEffectsProcessor = CORE_NEW(mpCoreAllocator, EATEXT_ALLOC_PREFIX "EffectsProcessor", 0) EffectsProcessor(mpCoreAllocator);
            EA_ASSERT(mpEffectsProcessor);
            mbFontMetricsCalculated = false;
        }

        const EIWord* pInstructionList = NULL;
        uint32_t      instructionCount = 0;
        bool          bResult = false;
        EffectsState  es;

        // Provide emulation support for the deprecated enumerated effects types. 
        // It is expected that the new EATextEffects be used instead, as it is more flexible and powerful.
        switch(mFontDescription.mEffect)
        {
            case kEffectOutline:
            {
                es.SetGlyphColor(mFontDescription.mEffectColor);
                es.SetGlyphBrush(kBSRound, 1 + ((int32_t)mFontDescription.mfEffectX * 2), .5, 1.f);
                es.DrawGlyphSmearOutline();
                es.Merge();
                es.Clear();
                es.SetGlyphColor(mFontDescription.mEffectBaseColor);
                es.DrawGlyph();
                es.Merge();
                es.SetGlyphHSpace(1, 0);
                pInstructionList = es.mInstructionList;
                instructionCount = es.mInstructionListSize;
                bResult = true;
                break;
            }

            case kEffectShadow:
            {
                es.SetGlyphColor(mFontDescription.mEffectColor);
                es.SetGlyphOffset((int32_t)mFontDescription.mfEffectX, (int32_t)mFontDescription.mfEffectY);
                es.DrawGlyph();
                es.ApplyBoxBlur(2, 1.1f, 2);
                es.Merge();
                es.Clear();
                es.SetGlyphColor(mFontDescription.mEffectBaseColor);
                es.SetGlyphOffset(0, 0);
                es.DrawGlyph();
                es.Merge();
                es.SetGlyphHSpace(1, 0);
                pInstructionList = es.mInstructionList;
                instructionCount = es.mInstructionListSize;
                bResult = true;
                break;
            }

            case kEffectRaised:
            case kEffectDepressed:
                // The previous versiosn of these were so lame that nobody used them.
                // So we just ignore them here.
                break;

            default:
                // Effects are identified by id and are registered with the FontServer.
                // Here we retrieve the effect definition from the FontServer and give 
                // it to the EffectProcessor.
                FontServer* const pFontServer = EA::Text::GetFontServer(false);
                EA_ASSERT(pFontServer); // If this fails then most likely you forgot to call SetFontServer with your FontServer.

                bResult = pFontServer->GetEffect(mFontDescription.mEffect, pInstructionList, instructionCount);
                EA_ASSERT(bResult); // If this fails then most likely you forgot to add the effect to the FontServer or you forgot to call SetFontServer with your FontServer.
                break;
        }


        if(bResult)
        {
            EffectsState* const pEffectsState = mpEffectsProcessor->GetEffectsState();
            pEffectsState->AppendInstructionList(pInstructionList, instructionCount);
        }
    #endif
}

bool OutlineFont::Open(IO::IStream* pStream, int nFaceIndex)
{
    bool bReturnValue;

    if(mbOpened)
        bReturnValue = true;
    else
    {
        bReturnValue = false;

        if(pStream && pStream->GetAccessFlags())
        {
            if(!mpFaceData)
                mpFaceData = CreateFaceData(mpCoreAllocator, pStream, NULL, 0, nFaceIndex);

            if(mpFaceData)
            {
                mpFaceData->mMutex.Lock();
                bReturnValue = OpenInternal(nFaceIndex);

                if(bReturnValue)
                {
                    mpStream = pStream;
                    mpStream->AddRef();
                }

                if(bReturnValue && mbOTFEnabled)
                    mOTF.Load(mpStream);

                if(mpFaceData)
                    mpFaceData->mMutex.Unlock();
            }
        }

        if(!bReturnValue)
            Close();

        mbOpened = bReturnValue;
    }

    return bReturnValue;
}

void OutlineFont::ResetEffectBitmaps()
{
    EffectsProcessor::ResetEffectBitmaps();
}

    #if EATEXT_EFFECTS_ENABLED
    #endif

    #if EATEXT_USE_FREETYPE
    #endif
   #if EATEXT_USE_FREETYPE
   #endif
            #if EATEXT_USE_FREETYPE
            #endif
                #if EATEXT_EFFECTS_ENABLED
                #endif
                #if EATEXT_USE_FREETYPE
                #endif
                #if EATEXT_GLYPH_PIXEL_FIXING_ENABLED
                #endif

    #if EATEXT_EFFECTS_ENABLED
    #endif
    #if EATEXT_USE_FREETYPE
    #endif

OTF* OutlineFont::GetOTF()
{
    #if EATEXT_OPENTYPE_ENABLED
        return &mOTF;
    #else
        return NULL;
    #endif
}

// Undefine values defined earlier.
#undef FFFloatToFixed16
#undef FFFloatToFixed26
#undef FFFixed16ToFloat
#undef FFFixed26ToFloat

uint32_t OutlineFont::GetGlyphIds(const Char* pCharArray, uint32_t nCharArrayCount, GlyphId* pGlyphIdArray, 
                                    bool bUseReplacementGlyph, const uint32_t nGlyphIdStride, bool bWriteInvalidGlyphs)
{
    #if EATEXT_USE_FREETYPE
        EA_ASSERT(gFTLibrary && mpFaceData->mpFTFace);  // If this fails then Open wasn't successfully executed.
        if(!gFTLibrary || !mpFaceData->mpFTFace)
            return 0;
    #else
        EA::Thread::AutoFutex autoMutex(mpFaceData->mMutex);

        if(!mpFFT2K)
            return 0;
    #endif

    GlyphId     glyphId;    // Scratch memory in case pGlyphIdArray is NULL.
    const Char* pChar       = pCharArray;
    const Char* pCharEnd    = pCharArray + nCharArrayCount;
    GlyphId*    pGlyphId    = pGlyphIdArray ? pGlyphIdArray : &glyphId;
    uint32_t    glyphCount  = 0;

    while(pChar < pCharEnd)
    {
        #if EATEXT_USE_FREETYPE
             // FreeType returns 0 for a non-existing glyph. Which is a problem since it doesn't tell you if there was an error.
            const GlyphId g = (GlyphId)FT_Get_Char_Index(mpFaceData->mpFTFace, *pChar);

            // Currently there is no known way to tell if FT_Get_Char_Index has failed and is returning the 0 glyph index due to an error or because it's the first glyph.
            bool bGlyphOK = (g != 0); // We can only hope that there isn't some real character at position zero.
        #else
            const GlyphId g = (GlyphId)T2K_GetGlyphIndex(mpFFT2K, *pChar, &mnFFError);
            bool bGlyphOK = (g != 0) || FF_GlyphExists(mpFFT2K, *pChar, g, &mnFFError);
        #endif

        if(bGlyphOK) // The large majority of the time this will be true.
            *pGlyphId = g;
        else
        {
            bGlyphOK = true;

            if(IsCharZeroWidth(*pChar))
                *pGlyphId = kGlyphIdZeroWidth;
            else if(bUseReplacementGlyph)
                *pGlyphId = mReplacementGlyphId;
            else if(bWriteInvalidGlyphs)
                *pGlyphId = kGlyphIdInvalid;
            else
                bGlyphOK = false;
        }

        if(bGlyphOK)
        {
            glyphCount++;

            if(pGlyphIdArray)
                pGlyphId = (GlyphId*)((char*)pGlyphId + nGlyphIdStride);
        }

        pChar++;
    }

    return glyphCount;
}

uint32_t OutlineFont::GetGlyphIds(const char8_t* pCharArray, uint32_t nCharArrayCount, GlyphId* pGlyphIdArray, 
                                    bool bUseReplacementGlyph, const uint32_t nGlyphIdStride, bool bWriteInvalidGlyphs)
{
    #if EATEXT_USE_FREETYPE
        EA_ASSERT(gFTLibrary && mpFaceData->mpFTFace);  // If this fails then Open wasn't successfully executed.
        if(!gFTLibrary || !mpFaceData->mpFTFace)
            return 0;
    #else
        if(!mpFFT2K)
            return 0;
    #endif

    GlyphId        glyphId;    // Scratch memory in case pGlyphIdArray is NULL.
    const char8_t* pChar       = pCharArray;
    const char8_t* pCharEnd    = pCharArray + nCharArrayCount;
    GlyphId*       pGlyphId    = pGlyphIdArray ? pGlyphIdArray : &glyphId;
    uint32_t       glyphCount  = 0;

    while(pChar < pCharEnd)
    {
        #if EATEXT_USE_FREETYPE
             // FreeType returns 0 for a non-existing glyph. Which is a problem since it doesn't tell you if there was an error.
            const GlyphId g = (GlyphId)FT_Get_Char_Index(mpFaceData->mpFTFace, (uint8_t)*pChar);

            // Currently there is no known way to tell if FT_Get_Char_Index has failed and is returning the 0 glyph index due to an error or because it's the first glyph.
            bool bGlyphOK = (g != 0); // We can only hope that there isn't some real character at position zero.
        #else
            const GlyphId g = (GlyphId)T2K_GetGlyphIndex(mpFFT2K, (uint8_t)*pChar, &mnFFError);
            bool bGlyphOK = (g != 0) || FF_GlyphExists(mpFFT2K, (uint8_t)*pChar, g, &mnFFError);
        #endif

        if(bGlyphOK) // The large majority of the time this will be true.
            *pGlyphId = g;
        else
        {
            bGlyphOK = true;

            if(IsCharZeroWidth((uint8_t)*pChar))
                *pGlyphId = kGlyphIdZeroWidth;
            else if(bUseReplacementGlyph)
                *pGlyphId = mReplacementGlyphId;
            else if(bWriteInvalidGlyphs)
                *pGlyphId = kGlyphIdInvalid;
            else
                bGlyphOK = false;
        }

        if(bGlyphOK)
        {
            glyphCount++;

            if(pGlyphIdArray)
                pGlyphId = (GlyphId*)((char*)pGlyphId + nGlyphIdStride);
        }

        pChar++;
    }

    return glyphCount;
}

bool OutlineFont::RenderGlyphBitmap(const GlyphBitmap** pGlyphBitmap, GlyphId glyphId, uint32_t /*renderFlags*/, float fXFraction, float fYFraction)
{
    #if EATEXT_USE_FREETYPE
        EA_ASSERT(gFTLibrary); // gFTLibrary is initialized in the EA::Text::Init function, which the app must call on startup.
        EA_ASSERT(mpFaceData->mpFTFace && pGlyphBitmap && (mFontMetrics.mfSize > 0));  // If this fails then Open wasn't successfully executed or SetTransform wasn't successfully executed after Open.
    #endif

    mpFaceData->mMutex.Lock();

   #if EATEXT_USE_FREETYPE
    if(mpFaceData->mpFTFace)
   #else
    if(mpFFT2K)
   #endif
    {
        if(EA_UNLIKELY(glyphId == kGlyphIdZeroWidth))
        {
            mGlyphBitmap.mnWidth       = 0;
            mGlyphBitmap.mnHeight      = 0;
            mGlyphBitmap.mnStride      = 0;
            //mGlyphBitmap.mBitmapFormat = kBFGrayscale;
            mGlyphBitmap.mBitmapFormat = (mFontDescription.mSmooth == kSmoothEnabled) ? kBFGrayscale : kBFMonochrome;
            mGlyphBitmap.mpData        = 0;
            mGlyphBitmap.mGlyphMetrics = mGlyphMetricsMap[kGlyphIdZeroWidth];

           *pGlyphBitmap = &mGlyphBitmap;

            // Note that we are leaving here with the mutex still locked. 
            // It will be unlocked in DoneGlyphBitmap().
            return true;
        }
        else
        {
            if(mFontDescription.mEffect)
            {
                #if EATEXT_EFFECTS_ENABLED
                    // The first time we try to render an effect, we initialize the EffectsProcessor.
                    if(!mbEffectsInitialized)
                        InitEffectsProcessor();

                    EffectsProcessor::BeginEffectBitmapsUse(this, mpCoreAllocator);
                    mpEffectsProcessor->Execute(this, glyphId);

                    // We don't call mpEffectsProcessor->EndBitmapUse until the DoneGlyphBitmap function. This is because 
                    // in this function we hand over the bitmap bits to the caller and the caller notifies us that he's done
                    // with the data by calling DoneGlyphBitmap. We then in turn call mpEffectsProcessor->EndBitmapUse.

                    EffectsState* const pEffectsState = mpEffectsProcessor->GetEffectsState();
                    const GlyphMetrics& glyphMetrics = pEffectsState->mGlyphMetrics;

                    mGlyphBitmap.mGlyphMetrics = glyphMetrics;
                    mGlyphBitmap.mnWidth       = (uint32_t)pEffectsState->mActualGlyphRight  - pEffectsState->mActualGlyphLeft;
                    mGlyphBitmap.mnHeight      = (uint32_t)pEffectsState->mActualGlyphBottom - pEffectsState->mActualGlyphTop;
                    mGlyphBitmap.mnStride      = (uint32_t)pEffectsState->mEffectsBitmaps.mBaseImage.mnStride;
                    mGlyphBitmap.mpData        = pEffectsState->mEffectsBitmaps.mBaseImage.GetPixelPtr(pEffectsState->mActualGlyphLeft, pEffectsState->mActualGlyphTop);
                    mGlyphBitmap.mBitmapFormat = kBFARGB; // As of this writing, effects are always done as ARGB and not RGBA or something else.

                    if(mGlyphMetricsMap.find(glyphId) == mGlyphMetricsMap.end()) // If the glyph metrics aren't already cached...
                    {
                        const GlyphMetricsMap::value_type mapEntry(glyphId, glyphMetrics);
                        mGlyphMetricsMap.insert(mapEntry);
                    }

                    *pGlyphBitmap = &mGlyphBitmap;

                    return true;
                #endif
            }
            else
            {
                int8_t xFraction, yFraction; // These are values from -64 to +63; +16 means a quarter pixel adjustment rightward or downward.

                if(fXFraction)
                    xFraction = (int8_t)(fXFraction * 64.f);
                else
                    xFraction = 0;

                if(fYFraction)
                    yFraction = (int8_t)(fYFraction * 64.f);
                else
                    yFraction = 0;

                #if EATEXT_USE_FREETYPE
                    EA_UNUSED(xFraction); // These variables are not currently used by this code, 
                    EA_UNUSED(yFraction); // but we need to make 'unused variable' warnings go away.

                    FT_Error nFTError = FT_Activate_Size(mpFTSize);
                    EA_ASSERT(nFTError == 0);
                    EA_UNUSED(nFTError);

                    // FreeType is a little confusing about load flags, load target flags and render flags. 
                    // You pass FT_LOAD and FT_LOAD_TARGET flags to FT_Load_Glyph, and you pass 
                    // FT_RENDER_MODE flags to FT_Render_Glyph. Its a little confusing because their 
                    // names overlap in ways that make it easy to get confused about the effect of each.
                    //
                    // For FreeType, we take 'smoothing enabled' to mean hinting disabled. 

                    int32_t loadFlags       = 0;        // Any of FT_LOAD_DEFAULT, FT_LOAD_NO_HINTING, FT_LOAD_NO_BITMAP, FT_LOAD_FORCE_AUTOHINT, FT_LOAD_PEDANTIC.
                    int32_t loadTargetFlags = 0;        // One of FT_LOAD_TARGET_NORMAL, FT_LOAD_TARGET_LCD or FT_LOAD_TARGET_LIGHT. Don't want FT_LOAD_TARGET_MONO, as that targets the hinting algorithm at a true monochrome video screen and is not the same as rendering in mono.

                    if(mbUseAutoHinting)
                        loadFlags |= FT_LOAD_FORCE_AUTOHINT;
                    else if(!mbEnableHinting || !mbFontHasUsefulHinting)
                        loadFlags |= FT_LOAD_NO_HINTING;

                    if(mbLCD)
                        loadTargetFlags = FT_LOAD_TARGET_LCD;
                    else
                        loadTargetFlags = FT_LOAD_TARGET_NORMAL;

                    nFTError = FT_Load_Glyph(mpFaceData->mpFTFace, glyphId, loadFlags | loadTargetFlags);
                    EA_ASSERT(nFTError == 0);

                    if(nFTError == 0)
                    {
                        // const FT_Render_Mode renderMode = (mbLCD ? FT_RENDER_MODE_LCD : FT_RENDER_MODE_NORMAL); // FT_RENDER_MODE_NORMAL, FT_RENDER_MODE_LIGHT, FT_RENDER_MODE_MONO, FT_RENDER_MODE_LCD
                        const FT_Render_Mode renderMode = ((mFontDescription.mSmooth == kSmoothEnabled) || (mFontDescription.mEffect != kEffectNone)) ? FT_RENDER_MODE_NORMAL : FT_RENDER_MODE_MONO;

                        nFTError = FT_Render_Glyph(mpFaceData->mpFTFace->glyph, renderMode);
                        EA_ASSERT(nFTError == 0);
                    }

                    if(nFTError == 0) // If the render succeeded...
                    {
                        ++mnRenderCount;

                        // Since we only ever have one outstanding render at a time, we store the results
                        // in a member variable. Then we simply pass the address of that member variable 
                        // back to the user.
                        FT_GlyphSlot pGlyphSlot = mpFaceData->mpFTFace->glyph;

                        mGlyphBitmap.mnWidth        = (uint32_t)pGlyphSlot->bitmap.width;
                        mGlyphBitmap.mnHeight       = (uint32_t)pGlyphSlot->bitmap.rows;
                        mGlyphBitmap.mnStride       = (uint32_t)pGlyphSlot->bitmap.pitch;
                        //mGlyphBitmap.mBitmapFormat  = kBFGrayscale;
                        mGlyphBitmap.mBitmapFormat  = (mFontDescription.mSmooth == kSmoothEnabled) ? kBFGrayscale : kBFMonochrome;
                        mGlyphBitmap.mpData         = pGlyphSlot->bitmap.buffer;
                    }
                #else
                    const uint8  greyScaleLevel = (mFontDescription.mSmooth == kSmoothEnabled) ? GREY_SCALE_BITMAP_HIGH_QUALITY : BLACK_AND_WHITE_BITMAP;
                    const uint16 cmd = (mbEnableHinting && mbFontHasUsefulHinting) ? (T2K_NAT_GRID_FIT | T2K_CODE_IS_GINDEX | T2K_SCAN_CONVERT | T2K_GRID_FIT)
                                                                                   : (T2K_TV_MODE_2 | T2K_USE_FRAC_PEN | T2K_CODE_IS_GINDEX | T2K_SCAN_CONVERT);

                    T2K_RenderGlyph(mpFFT2K, glyphId, xFraction, yFraction, greyScaleLevel, cmd, &mnFFError);

                    if(mnFFError == 0) // If the render succeeded...
                    {
                        ++mnRenderCount;

                        mGlyphBitmap.mnWidth        = (uint32_t)mpFFT2K->width;
                        mGlyphBitmap.mnHeight       = (uint32_t)mpFFT2K->height;
                        mGlyphBitmap.mnStride       = (uint32_t)mpFFT2K->rowBytes;
                        mGlyphBitmap.mBitmapFormat  = (mFontDescription.mSmooth == kSmoothEnabled) ? kBFGrayscale : kBFMonochrome;
                        mGlyphBitmap.mpData         = mpFFT2K->baseAddr;
                    }
                #endif

                GetCurrentGlyphMetrics(mGlyphBitmap.mGlyphMetrics);

                if(mGlyphMetricsMap.find(glyphId) == mGlyphMetricsMap.end()) // If the glyph metrics aren't already cached...
                {
                    const GlyphMetricsMap::value_type mapEntry(glyphId, mGlyphBitmap.mGlyphMetrics);
                    mGlyphMetricsMap.insert(mapEntry);
                }

                *pGlyphBitmap = &mGlyphBitmap;

                #if EATEXT_GLYPH_PIXEL_FIXING_ENABLED
                    // The following letters of the following fonts have a pixel that is 1 when it should 
                    // instead be 0, in kBFMonochrome mode only.
                    //    Arial 8: C K 
                    //    Arial 11: y & 
                    //    Verdana 8: 0 2
                    //    Verdana 9: X 6 8
                    //    Tahoma 8: 0
                    //    Tahoma 9: e 0
                    //    Tahoma 10: e 0
                    //    Microsoft Sans Serif 10: e q 8 p d 
                    //    Trebuchet MS 9: 8 
                    //    Trebuchet MS 11: 8 

                    // if(mGlyphBitmap.mBitmapFormat == kBFMonochrome)
                    // {
                    //     // To do:
                    //     // If this glyph refers to one of the font/char combimations above then 
                    //     // manually fix the glyph by turning off the bad pixel. It would be fastest
                    //     // if this was done via a small pre-calculated data stucture that was a 
                    //     // hash_map of font name + style + char to the pixel index which is broken.
                    // }
                #endif

                // Note that we are leaving here with the mutex still locked. 
                // It will be unlocked in DoneGlyphBitmap().
                return true;
            }
        }
    }

    mpFaceData->mMutex.Unlock();

    return false;
}

bool OutlineFont::GetGlyphMetrics(GlyphId glyphId, GlyphMetrics& glyphMetrics)
{
    bool bReturnValue = true;

    #if EATEXT_THREAD_SAFETY_ENABLED
        EA::Thread::AutoFutex autoMutex(mpFaceData->mMutex);
    #endif

    const GlyphMetricsMap::const_iterator it = mGlyphMetricsMap.find(glyphId);

    if(it != mGlyphMetricsMap.end()) // If found...
    {
        const GlyphMetrics& glyphMetricsTemp = (*it).second;
        glyphMetrics = glyphMetricsTemp;
    }
    else
    {
        // If the following assert fails then Open wasn't successfully executed or SetTransform wasn't successfully executed after Open.
        #if EATEXT_USE_FREETYPE
            EA_ASSERT(gFTLibrary && mpFaceData->mpFTFace && (mFontMetrics.mfSize > 0));
        #endif

        mnRenderCount++;

        if(mFontDescription.mEffect)
        {
            #if EATEXT_EFFECTS_ENABLED
                // The first time we try to render an effect, we initialize the EffectsProcessor.
                if(!mbEffectsInitialized)
                    InitEffectsProcessor();

                EffectsProcessor::BeginEffectBitmapsUse(this, mpCoreAllocator);
                mpEffectsProcessor->Execute(this, glyphId);
                EffectsProcessor::EndEffectBitmapsUse(this);             // We don't need the bitmap data at all, so we can immediately tell the effects processor we are done with it.

                const GlyphMetrics& glyphMetricsTemp = mpEffectsProcessor->GetEffectsState()->mGlyphMetrics;
                const GlyphMetricsMap::value_type mapEntry(glyphId, glyphMetricsTemp);
                mGlyphMetricsMap.insert(mapEntry);
                glyphMetrics = glyphMetricsTemp;
            #else
                EA_FAIL_MESSAGE("OutlineFont::GetGlyphMetrics: EAText Effects are requested but disabled.");
                bReturnValue = false;
            #endif
        }
        else
        {
            #if EATEXT_USE_FREETYPE
                EA_ASSERT(gFTLibrary != NULL);
                if(gFTLibrary) // gFTLibrary is initialized in the EA::Text::Init function, which the app must call on startup.
                {
                    FT_Error nFTError = FT_Activate_Size(mpFTSize);
                    EA_ASSERT(nFTError == 0);
                    EA_UNUSED(nFTError);

                    // FreeType is a little confusing about load flags, load target flags and render flags. 
                    // You pass FT_LOAD and FT_LOAD_TARGET flags to FT_Load_Glyph, and you pass 
                    // FT_RENDER_MODE flags to FT_Render_Glyph. Its a little confusing because their 
                    // names overlap in ways that make it easy to get confused about the effect of each.
                    //
                    // For FreeType, we take 'smoothing enabled' to mean hinting disabled. 

                    int32_t loadFlags       = 0;        // Any of FT_LOAD_DEFAULT, FT_LOAD_NO_HINTING, FT_LOAD_NO_BITMAP, FT_LOAD_FORCE_AUTOHINT, FT_LOAD_PEDANTIC.
                    int32_t loadTargetFlags = 0;        // One of FT_LOAD_TARGET_NORMAL, FT_LOAD_TARGET_LCD or FT_LOAD_TARGET_LIGHT. Don't want FT_LOAD_TARGET_MONO, as that targets the hinting algorithm at a true monochrome video screen and is not the same as rendering in mono.

                    if(mbUseAutoHinting)
                        loadFlags |= FT_LOAD_FORCE_AUTOHINT;
                    else if(!mbEnableHinting || !mbFontHasUsefulHinting)
                        loadFlags |= FT_LOAD_NO_HINTING;

                    if(mbLCD)
                        loadTargetFlags = FT_LOAD_TARGET_LCD;
                    else
                        loadTargetFlags = FT_LOAD_TARGET_NORMAL;

                    nFTError = FT_Load_Glyph(mpFaceData->mpFTFace, glyphId, loadFlags | loadTargetFlags);
                    EA_ASSERT(nFTError == 0);

                    if(nFTError == 0)
                    {
                        // const FT_Render_Mode renderMode = (mbLCD ? FT_RENDER_MODE_LCD : FT_RENDER_MODE_NORMAL); // FT_RENDER_MODE_NORMAL, FT_RENDER_MODE_LIGHT, FT_RENDER_MODE_MONO, FT_RENDER_MODE_LCD
                        const FT_Render_Mode renderMode = ((mFontDescription.mSmooth == kSmoothEnabled) || (mFontDescription.mEffect != kEffectNone)) ? FT_RENDER_MODE_NORMAL : FT_RENDER_MODE_MONO;

                        nFTError = FT_Render_Glyph(mpFaceData->mpFTFace->glyph, renderMode);
                        EA_ASSERT(nFTError == 0);

                        if(nFTError == 0)
                        {
                            GetCurrentGlyphMetrics(glyphMetrics); // Get glyph metrics which we will return to the user.

                            const GlyphMetricsMap::value_type mapEntry(glyphId, glyphMetrics); // Cache the glyph metrics.
                            mGlyphMetricsMap.insert(mapEntry);
                        }
                    }

                    bReturnValue = (nFTError == 0);
                }
                else
                    bReturnValue = false;
 
            #else
                const uint8 greyScaleLevel = (mFontDescription.mSmooth == kSmoothEnabled) ? GREY_SCALE_BITMAP_HIGH_QUALITY : BLACK_AND_WHITE_BITMAP;
                const uint16 cmd = (mbEnableHinting && mbFontHasUsefulHinting) ? (T2K_NAT_GRID_FIT | T2K_CODE_IS_GINDEX | T2K_SCAN_CONVERT | T2K_GRID_FIT) : (T2K_TV_MODE_2 | T2K_USE_FRAC_PEN | T2K_CODE_IS_GINDEX | T2K_SCAN_CONVERT);

                if(greyScaleLevel != GREY_SCALE_BITMAP_HIGH_QUALITY)
                {
                    T2K_RenderGlyph(mpFFT2K, glyphId, 0, 0, greyScaleLevel, cmd, &mnFFError);
                    T2K_PurgeMemory(mpFFT2K, 1, &mnFFError);
                }

                T2K_RenderGlyph(mpFFT2K, glyphId, 0, 0, greyScaleLevel, cmd, &mnFFError);

                if((mnFFError == 0) && mpFFT2K->horizontalFontMetricsAreValid)
                {
                    GetCurrentGlyphMetrics(glyphMetrics); // Get glyph metrics which we will return to the user.

                    const GlyphMetricsMap::value_type mapEntry(glyphId, glyphMetrics); // Cache the glyph metrics.
                    mGlyphMetricsMap.insert(mapEntry);

                    T2K_PurgeMemory(mpFFT2K, 1, &mnFFError);
                }
                else
                    bReturnValue = false;
            #endif
        }
    }

    return bReturnValue;
}

bool OutlineFont::OpenInternal(int nFaceIndex)
{
    if(!mpFFMemObject)
        mpFFMemObject = tsi_NewCustomSizeMemhandler(&mnFFError, 96);

    if(!mpFFFont)
    {
        const int16 fontType = FF_FontTypeFromStream(mpFaceData->mpFFInputStream, &mnFFError);

        if(fontType != -1)
            mpFFFont = FF_New_sfntClass(mpFFMemObject, fontType, nFaceIndex, mpFaceData->mpFFInputStream, NULL, NULL, &mnFFError);
    }

    sfntClass* const pFont = mpFFFont;

    if(!pFont)
        return false;

    mpFFFont->head->lowestRecPPEM = 0;
    mpFFT2K = NewT2K(mpFFMemObject, mpFFFont, &mnFFError);

    if(!mpFFT2K)
        return false;

    Char fullName[256];

    mpFFT2K->font->preferedPlatformID         = 3;
    mpFFT2K->font->preferedPlatformSpecificID = 1;
    T2K_SetNameString(mpFFT2K, 0x0409, 4, &mnFFError);

    if(!mpFFT2K->nameString16 && !mpFFT2K->nameString8)
    {
        mpFFT2K->font->preferedPlatformSpecificID = 0;
        T2K_SetNameString(mpFFT2K, 0x0409, 4, &mnFFError);
    }

    if((mnFFError != 0) || (!mpFFT2K->nameString16 && !mpFFT2K->nameString8))
        return false;

    if(mpFFT2K->nameString16)
        Strlcpy(fullName, (const Char*)mpFFT2K->nameString16, 256);
    else
        Strlcpy(fullName, (const char8_t*)mpFFT2K->nameString8, 256);

    // mFontDescription.mFamily
    T2K_SetNameString(mpFFT2K, 0x0409, 1, &mnFFError);

    if(mpFFT2K->nameString16)
        Strlcpy(mFontDescription.mFamily, (const Char*)mpFFT2K->nameString16, kFamilyNameCapacity);
    else if(mpFFT2K->nameString8)
        Strlcpy(mFontDescription.mFamily, (const char8_t*)mpFFT2K->nameString8, kFamilyNameCapacity);
    else
        Strlcpy(mFontDescription.mFamily, fullName, kFamilyNameCapacity);

    // mFontDescription.mfSize
    mFontDescription.mfSize = 0.f;  // Don't set this here. User sets it separately.

    bool bItalic = false;
    bool bBold   = false;

    if(mpFFT2K->font && mpFFT2K->font->head && mpFFT2K->font->head->macStyle)
    {
        bBold   = (mpFFT2K->font->head->macStyle & 1) != 0;
        bItalic = (mpFFT2K->font->head->macStyle & 2) != 0;
    }

    // mFontDescription.mStyle
    if(bItalic || Stristr(fullName, EA_CHAR16("italic")))
        mFontDescription.mStyle = kStyleItalic;
    else if(Stristr(fullName, EA_CHAR16("oblique")))
        mFontDescription.mStyle = kStyleOblique;
    else
        mFontDescription.mStyle = kStyleNormal;

    // mFontDescription.mWeight
    if(bBold || Stristr(fullName, EA_CHAR16("bold")))
        mFontDescription.mfWeight = kWeightBold;
    else
        mFontDescription.mfWeight = kWeightNormal;

    // mFontDescription.mfStretch
    mFontDescription.mfStretch = 1.f;

    // mFontDescription.mPitch
    mFontDescription.mPitch = mpFFT2K->isFixedPitch ? kPitchFixed : kPitchVariable;

    // mFontDescription.mVariant
    mFontDescription.mVariant = Stristr(fullName, EA_CHAR16("smallcaps")) ? kVariantSmallCaps : kVariantNormal;

    // mFontDescription.mSmooth
    mFontDescription.mSmooth = kSmoothNone;

    // Set up mbFontHasUsefulHinting
    mbFontHasUsefulHinting = true;

    FF_SetBitRange255(mpFFT2K, true);

    // Set up mSupportedChars.
    for(eastl_size_t ch = 0; ch < 65536; ch++)
    {
        int nFFError;

        if(FF_GlyphExists(mpFFT2K, (uint32)ch, 0, &nFFError))
            mSupportedChars.set(ch, true);
    }

    // Set up mSupportedScriptSet.
    SetupSupportedScriptSet();

    // Set the replacement glyph for the font.
    mReplacementGlyphId = (GlyphId)T2K_GetGlyphIndex(mpFFT2K, EA_TEXT_REPLACEMENT_CHAR, &mnFFError);

    // Add a kGlyphIdZeroWidth glyph.
    GlyphMetrics gmZeroWidth;
    memset(&gmZeroWidth, 0, sizeof(gmZeroWidth));
    mGlyphMetricsMap.insert(GlyphMetricsMap::value_type(kGlyphIdZeroWidth, gmZeroWidth));

    return true;
}

void OutlineFont::DoneGlyphBitmap(const GlyphBitmap* pGlyphBitmap)
{
    if(EffectsProcessor::IsEffectBitmapsInUse(this))
        EffectsProcessor::EndEffectBitmapsUse(this);

    if(mpFFT2K)
        T2K_PurgeMemory(mpFFT2K, 1, &mnFFError);

    mpFaceData->mMutex.Unlock();
}

void OutlineFont::GetCurrentGlyphMetrics(GlyphMetrics& glyphMetrics)
{
    glyphMetrics.mfSizeX     = (float)mpFFT2K->width;
    glyphMetrics.mfSizeY     = (float)mpFFT2K->height;
    glyphMetrics.mfHBearingX = (float)mpFFT2K->fLeft26Dot6 * (1.f / 64.f);
    glyphMetrics.mfHBearingY = (float)mpFFT2K->fTop26Dot6 * (1.f / 64.f);
    glyphMetrics.mfHAdvanceX = (float)mpFFT2K->xAdvanceWidth16Dot16 * (1.f / 65536.f);
}

bool OutlineFont::GetFontMetrics(FontMetrics& fontMetrics)
{
	if(GetFontType() != kFontTypeUnknown)
	{
		#if EATEXT_EFFECTS_ENABLED
			if(mFontDescription.mEffect && !mbFontMetricsCalculated)
			{
				#if EATEXT_THREAD_SAFETY_ENABLED
					EA_ASSERT(mpFaceData);
					EA::Thread::AutoFutex autoMutex(mpFaceData->mMutex);
				#endif

				if(!mbEffectsInitialized)
					InitEffectsProcessor();

				mpEffectsProcessor->AdjustFontMetrics(mFontMetrics);
				mbFontMetricsCalculated = true;
			}
		#endif

		fontMetrics = mFontMetrics;
		return true;
	}
	return false;
}

} // namespace Text

} // namespace EA
