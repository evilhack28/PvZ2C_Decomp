//
//  Text.cpp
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
// EAText.cpp
//
// By Paul Pedriana - 2004
//
///////////////////////////////////////////////////////////////////////////////

#include <EAText/EAText.h>
#include <EAText/EATextLayout.h>
#include <EAText/EATextOutlineFont.h>
#include <coreallocator/icoreallocator_interface.h>
#include EA_ASSERT_HEADER

#if EATEXT_LAYOUT_ENABLED
    #include <EAText/EATextLayout.h>
#endif

#if EATEXT_USE_FREETYPE
    #include <ft2build.h>
    #include FT_FREETYPE_H  // #include <freetype/freetype.h>

    #include <freetype/internal/internal.h>
    #include <freetype/internal/ftobjs.h>
#endif

namespace EA
{
namespace Text
{

// Global variable declarations.
EA::Allocator::ICoreAllocator* gpCoreAllocator = NULL;

AssertionFailureFunction gpAssertionFailureFunction        = NULL;
void*                    gpAssertionFailureFunctionContext = NULL;

#if EATEXT_USE_FREETYPE
    // Each independent user of FreeType works through an FT_Library instance.
    // We have a problem in that if the user uses EAText from multiple threads 
    // and shuts down and NULLs gFTLibrary from one thread but is still accessing
    // it from another thread, we could have a problem. The only fix is to do an
    // atomic read and write to gFTLibrary in all places it's used, or else use 
    // a mutex. On the other hand, if the application is accessing gFTLibrary from
    // multiple threads while any of them could be deleting gFTLibrary then we have
    // a bigger problem that thread safety can't solve. So as of this writing we 
    // are not protecting gFTLibrary with thread synchronization primitive beyond
    // the C++ volatile keyword.
    volatile FT_Library gFTLibrary = NULL;
#endif

#if EATEXT_USE_FREETYPE 

    void* FTAlloc(FT_Memory /*memory*/, long n)
    {
        if(!gpCoreAllocator)
            gpCoreAllocator = EA::Allocator::ICoreAllocator::GetDefaultAllocator();

        void* p = gpCoreAllocator->Alloc((size_t)n, EATEXT_ALLOC_PREFIX "FreeType", 0);

        if(p) // The FreeType documentation says that this function should zero the memory.
            memset(p, 0, (size_t)n);

        return p;
    }

    void FTFree(FT_Memory /*memory*/, void* p)
    {
        gpCoreAllocator->Free(p);
    }

    void* FTRealloc(FT_Memory memory, long oldSize, long n, void* p)
    {
        // For the C realloc function, ANSI C requires:
        //  (1) realloc(NULL, newsize) is equivalent to malloc(newsize).
        //  (2) realloc(p, 0) is equivalent to free(p) (except that NULL is returned).
        //  (3) if the realloc() fails, the object pointed to by p is left unchanged.
        //
        // What is not made clear is what the resulting behaviour of realloc(NULL, 0)
        // should be. We will take cases (1) and (2) above and assume we should return NULL.

        void* pReturnValue;

        if(p)
        {
            if(n > 0)
            {
                pReturnValue = FTAlloc(memory, n);

                if(pReturnValue)
                {
                    const long memcpySize = (n > oldSize) ? oldSize : n;
                    memcpy(pReturnValue, p, (size_t)memcpySize);
                    FTFree(memory, p);
                }
            }
            else // In this case the standard calls for the same behaviour as free().                
                pReturnValue = NULL;
        }
        else // In this case the standard calls for the same behaviour as malloc().            
            pReturnValue = FTAlloc(memory, n);
        
        return pReturnValue;
    }

    // This function is the same as FT_Init_FreeType, except it allows the user to pass in 
    // memory allocation functions. Curiously, FreeType doesn't let the user override the 
    // default memory allocation functions but rather expects the user to replace the global
    // FreeType memory allocation functions, when makes you wonder why FreeType's Library
    // object goes through the trouble of having a memory object, since you're stuck using
    // the global functions anyway behind it.

    FT_EXPORT_DEF(FT_Error)
    FT_Init_FreeType_2(FT_Library* alibrary, FT_MemoryRec_* memoryRec)
    {
        FT_Error   error;
        FT_Memory  memory;

        memory = (FT_Memory)memoryRec->alloc(memoryRec, sizeof(*memory));
        if(memory)
            *memory = *memoryRec;
        else
        {
            //FT_ERROR(( "FT_Init_FreeType: cannot find memory manager\n" ));
            return FT_Err_Unimplemented_Feature;
        }

        error = FT_New_Library(memory, alibrary);
        if(error)
            FT_Done_Memory(memory);
        else
        {
            (*alibrary)->version_major = FREETYPE_MAJOR;
            (*alibrary)->version_minor = FREETYPE_MINOR;
            (*alibrary)->version_patch = FREETYPE_PATCH;

            FT_Add_Default_Modules(*alibrary);
        }

        return error;
    }

    // This function is like FT_Done_FreeType except it uses the user-supplied allocator to
    // free the FT_Memory object instead of using a global allocator like FT_Done_FreeType does.

    FT_EXPORT_DEF(FT_Error)
    FT_Done_FreeType_2(FT_Library  library)
    {
        if(library)
        {
            FT_Memory  memory = library->memory;
            FT_Done_Library(library);
            memory->free(memory, memory);
        }

        return FT_Err_Ok;
    }
#else
    // Font Fusion allocation functions. The size is stored in front of each block for FFRealloc.
    extern "C" void* FFMalloc(size_t n)
    {
        if(!gpCoreAllocator)
            gpCoreAllocator = EA::Allocator::ICoreAllocator::GetDefaultAllocator();

        void* p = gpCoreAllocator->Alloc(n + sizeof(uint32_t), EATEXT_ALLOC_PREFIX "FontFusion", 0);

        if(p)
        {
            *(uint32_t*)p = (uint32_t)n;
            p = (uint32_t*)p + 1;
        }

        return p;
    }

    extern "C" void FFFree(void* p);

    extern "C" void* FFRealloc(void* p, size_t n)
    {
        void* pReturnValue;

        if(p)
        {
            if(n > 0)
            {
                pReturnValue = FFMalloc(n);

                if(pReturnValue)
                {
                    const size_t oldSize = ((uint32_t*)p)[-1];
                    memcpy(pReturnValue, p, (n > oldSize) ? oldSize : n);
                    FFFree(p);
                }
            }
            else
                pReturnValue = NULL;
        }
        else
            pReturnValue = FFMalloc(n);

        return pReturnValue;
    }
#endif

Allocator::ICoreAllocator* GetAllocator()
{
    return gpCoreAllocator;
}

void SetAllocator(Allocator::ICoreAllocator* pCoreAllocator)
{
    gpCoreAllocator = pCoreAllocator;
}

EATEXT_API void SetAssertionFailureFunction(AssertionFailureFunction pAssertionFailureFunction, void* pContext)
{
    gpAssertionFailureFunction        = pAssertionFailureFunction;
    gpAssertionFailureFunctionContext = pContext;
}

EATEXT_API void AssertionFailure(const char* pExpression)
{
    if(gpAssertionFailureFunction)
        gpAssertionFailureFunction(pExpression, gpAssertionFailureFunctionContext);
}

EATEXT_API void Init()
{
    #if EATEXT_USE_FREETYPE
        if(gFTLibrary == NULL)
        {
            FT_MemoryRec_ memory = { gpCoreAllocator, FTAlloc, FTFree, FTRealloc };
            FT_Error error = FT_Init_FreeType_2((FT_Library*)&gFTLibrary, &memory); // Question: does casting gFTLibrary to non-volatile create a C/C++ 'strict aliasing' problem?
            EA_ASSERT(error == 0); (void)error;
        }
    #endif
}

EATEXT_API void Shutdown()
{
    #if EATEXT_USE_FREETYPE
        if(gFTLibrary != NULL)
        {
            FT_Done_FreeType_2(gFTLibrary);
            gFTLibrary = NULL;
        }
    #endif

    #if EATEXT_EFFECTS_ENABLED
        OutlineFont::ResetEffectBitmaps();
    #endif

    #if EATEXT_FONT_SERVER_ENABLED
        EA::Text::ShutdownFontServer();
    #endif

    #if EATEXT_LAYOUT_ENABLED
        EA::Text::ShutdownLayout();
    #endif

    #if EATEXT_STYLE_MANAGER_ENABLED
        EA::Text::ShutdownStyleManager();
    #endif
}

} // namespace Text

} // namespace EA

#if EATEXT_FONT_SERVER_ENABLED
    #include <EAText/EATextFontServer.h>
    #include <coreallocator/icoreallocatormacros.h>

    namespace EA
    {
        namespace Text
        {
            static FontServer* gpFontServer = NULL;
            static FontServer* gpFontServerAllocated = NULL;

            FontServer* GetFontServer(bool bCreateIfNotFound);

            FontServer* SetFontServer(FontServer* pFontServer)
            {
                FontServer* const pSaved = gpFontServer;

                if(pFontServer != gpFontServer)
                {
                    gpFontServer = pFontServer;

                    if(pSaved == gpFontServerAllocated && gpFontServerAllocated != NULL)
                    {
                        gpFontServerAllocated->Shutdown();
                        CORE_DELETE(gpCoreAllocator, gpFontServerAllocated);
                        gpFontServerAllocated = NULL;
                    }
                }

                return pSaved;
            }

            // Shuts down and possibly destroys the currently registered FontServer.
            void ShutdownFontServer()
            {
                // Shutdown/destroy the font server only if it's the one we allocated.
                if(gpFontServerAllocated)
                {
                    if(gpFontServer == gpFontServerAllocated)
                        gpFontServer = NULL;

                    gpFontServerAllocated->Shutdown();

                    CORE_DELETE(gpCoreAllocator, gpFontServerAllocated);
                    gpFontServerAllocated = NULL;
                }
                else
                {
                    // To consider: Call Shutdown on the global font server that the user created and registered.
                }
            }

            // The following auto-destroyer code is deprecated. Instead the EAText::Shutdown 
            // functionality should be used.
            struct FontServerDestroyer
            {
                ~FontServerDestroyer()
                    { ShutdownFontServer(); }
            };

            static FontServerDestroyer sFontServerDestroyer;

        } // namespace Text

    } // namespace EA

#endif // #if EATEXT_FONT_SERVER_ENABLED

#if EATEXT_LAYOUT_ENABLED

    ///////////////////////////////////////////////////////////////////////////////
    // GetDefaultLayout / SetDefaultLayout
    //
    namespace EA
    {
        namespace Text
        {
            static const Layout* gpDefaultLayout = NULL;

            const Layout* GetDefaultLayout(bool bCreateIfNotFound);

            const Layout* SetDefaultLayout(const Layout* pLayout)
            {
                const Layout* const pSaved = gpDefaultLayout;
                gpDefaultLayout = pLayout;
                return pSaved;
            }

        } // namespace Text

    } // namespace EA

#endif

#if EATEXT_STYLE_MANAGER_ENABLED
    #include <EAText/EATextStyle.h>

    namespace EA
    {
        namespace Text
        {
            ///////////////////////////////////////////////////////////////////////////////
            // GetStyleManager / SetStyleManager
            //
            static StyleManager* gpStyleManager = NULL;

            // This is merely an accessor for a local static sStyleManager.
            static StyleManager* GetDefaultStyleManager()
            {
                // To consider: Make this be like the FontServer case above and be dynamically allocated.
                static StyleManager sStyleManager; // Possibly this should be startup-initialized to lower memory fragmentation. Usually this wouldn't contribute much or anything to fragmentation, though.
                return &sStyleManager;
            }

            StyleManager* GetStyleManager(bool bCreateIfNotFound)
            {
                if(!gpStyleManager && bCreateIfNotFound)
                    gpStyleManager = GetDefaultStyleManager();
                return gpStyleManager;
            }

            StyleManager* SetStyleManager(StyleManager* pStyleManager)
            {
                StyleManager* const pSaved = gpStyleManager;
                gpStyleManager = pStyleManager;
                return pSaved;
            }

            // Shuts down and destroys the currently registered StyleManager.
            void ShutdownStyleManager()
            {
                StyleManager* pDefaultStyleManager = GetDefaultStyleManager();
                if(pDefaultStyleManager) // Should always be true, as things currently are.
                    pDefaultStyleManager->Shutdown();

                // To consider: Call Shutdown on the global style manager that the user created and registered.
                //StyleManager* pStyleManager = GetStyleManager(false);
                //if(pStyleManager && (pStyleManager != pDefaultStyleManager)) // If valid and not already handled above...
                //    pStyleManager->Shutdown();
            }

        } // namespace Text

    } // namespace EA

#endif // EATEXT_STYLE_MANAGER_ENABLED

///////////////////////////////////////////////////////////////////////////////
// EATextBaseline.cpp
//
// Maintained by Paul Pedriana and Talin.
//
///////////////////////////////////////////////////////////////////////////////

#include <EAText/EATextBaseline.h>
#include <string.h>
#include <math.h>
#include EA_ASSERT_HEADER

namespace EA
{

namespace Text
{

namespace Bezier
{
    float GetDistance(const Point& pt0, const Point& pt1)
    {
        const float fLengthX = (pt1.mX - pt0.mX);
        const float fLengthY = (pt1.mY - pt0.mY);

        return sqrtf((fLengthX * fLengthX) + (fLengthY * fLengthY));
    }

    // Returns the cartesian angle formed by the line segment from pt0 to pt1.
    // If pt1 is just to the right of pt0, then the angle is zero. If pt1 is
    // directly above pt0 then the angle is pi/2 radians (90 degrees), assuming
    // you have a y-up coordinate system. 
    inline float GetAngle(const Point& pt0, const Point& pt1)
    {
        return atan2f(pt1.mY - pt0.mY, pt1.mX - pt0.mX);
    }

} // namespace Bezier

///////////////////////////////////////////////////////////////////////////////
// RotatePoint2D
//
// Rotates the given point about the given origin at a given angle in radians.
// The formula for rotating a point (x0,y0) about the origin at a given angle is:
//     x1 = x0*cos(fAngle) - y0*sin(fAngle);
//     y1 = x0*sin(fAngle) + y0*cos(fAngle);
//
// The result point can also be the input point.
//
static void RotatePoint2D(const float ptOrigin[2], const float ptPoint[2], float fAngle, float ptResult[2])
{
    float ptResultTemp[2] =
    {
        ptPoint[0] - ptOrigin[0],  // Make the point be relative to the 0,0 origin.
        ptPoint[1] - ptOrigin[1]
    }; 

    // Rotate in XY plane.
    const float fCos(cosf(fAngle));
    const float fSin(sinf(fAngle));
    const float xTemp(ptResultTemp[0]);
    const float yTemp(ptResultTemp[1]);

    ptResultTemp[0] = (xTemp * fCos) - (yTemp * fSin);
    ptResultTemp[1] = (xTemp * fSin) + (yTemp * fCos);

    // Re-translate to origin point.
    ptResultTemp[0] += ptOrigin[0];
    ptResultTemp[1] += ptOrigin[1];

    // Copy into destination
    ptResult[0] = ptResultTemp[0];
    ptResult[1] = ptResultTemp[1];
}

///////////////////////////////////////////////////////////////////////////////
// Bezier2D
///////////////////////////////////////////////////////////////////////////////

Bezier2D::Bezier2D()
{
    #ifdef EA_DEBUG
        memset(this, 0, sizeof(Bezier2D));
    #endif
}

///////////////////////////////////////////////////////////////////////////////
// Bezier2DIterator
///////////////////////////////////////////////////////////////////////////////

Bezier2DIterator::Bezier2DIterator()
  : mBezier(),
    mT(0),
    mDistance(0),
    mPoint(),
    mTangentAngle()
{
}

void Bezier2DIterator::SetBezier(const Bezier2D& bezier2D)
{
    mBezier       = bezier2D;
    mT            = 0.f;
    mDistance     = 0.f;
    mPoint        = bezier2D.mControlPoints[0];
    mTangentAngle = 0.f;
}

float Bezier2DIterator::GetT() const
{
    return mT;
}

void Bezier2DIterator::SetT(float t)
{
    mTangentAngle = 999.f;
    mT = t;
}

float Bezier2DIterator::GetDistance() const
{
    return mDistance;
}

void Bezier2DIterator::SetDistance(float fDistance)
{
    float t;

    if(mBezier.mbLinearMovement)
        t = fDistance / mBezier.mCurveLength;
    else
    {
        // This implementation is not as smart as it could be, as it always 
        // starts from the beginning of the curve and along it. A smarter 
        // version would do a more precise measurement of only a small section.
        float fCurrentDistance = 0;
        float fNextDistance;
        Point pt0;
        Point pt1;
        float tNext;

        mBezier.GetPoint(0.f, pt0);

        // To do: This calculation is too slow. It is doing potentially hundreds of 
        // loops through this calculation and it needs to be smarter. You need to 
        // be accurate to within about 1/500 of the curve length to avoid bad positioning.
        for(t = 0, tNext = 0.0015625f; tNext < 1.0010f; t = tNext, tNext += 0.0015625f, pt0 = pt1, fCurrentDistance += fNextDistance)
        {
            mBezier.GetPoint(t, pt1);

            fNextDistance = Bezier::GetDistance(pt0, pt1);

            if((fCurrentDistance + fNextDistance) > fDistance)
            {
                // We take the average of the two, but it would be better if we narrowed down the t value.
                t += (tNext - t) * 0.5f;
                break;
            }
        }
    }

    SetT(t);
}

void Bezier2DIterator::MoveDistance(float fDistance)
{
    SetDistance(mDistance + fDistance);
}

float Bezier2DIterator::GetBaselineLength() const
{
    return mBezier.mCurveLength;
}

void Bezier2DIterator::GetPosition(Point& pt, float& fTangentAngle)
{
    if(mTangentAngle == 999.f) // if the tangent angle is 'dirty' (if we need to recalculate tangent/position)...
    {
        mBezier.GetPoint(mT, mPoint);

        // Need to calculate tangent angle. The only practical way for us to do this is
        // to sample the curve a point near the current mT and get its angle.
        Point ptSample;

        mBezier.GetPoint(mT + 0.02f, ptSample);
        mTangentAngle = Bezier::GetAngle(mPoint, ptSample);
    }

    pt            = mPoint;
    fTangentAngle = mTangentAngle;
}

void Bezier2DIterator::MakeLine(const Point& ptBegin, const Point& ptEnd)
{
    Point pointArray[4];

    // We create a 2D line Bezier, with the inner two control points one-third of 
    // the way between the outer points. This results in linear 't' movement.
    pointArray[0] = ptBegin;
    pointArray[3] = ptEnd;

    pointArray[1].mX = ptBegin.mX + (0.333333f * (ptEnd.mX - ptBegin.mX));
    pointArray[1].mY = ptBegin.mY + (0.333333f * (ptEnd.mY - ptBegin.mY));

    pointArray[2].mX = ptBegin.mX + (0.666666f * (ptEnd.mX - ptBegin.mX));
    pointArray[2].mY = ptBegin.mY + (0.666666f * (ptEnd.mY - ptBegin.mY));

    mBezier.Set(pointArray);
    mBezier.mbLinearMovement = true;
}

void Bezier2DIterator::MakeSemicircle(const Point& ptCenter, float fRadius, float fAngle, bool bClockwise)
{
    // For a brief discussion on drawing circles with Bezier curves, see http://www.whizkidtech.redprince.net/mBezier/circle/.
    // If you want to know how to make other shapes with Bezier curves, see http://www.tinaja.com/cubic01.asp.
    // You can't draw a circle with a four-control-point Bezier, but you can draw a quarter-circle very closely and 
    // a semi-circle fairly closely. For anything more than a semi-circle, you really need to use a Bezier with more
    // than four control points.

    Point pointArray[4];

    const float fXOffset = bClockwise ? fRadius : -fRadius;

    pointArray[0].mX = ptCenter.mX - fXOffset;
    pointArray[0].mY = ptCenter.mY;

    pointArray[3].mX = ptCenter.mX + fXOffset;
    pointArray[3].mY = ptCenter.mY;

    pointArray[1].mX = pointArray[0].mX;
    pointArray[1].mY = ptCenter.mY + (fRadius * 1.333333f);

    pointArray[2].mX = pointArray[3].mX;
    pointArray[2].mY = pointArray[1].mY;

    if(fAngle != 0.f)
    {
        RotatePoint2D(&ptCenter.mX, &pointArray[0].mX, fAngle, &pointArray[0].mX);
        RotatePoint2D(&ptCenter.mX, &pointArray[1].mX, fAngle, &pointArray[1].mX);
        RotatePoint2D(&ptCenter.mX, &pointArray[2].mX, fAngle, &pointArray[2].mX);
        RotatePoint2D(&ptCenter.mX, &pointArray[3].mX, fAngle, &pointArray[3].mX);
    }

    mBezier.Set(pointArray);
    mBezier.mbLinearMovement = false;
}

///////////////////////////////////////////////////////////////////////////////
// BaselineLayout
///////////////////////////////////////////////////////////////////////////////

static void TransformGlyph(const GlyphLayoutInfo& gliPrev, GlyphLayoutInfoEx& gliNew, 
                           const Point& ptGlyphCenter, float fGlyphAngle, float fBaseline)
{
    // Algorithm:
    // Translate the glyph to be horizontally centered on ptGlyphCenter.
    // Then rotate the glyph around ptGlyphCenter by fGlyphAngle.

    const float prevCenter[2]  = { (gliPrev.mfX1 + gliPrev.mfX2) / 2, fBaseline };
    const float translation[2] = { ptGlyphCenter.mX - prevCenter[0], ptGlyphCenter.mY - prevCenter[1] };

    // Translate
    gliNew.mfX1 = gliPrev.mfX1 + translation[0];
    gliNew.mfY1 = gliPrev.mfY1 + translation[1];
    gliNew.mfX2 = gliPrev.mfX2 + translation[0];
    gliNew.mfY2 = gliPrev.mfY1 + translation[1];
    gliNew.mfX3 = gliPrev.mfX2 + translation[0];
    gliNew.mfY3 = gliPrev.mfY2 + translation[1];
    gliNew.mfX4 = gliPrev.mfX1 + translation[0];
    gliNew.mfY4 = gliPrev.mfY2 + translation[1];

    // Rotate
    RotatePoint2D(&ptGlyphCenter.mX, &gliNew.mfX1, fGlyphAngle, &gliNew.mfX1);
    RotatePoint2D(&ptGlyphCenter.mX, &gliNew.mfX2, fGlyphAngle, &gliNew.mfX2);
    RotatePoint2D(&ptGlyphCenter.mX, &gliNew.mfX3, fGlyphAngle, &gliNew.mfX3);
    RotatePoint2D(&ptGlyphCenter.mX, &gliNew.mfX4, fGlyphAngle, &gliNew.mfX4);
}

static bool LinesIntersect2D(const float ptStart0[2], const float ptEnd0[2],
                             const float ptStart1[2], const float ptEnd1[2])
{
    const float d = (ptEnd0[0]   - ptStart0[0]) * (ptStart1[1] - ptEnd1[1]  ) - 
                    (ptStart1[0] - ptEnd1[0]  ) * (ptEnd0[1]   - ptStart0[1]);

    if(fabsf(d) < 0.01f) // 0.01f is an epsilon value.
        return false; //The lines are parallel.

    const float d0        = (ptStart1[0] - ptStart0[0]) * (ptStart1[1] - ptEnd1[1]  ) - (ptStart1[0]-ptEnd1[0]  ) * (ptStart1[1] - ptStart0[1]);
    const float d1        = (ptEnd0[0]   - ptStart0[0]) * (ptStart1[1] - ptStart0[1]) - (ptStart1[0]-ptStart0[0]) * (ptEnd0[1]   - ptStart0[1]);
    const float kOneOverD = 1 / d;
    const float t0        = d0 * kOneOverD;
    const float t1        = d1 * kOneOverD;

    return ((t0 >= 0.f) && (t0 <= 1.f) && 
            (t1 >= 0.f) && (t1 <= 1.f));
}

static bool GlyphsOverlap(const GlyphLayoutInfoEx& g1, const GlyphLayoutInfoEx& g2)
{
    // The use of x2/x3 x1/x4 here assumes that g2 is to the right of g1. We would 
    // need to reverse this if we want to deal with the case of g2 being to the 
    // left of g1 (right-to-left layout).

    // To do: Implement LinesIntersect2D functionality directly within this function.

    return LinesIntersect2D(&g1.mfX2, &g1.mfX3, &g2.mfX1, &g2.mfX4);
}

void BaselineLayout::FollowBaseline(const LineLayout* pLineLayout, GlyphLayoutInfoEx* pGlyphLayoutInfoArray,
                                    BaselineIterator* pBaselineIterator, float fBaseline, float fIntitialAdvance,
                                    HAlignment alignment, Direction direction)
{
    const float fBaselineLength   = pBaselineIterator->GetBaselineLength();
    float       fBaselineDistance = 0.f;

    if(EA_UNLIKELY(direction == kDirectionRTL))
    {
        if(alignment == kHALeft)    
            alignment = kHARight;
        else if(alignment == kHARight)
            alignment = kHALeft;
    }

    switch(alignment)
    {
        case kHARight:
            fBaselineDistance = (fBaselineLength - pLineLayout->mLineMetrics.mfSpace);
            break;

        case kHACenter: // We have a problem in that we are centering the text here but a curvy baseline might cause us to have to push the characters rightward and make them non-centered.
            fBaselineDistance = (fBaselineLength - pLineLayout->mLineMetrics.mfSpace) / 2;
            break;
    
        case kHALeft:
        case kHAJustify:
        case kHAInherit:
        default:
            break;
    }

    fBaselineDistance += fIntitialAdvance;

    // Place each glyph.
    for(eastl_size_t i = 0, iEnd = pLineLayout->mGlyphLayoutInfoArray.size(); i < iEnd; i++)
    {
        const GlyphLayoutInfo& gli    = pLineLayout->mGlyphLayoutInfoArray[i];
        GlyphLayoutInfoEx&     gliNew = pGlyphLayoutInfoArray[i];
        Point ptGlyphCenter;
        float fGlyphAngle;

        gliNew.mpFont = gli.mpFont;

        const float fGlyphWidth  = gli.mfX2 - gli.mfX1;
        const float fGlyphCenter = gli.mfX1 + (fGlyphWidth / 2) - gli.mfPenX;
        const float fGlyphHeight = fabsf(gli.mfY1 - gli.mfPenY);
        const float fMaxDistance = fBaselineDistance + (fGlyphHeight * 2) + 1.f; // Add +1 in case fGlyphHeight == 0.

        // Try to place the current glyph, possibly re-trying if there is overlap.
        do {
            pBaselineIterator->SetDistance(fBaselineDistance + fGlyphCenter);
            pBaselineIterator->GetPosition(ptGlyphCenter, fGlyphAngle);
            TransformGlyph(gli, gliNew, ptGlyphCenter, fGlyphAngle, fBaseline);

            if((i == 0) || !GlyphsOverlap(pGlyphLayoutInfoArray[i - 1], gliNew))
                break;

            fBaselineDistance += (fGlyphHeight / 32);  // This constant here is somewhat arbitrary. It should be a value between ~4 and 128.
        }
        while(fBaselineDistance < fMaxDistance);

      //gliNew.mfPenX    = fBaselineDistance - fIntitialAdvance;  // mfPenX is a zero-based value along the line from the start of the text. We probably want to change this.
        gliNew.mfAdvance = gli.mfAdvance;

        fBaselineDistance += gli.mfAdvance;
    }
}

BaselineLayout::BaselineLayout()
  : mpLineLayout(NULL),
    mpBaselineIterator(NULL)
{
}

} // namespace Text

} // namespace EA

///////////////////////////////////////////////////////////////////////////////
// EATextBmpFont.cpp
//
// By Sumedha Kshirsagar and Paul Pedriana.
///////////////////////////////////////////////////////////////////////////////

#include <EAText/EATextBmpFont.h>
#include <EAText/EATextUnicode.h>
#include <coreallocator/icoreallocatormacros.h>
#include <EAStdC/EAString.h>
using namespace EA::StdC;
//#include <EAStdC/EAString.h>
#include <EAStdC/EAScanf.h>
#include <EAIO/EAFileStream.h>
#include <EAIO/EAStreamMemory.h>
#include <EASTL/string.h>
#include <stdio.h>
#include EA_ASSERT_HEADER

namespace EA
{

namespace Text
{

///////////////////////////////////////////////////////////////////////////////
// BmpTextureInfo
///////////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
// BmpTextureInfo
//
BmpTextureInfo::BmpTextureInfo()
  : mTextureFilePath(),
    mnTextureFileSize(0)
{
    mpSource   = mTextureFilePath.c_str();
    mbWritable = false;
}

///////////////////////////////////////////////////////////////////////////////
// ~BmpTextureInfo
//
BmpTextureInfo::~BmpTextureInfo()
{
}

///////////////////////////////////////////////////////////////////////////////
// BmpFont
///////////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
// BmpFont
//
BmpFont::BmpFont(Allocator::ICoreAllocator* pCoreAllocator)
  : Font(pCoreAllocator),
    mFontDescription(),
    mFontMetrics(),
    mGlyphBitmap(),
    mBmpGlyphMetricsMap(EA::Allocator::EASTLICoreAllocator(EATEXT_ALLOC_PREFIX "BmpFont/BmpGlyphMetricsMap", mpCoreAllocator)),
    mKerningMap        (EA::Allocator::EASTLICoreAllocator(EATEXT_ALLOC_PREFIX "BmpFont/KerningMap",    mpCoreAllocator)),
    mTextureInfoArray(),
    mCharGlyphMap      (EA::Allocator::EASTLICoreAllocator(EATEXT_ALLOC_PREFIX "BmpFont/CharGlyphMap", mpCoreAllocator)),
    mpGlyphCache(NULL),
    mbEnableDirectGlyphCacheUse(false),  // Defaults to false because the application drawing system needs to be a little smarter to use it. UTFWin currently can't use it.
    mbSystemMemoryCopy(true)            // This is true for backwards compatibility. It will eventually be disabled.
{
    memset(&mGlyphBitmap, 0, sizeof(mGlyphBitmap));
}

///////////////////////////////////////////////////////////////////////////////
// ~BmpFont
//
BmpFont::~BmpFont()
{
    BmpFont::Close(); 
}

///////////////////////////////////////////////////////////////////////////////
// SetAllocator
//
void BmpFont::SetAllocator(Allocator::ICoreAllocator* pCoreAllocator)
{
    Font::SetAllocator(pCoreAllocator);

    mBmpGlyphMetricsMap.get_allocator().set_allocator(pCoreAllocator);
    mKerningMap        .get_allocator().set_allocator(pCoreAllocator);
    mCharGlyphMap      .get_allocator().set_allocator(pCoreAllocator);
}

///////////////////////////////////////////////////////////////////////////////
// GetFontType
//
FontType BmpFont::GetFontType()
{
    return kFontTypeBitmap;
}

///////////////////////////////////////////////////////////////////////////////
// GetGlyphCache
//
GlyphCache* BmpFont::GetGlyphCache() const
{
    return mpGlyphCache;
}

///////////////////////////////////////////////////////////////////////////////
// SetGlyphCache
//
void BmpFont::SetGlyphCache(GlyphCache* pGlyphCache)
{
    // Verify that the font isn't already open.
    EA_ASSERT(mBmpGlyphMetricsMap.empty());

    mpGlyphCache = pGlyphCache;
}

///////////////////////////////////////////////////////////////////////////////
// GetFontDescription
//
bool BmpFont::GetFontDescription(FontDescription& fontDescription)
{
    if(mFontDescription.mFamily[0]) // If the font info is valid...
    {
        fontDescription = mFontDescription;
        return true;
    }

    return false;
}

///////////////////////////////////////////////////////////////////////////////
// GetFontMetrics
//
bool BmpFont::GetFontMetrics(FontMetrics& fontMetrics)
{
    if(mFontDescription.mFamily[0]) // If the font info is valid...
    {
        fontMetrics = mFontMetrics;
        return true;
    }

    return false;
}

void BmpFont::SetOption(int32_t option, int32_t value)
{
    // We don't lock any mutex because these options must be used before the font is opened.

    switch (option)
    {
        // Not applicable:
        //case kOptionOpenTypeFeatures:
        //case kOptionDPI:
        //case kOptionEnableHinting:
        //case kOptionUseAutoHinting:
        //case kOptionLCD:
        //    break;

        case kOptionEnableDirectGlyphCacheUse:
            mbEnableDirectGlyphCacheUse = (value != 0);
            break;

        case kOptionSystemMemoryCopy:
            mbSystemMemoryCopy = (value != 0);
            break;
    }
}

///////////////////////////////////////////////////////////////////////////////
// GetGlyphIds
//
uint32_t BmpFont::GetGlyphIds(const Char* pCharArray, uint32_t nCharArrayCount, GlyphId* pGlyphIdArray, 
                                bool bUseReplacementGlyph, const uint32_t nGlyphIdStride, bool bWriteInvalidGlyphs)
{
    GlyphId     glyphId;    // Scratch memory in case pGlyphIdArray is NULL.
    const Char* pChar       = pCharArray;
    const Char* pCharEnd    = pCharArray + nCharArrayCount;
    GlyphId*    pGlyphId    = pGlyphIdArray ? pGlyphIdArray : &glyphId;
    uint32_t    glyphCount  = 0;

    while(pChar < pCharEnd)
    {
        CharGlyphMap::const_iterator it = mCharGlyphMap.find(*pChar);

        bool bGlyphOK = it != mCharGlyphMap.end();

        if(bGlyphOK) // The large majority of the time this will be true.
            *pGlyphId = it->second;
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

uint32_t BmpFont::GetGlyphIds(const char8_t* pCharArray, uint32_t nCharArrayCount, GlyphId* pGlyphIdArray, 
                                bool bUseReplacementGlyph, const uint32_t nGlyphIdStride, bool bWriteInvalidGlyphs)
{
    GlyphId        glyphId;    // Scratch memory in case pGlyphIdArray is NULL.
    const char8_t* pChar       = pCharArray;
    const char8_t* pCharEnd    = pCharArray + nCharArrayCount;
    GlyphId*       pGlyphId    = pGlyphIdArray ? pGlyphIdArray : &glyphId;
    uint32_t       glyphCount  = 0;

    while(pChar < pCharEnd)
    {
        CharGlyphMap::const_iterator it = mCharGlyphMap.find((uint8_t)*pChar);

        bool bGlyphOK = it != mCharGlyphMap.end();

        if(bGlyphOK) // The large majority of the time this will be true.
            *pGlyphId = it->second;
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

///////////////////////////////////////////////////////////////////////////////
// IsCharSupported
//
bool BmpFont::IsCharSupported(Char c, Script script)
{
    // We make the assumption here that all fonts support all ASCII characters.
    // This is an assumption that we can likely make for a font engine like this
    // which is used in conditions controlled by us and doesn't need to be 
    // fully arbitrary.
    if(c < 0x0080)
        return true;

    // Some scripts are directly tied to a specific language, and if a font
    // supports that script then it almost certainly supports all characters
    // of interest for both that script and the language associated with that
    // script. Examples of such scripts are Hebrew, Thai, Greek.
    // Some scripts work for multiple languages and thus if a font supports
    // such a script, it may not support all the languages for that script.
    // Examples of such scripts are Latin (English, French, Spanish, etc.) and 
    // Han (Japanese, Traditional Chinese, Simplified Chinese).
    switch (script)
    {
        default:
            return mSupportedScriptSet.test((size_t)script);

        case kScriptUnknown:
            if(c == kCharInvalid)
                return true; // In this case the user doesn't care if the char or script is supported.
            break;

        case kScriptHan:
        case kScriptLatin:
        case kScriptCommon:
            // With these scripts, we cannot possibly tell if a given 
            // character is supported based on the script alone.
            break;
    }

    return mCharGlyphMap.find(c) != mCharGlyphMap.end();
}

///////////////////////////////////////////////////////////////////////////////
// GetSize
//
float BmpFont::GetSize() const
{
    return mFontDescription.mfSize;
}

///////////////////////////////////////////////////////////////////////////////
// SetTransform
//
bool BmpFont::SetTransform(float /*f00*/, float /*f01*/, float /*f10*/, float /*f11*/)
{
    // We don't support dynamic transformation. The user is expected to 
    // implement transformation during bitmap font editing.
    return false;
}

///////////////////////////////////////////////////////////////////////////////
// SetTransform
//
bool BmpFont::SetTransform(float /*fSize*/, float /*fAngle*/, float /*fSkew*/)
{
    // We don't support dynamic transformation. The user is expected to 
    // implement transformation during bitmap font editing.
    return false;
}

    #ifdef EA_DEBUG
    #endif

///////////////////////////////////////////////////////////////////////////////
// GetKerning
//
void BmpFont::DoneGlyphBitmap(const GlyphBitmap* pGlyphBitmap)
{
    #if EATEXT_THREAD_SAFETY_ENABLED
        EA::Thread::AutoFutex autoMutex(mMutex);
    #endif

    EA_ASSERT(pGlyphBitmap == &mGlyphBitmap); (void)pGlyphBitmap; // Avoid unused var warnings.

    #ifdef EA_DEBUG
        mGlyphBitmap.mpData = NULL;
    #endif
}

bool BmpFont::ReadBmpTexture(IO::IStream* pStream, uint32_t textureIndex)
{
    EA::Thread::AutoFutex autoMutex(mMutex);

    bool bResult = false;

    if(textureIndex < mTextureInfoArray.size())
    {
        BmpTextureInfo* const pBmpTextureInfo = mTextureInfoArray[textureIndex];

        pBmpTextureInfo->mFormat  = kTextureFormatARGB;
        pBmpTextureInfo->mTexture = 0;

        bResult = true;

        if(mbEnableDirectGlyphCacheUse && mpGlyphCache) // If there is a (usually global) glyph cache that we can write our textures to...
        {
            pBmpTextureInfo->mpStream = pStream;
            pBmpTextureInfo->mTexture = mpGlyphCache->CreateTexture(pBmpTextureInfo); // This will re-write the pBmpTextureInfo->mTexture value to be of the type that was created.
            pBmpTextureInfo->mpStream = NULL;  //We won't be needing this any more, and we don't want to hold onto it after it's released and becomes stale.

            bResult = (pBmpTextureInfo->mTexture != 0);

            if(bResult)
            {
                TextureInfo* pTextureInfo = mpGlyphCache->AddTextureInfo(pBmpTextureInfo, true, true); // Third 'true' parameter means to ignore any size limits the glyph cache may have.

                bResult = (pTextureInfo != NULL);
            }
        }
    }

    return bResult;
}

bool BmpFont::GetKerning(GlyphId g1, GlyphId g2, Kerning& kerning, int direction, bool /*bHorizontalLayout*/)
{
    bool bReturnValue = false;

    #if (EATEXT_KERNING_SUPPORT > 0)
        if(direction % 2) // If RTL...
            eastl::swap(g1, g2);

        const GlyphIdPair pair(g1, g2);
        const KerningMap::const_iterator it = mKerningMap.find(pair);

        if(it != mKerningMap.end())
        {
            bReturnValue = true;
            kerning = (*it).second;
        }
    #endif

    if(!bReturnValue)
    {
        kerning.mfKernX = 0.f;
        kerning.mfKernY = 0.f;
    }

    return bReturnValue;
}

///////////////////////////////////////////////////////////////////////////////
// GetBitmapFormat
//
BmpFont::BitmapFormat BmpFont::GetBitmapFormat() const
{
    if(!mTextureInfoArray.empty())
        return (BmpFont::BitmapFormat)mTextureInfoArray[0]->mFormat;

    return kBFARGB; // To consider: Return the default format for the given platform, which may be different.
}

///////////////////////////////////////////////////////////////////////////////
// GetBitmapFormat
//
uint32_t BmpFont::GetTextureCount() const
{
    return (uint32_t)mTextureInfoArray.size();
}

///////////////////////////////////////////////////////////////////////////////
// GetBmpTextureInfo
//
BmpTextureInfo* BmpFont::GetBmpTextureInfo(uint32_t textureIndex)
{
    if(textureIndex < (uint32_t)mTextureInfoArray.size())
        return mTextureInfoArray[(eastl_size_t)textureIndex];

    return NULL;
}

} // namespace Text

} // namespace EA

///////////////////////////////////////////////////////////////////////////////
// EATextBreak.cpp
//
// By Paul Pedriana - 2004
//
///////////////////////////////////////////////////////////////////////////////

#include <EAText/EATextBreak.h>
#include <EAText/EATextScript.h>
#include <coreallocator/icoreallocator_interface.h>
#include <coreallocator/icoreallocatormacros.h>
#include <EASTL/core_allocator_adapter.h>
#include <EASTL/string.h>
#include <EASTL/list.h>
#include EA_ASSERT_HEADER

///////////////////////////////////////////////////////////////////////////////
// EATEXT_UNISCRIBE_ENABLED
//
// Defined as 0 or 1, default is 1 for Windows, 0 for others.
// We use Uniscribe on Windows to assist in some things such as Thai line
// breaking functionaliyt.
//
#ifndef EATEXT_UNISCRIBE_ENABLED
    // Under Windows, we use Uniscribe (usp10.dll) for Thai word/line breaking services.
        #define EATEXT_UNISCRIBE_ENABLED 0
#endif

namespace EA
{

namespace Text
{

///////////////////////////////////////////////////////////////////////////////
// WordBreakDictionary
///////////////////////////////////////////////////////////////////////////////

#if EATEXT_UNISCRIBE_ENABLED
    typedef eastl::basic_string<Char, EA::Allocator::EASTLICoreAllocator> String;
    typedef eastl::list<String, EA::Allocator::EASTLICoreAllocator>       StringList;

    StringList* gpBreakDictionaryAdditionList = NULL;
#endif

EATEXT_API void InitWordBreakDictionary()
{
    // It turns out we don't need to do anything here. 
    // Possibly we want to set the allocator here instead of 
    // setting it in the AddWordBreakDictionaryEntry function.

    #if EATEXT_UNISCRIBE_ENABLED
        gpBreakDictionaryAdditionList = CORE_NEW(EA::Text::GetAllocator(), "gpBreakDictionaryAdditionList", EA::Allocator::MEM_PERM) StringList;
    #endif
}

EATEXT_API void ShutdownWordBreakDictionary()
{
    #if EATEXT_UNISCRIBE_ENABLED
        // This will free the memory allocated for the entries.
        if(gpBreakDictionaryAdditionList)
        {
            gpBreakDictionaryAdditionList->clear();
            CORE_DELETE(EA::Text::GetAllocator(), gpBreakDictionaryAdditionList);
        }
    #endif
}

EATEXT_API void AddWordBreakDictionaryEntry(const Char* pWord)
{
    #if EATEXT_UNISCRIBE_ENABLED
        EA_ASSERT(gpBreakDictionaryAdditionList);

        if(gpBreakDictionaryAdditionList)
        {
            if(gpBreakDictionaryAdditionList->empty())
                gpBreakDictionaryAdditionList->get_allocator().set_allocator(EA::Text::GetAllocator());

            gpBreakDictionaryAdditionList->push_back();
            String& sEntry = gpBreakDictionaryAdditionList->back();
            sEntry.get_allocator().set_allocator(EA::Text::GetAllocator());
            sEntry = pWord;
        }
    #else
        (void)pWord;
    #endif
}

///////////////////////////////////////////////////////////////////////////////
// BreakIteratorBase
///////////////////////////////////////////////////////////////////////////////

uint32_t BreakIteratorBase::SetPosition(uint32_t absolutePosition)
{
    // EA_ASSERT(absolutePosition <= mIterator.GetSize());
    mIterator.SetPosition(absolutePosition);
    return mIterator.GetPosition();
}

uint32_t BreakIteratorBase::SetRelativePosition(int32_t relativePosition)
{
    const int32_t absolutePosition = (int32_t)mIterator.GetPosition() + relativePosition;

    mIterator.SetPosition((uint32_t)absolutePosition);

    return mIterator.GetPosition();
}

///////////////////////////////////////////////////////////////////////////////
// CharacterBreakIterator
///////////////////////////////////////////////////////////////////////////////

static inline bool IsBreakableControl(Char c)
{
    // kCharZWNJ and kCharZWJ are of type Cf (kCCFlagFormatChar), 
    // but we must exclude them as known-breakable. However, other break 
    // logic might allow a break next to them anyway.

    return IsCharCategory(c, kCCFlagControlChar | kCCFlagFormatChar | kCCFlagLineSeparator | kCCFlagParagraphSeparator) && (c != kCharZWNJ) && (c != kCharZWJ);
}

uint32_t CharacterBreakIterator::GetPrevCharBreak()
{
    // See The Unicode Standard v3.0, Chapter 3, section 5 (page 43).
    // See The Unicode Standard v4.0, Chapter 3, section 6 (page 70).
    // See also the Unicode technical report #29.
    // We need to walk to the beginning of the previous cluster.

    // Currently we do the not-highly-efficient technique of starting
    // at the front and iterating forwards, as opposed to the technique
    // of iterating backwards. The latter would require logic similar to
    // but not identical to iterating fowards. For the time being,
    // we do it this way in order to save a few hours' coding time.
    // If you need this to be faster, bug the maintainer of this library.
    const uint32_t nOriginalPosition = mIterator.GetPosition();

    uint32_t nCurrentPosition = 0;
    mIterator.SetPosition(0);

    while(!mIterator.AtEnd())
    {
        const uint32_t nNewPosition = GetNextCharBreak();

        if(nNewPosition >= nOriginalPosition)
        {
            mIterator.SetPosition(nCurrentPosition);
            break;
        }

        nCurrentPosition = nNewPosition;
    }

    return mIterator.GetPosition();
}

uint32_t CharacterBreakIterator::GetNextCharBreak()
{
    // See The Unicode Standard v3.0, Chapter 3, section 5 (page 43).
    // See The Unicode Standard v4.0, Chapter 3, section 6 (page 70).
    // See also the Unicode technical report #29.
    // We need to walk to the end of the current cluster.

    if(!mIterator.AtEnd())
    {
        Char cCurrent = *mIterator;
        ++mIterator;
        Char cNext    = *mIterator; // Note that cNext might possibly be kCharInvalid in the case that mIterator hit the end.

        while(!mIterator.AtEnd())
        {
            if(cCurrent == kCharCR)
            {
                if(cNext != kCharLF)
                    break; // We can break here.
                // Else we can never break between CR and LF.
            }
            else if((IsBreakableControl(cCurrent)) || (cCurrent == kCharLF) || 
                    (IsBreakableControl(cNext))    || (cNext    == kCharLF) || (cNext == kCharCR))
            {
                break; // We can break here.
            }
            else if(!IsGraphemeExtend(cNext))
            {
                const HangulSyllableType hCurrent = GetHangulSyllableType(cCurrent);

                if(hCurrent != kHSTNone) // If it's a Hangul syllable type...
                {
                    const HangulSyllableType hNext = GetHangulSyllableType(cNext);

                    if(hNext != kHSTNone) // If we have two Hangul syllables in a row...
                    {
                        switch (hCurrent)
                        {
                            case kHSTLeadingJamo:
                                if(hNext != kHSTTrailingJamo)
                                    goto Continue; // We cannot break;
                                break;

                            case kHSTVowelJamo:
                            case kHSTLVSyllable:
                                if((hNext == kHSTVowelJamo) || (hNext == kHSTTrailingJamo))
                                    goto Continue; // We cannot break;
                                break;

                            case kHSTTrailingJamo:
                            case kHSTLVTSyllable:
                                if(hNext == kHSTTrailingJamo)
                                    goto Continue; // We cannot break;
                                break;

                            case kHSTNone:
                                break;
                        }
                    }
                }

                break; // We can break here, as there isn't an unbreakable Hangul sequence.
            }

            Continue:
            cCurrent = cNext;
            ++mIterator;
            cNext    = *mIterator; // Note that cNext might possibly be kCharInvalid, in the case that mIterator hit the end.
        }
    }

    return mIterator.GetPosition();
}

///////////////////////////////////////////////////////////////////////////////
// WordBreakIterator
///////////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
// GetPrevChar
//
Char GetPrevChar(const CharacterBreakIterator& cbi)
{
    CharacterBreakIterator cbiPrev(cbi);
    cbiPrev.GetPrevCharBreak(); // Go back to cCurrent. Then we'll go back to cCurrent - 1.

    if(!cbiPrev.AtBegin())
    {
        cbiPrev.GetPrevCharBreak();
        return *cbiPrev;
    }

    return kCharInvalid;
}

///////////////////////////////////////////////////////////////////////////////
// GetNextChar
//
Char GetNextChar(const CharacterBreakIterator& cbi)
{
    CharacterBreakIterator cbiNext(cbi);
    cbiNext.GetNextCharBreak(); // It's OK if we are at the end, the iterator will just stay there.

    return *cbiNext;
}

///////////////////////////////////////////////////////////////////////////////
// IsKatakana
//
static bool IsKatakana(Char c)
{
    // I'm not finding a clear definition of what is Katakana. Some Unicode
    // writings are saying that [0x3031 - 0x3035] are Katakana.

    if(((c - 0x30A0u) <= 0x30FFu - 0x30A0u) || // kBlockKatakana
       ((c - 0x3031u) <= 0x3035u - 0x3031u) || // Kana marks
       ((c - 0x31F0u) <= 0x31FFu - 0x31F0u))   // kBlockKatakanaPhoneticExtensions
    {
        return true;
    }

    return false;
}

///////////////////////////////////////////////////////////////////////////////
// IsALetter
// 
// These are use for identifying symbols that are alphabetic letters that 
// are part of a word.
//
static bool IsALetter(Char c)
{
    if(IsCharAlphabetic(c) || (c == kCharNBSP) || (c == 0x05F3))
    {
        if(!IsCharIdeographic(c) && !IsGraphemeExtend(c) && !IsKatakana(c))
        {
            const Script s = GetScriptFromChar(c);

            if((s != kScriptThai) && (s != kScriptLao) && (s != kScriptHiragana))
                return true;
        }
    }

    return false;
}

///////////////////////////////////////////////////////////////////////////////
// IsMidLetter
// 
// These are use for identifying symbols that are between regular 
// alphabetic letters and make up part of a word. Example: "don't"
//
static bool IsMidLetter(Char c)
{
    return ((c == 0x0027) ||  // APOSTROPHE
            (c == 0x00B7) ||  // MIDDLE DOT
            (c == 0x05F4) ||  // HEBREW PUNCTUATION GERSHAYIM
            (c == 0x2019) ||  // RIGHT SINGLE QUOTATION MARK (curly apostrophe)
            (c == 0x2027) ||  // HYPHENATION POINT
            (c == 0x003A));   // COLON (used in Swedish)
}

///////////////////////////////////////////////////////////////////////////////
// IsMidNum
// 
// These are use for identifying symbols within numbers, such as ',' and '.'
//
static bool IsMidNum(Char c)
{
    return ((c == 0x002C) ||  // COMMA
            (c == 0x002E) ||  // FULL STOP
            (c == 0x003B) ||  // SEMICOLON
            (c == 0x037E) ||  // GREEK QUESTION MARK
            (c == 0x0589) ||  // ARMENIAN FULL STOP
            (c == 0x060D) ||  // ARABIC DATE SEPARATOR
            (c == 0x2044) ||  // FRACTION SLASH
            (c == 0xFE10) ||  // PRESENTATION FORM FOR VERTICAL COMMA
            (c == 0xFE13) ||  // PRESENTATION FORM FOR VERTICAL COLON
            (c == 0xFE14));   // PRESENTATION FORM FOR VERTICAL SEMICOLON
}

///////////////////////////////////////////////////////////////////////////////
// IsLineBreakNumeric
// 
// Returns true if the line break property of the character is Numeric.
// This means digit characters. Note that Chinese has a symbol for one, two,
// three, etc, but these are not digit characters but are instead words.
//
static bool IsLineBreakNumeric(Char c)
{
    // We choose to support a subset of the full Unicode script set.
    // For a full list of all LineBreak Numerics, see the LineBreak.txt 
    // file from the Unicode database and look for chars of type NU.

    // Alternative mechanism which is table-based, but supports all scripts:
    //    return (GetCharCategory(c) == kCCDecimalDigitNumber);

    // Alternative mechanism which is like below but more general but possibly slower:
    //    return (GetLineBreakCategory(c) == kLBCNumeric);

    if((c - 0x0030u) < 10u) // Western digits ('0', '1', etc.)
        return true;

    if((c - 0x0660u) < 10u) // Arabic-indic digits
        return true;

    if((c - 0x06F0u) < 10u) // Extended Arabic-indic digits
        return true;

    if((c - 0x0966u) < 10u) // Devanagari (Hindi) digits
        return true;

    if((c - 0x0E50u) < 10u) // Thai digits
        return true;

    if((c == 0x066B) || (c == 0x066C)) // Arabic decimal and thousands separators.
        return true;                   // I'm not sure if we want to go through the trouble of checking this.

    // Disabled because we save space by not supporting the 
    // following scripts, though we can possibly have an 
    // enabling #define to do so.
    //
    //if((c - 0x09E6u) < 10u) // Bengali digits
    //    return true;
    //
    //if((c - 0x0A66u) < 10u) // Gurmukhi digits
    //    return true;
    //
    //if((c - 0x0AE6u) < 10u) // Gujarati digits
    //    return true;
    //
    //if((c - 0x0B66u) < 10u) // Oriya digits
    //    return true;
    //
    //if((c - 0x0BE6u) < 10u) // Tamil digits
    //    return true;
    //
    //if((c - 0x0C66u) < 10u) // Telugu digits
    //    return true;
    //
    //if((c - 0x0CE6u) < 10u) // Kannada digits
    //    return true;
    //
    //if((c - 0x0D66u) < 10u) // Malayalam digits
    //    return true;
    //
    //if((c - 0x0ED0u) < 10u) // Lao digits
    //    return true;
    //
    //if((c - 0x0F20u) < 10u) // Tibetan digits
    //    return true;
    //
    //if((c - 0x1040u) < 10u) // Myanmar digits
    //    return true;
    //
    //if((c - 0x17E0u) < 10u) // Khmer digits
    //    return true;
    //
    //if((c - 0x1810u) < 10u) // Mongolian digits
    //    return true;
    //
    //if((c - 0x1946u) < 10u) // Limbu digits
    //    return true;
    //
    //if((c - 0x19D0u) < 10u) // New Tai Lue digits
    //    return true;

    return false;
}

uint32_t WordBreakIterator::GetPrevWordBreak(int /*wordBreakType*/)
{
    // Currently we do the not-highly-efficient technique of starting
    // at the front and iterating forwards, as opposed to the technique
    // of iterating backwards. The latter would require logic similar to
    // but not identical to iterating fowards. For the time being,
    // we do it this way in order to save a few hours' coding time.
    const uint32_t nOriginalPosition = mIterator.GetPosition();

    uint32_t nCurrentPosition = 0;
    mIterator.SetPosition(0);

    while(!mIterator.AtEnd())
    {
        const uint32_t nNewPosition = GetNextWordBreak();

        if(nNewPosition >= nOriginalPosition)
        {
            mIterator.SetPosition(nCurrentPosition);
            break;
        }

        nCurrentPosition = nNewPosition;
    }

    return mIterator.GetPosition();
}

uint32_t WordBreakIterator::GetNextWordBreak(int)
{
    // See Unicode technical report #29.
    // We need to iterate by grapheme clusters, and thus will use our CharBreakIterator
    // to do the base navigation instead of directly using our mIterator.

    if(!mIterator.AtEnd())
    {
        Char cCurrent = *mIterator; // As per rule 3, the first char of the cluster is the char used for the word break determination.
        GetNextCharBreak();         // Go to the beginning of the next character cluster.
        Char cNext    = *mIterator; // Note that cNext might possibly be kCharInvalid, in the case that mIterator hit the end.

        // What this loop does is find any reason that the current character *isn't* at a word break.
        while(!mIterator.AtEnd())
        {
            // Here we create a scope here for the code below, due to our declaration of variables within the code.
            {
                // As per rule #4, if we have a format character, we ignore it and use whatever character was before it.
                // Note: We need to do the same thing forward if cNext is a format character. 
                if((cCurrent != kCharZWNJ) && (cCurrent != kCharZWJ) && (GetCharCategory(cCurrent) == kCCFormatChar))
                {
                    CharacterBreakIterator cbiPrev(*this);
                    cbiPrev.GetPrevCharBreak(); // Go back to cCurrent. Then we'll go back to cCurrent - 1.
                
                    while(!cbiPrev.AtBegin())
                    {
                        cbiPrev.GetPrevCharBreak();
                        cCurrent = *cbiPrev;
                
                        if((cCurrent == kCharZWNJ) || (cCurrent == kCharZWJ) || (GetCharCategory(cCurrent) != kCCFormatChar))
                            break;
                    }
                }

                if((cNext != kCharZWNJ) && (cNext != kCharZWJ) && (GetCharCategory(cNext) == kCCFormatChar))
                    goto Continue; // Rule #4. // Format characters can't be word break boundaries.

                // Alphabetic checks. 
                const bool bCurrentIsALetter = IsALetter(cCurrent);
                const bool bNextIsALetter    = IsALetter(cNext);

                if(bCurrentIsALetter && bNextIsALetter)
                    goto Continue; // Rule #5. Don't break between two alphabetic characters.

                // To consider: Check for apostrophes next to vowels in some European languages (rule #5a).

                if(bCurrentIsALetter && IsMidLetter(cNext)) // If we have a case like "don't" or "abc:def" or "abc.def" (where . is not period but a Unicode middle dot).
                {
                    // We need to peek at the letter after cNext. We are looking for a sequence such as "n't" in the word "can't".
                    const Char cNextNext = GetNextChar(*this);

                    if(IsALetter(cNextNext))
                        goto Continue; // Rule #6. Don't break on an intra-word 'mid-letter'.
                    // Else we have a case like "don' " or "don'5" and so the mid letter doesn't count as binding two parts of a word.
                }

                if(IsMidLetter(cCurrent) && bNextIsALetter) // If we have a case like "?'t" or "?:def" (where ? means unknown and we need to go back and look at it)...
                {
                    // We need to peek at the letter before cCurrent. We are looking for a sequence such as "n't" in the word "can't".
                    const Char cPrev = GetPrevChar(*this);

                    if(IsALetter(cPrev))
                        goto Continue; // Rule #7. Don't break on an intra-word 'mid-letter'.
                    // Else we have a case like " 't" or "5:def" and so the mid letter doesn't count as binding two parts of a word.
                }

                // To consider: Do checks here for words in scripts that can't be broken by character
                // rules. Usually these involve dictionary approaches. Thai is such an example.

                // Numeric checks
                const bool bNextIsNumeric = IsLineBreakNumeric(cNext); // IsLineBreakNumeric is basically the same as isdigit() but more locale-aware.

                if(bCurrentIsALetter && bNextIsNumeric) // If we have a case like "abc5"...
                    goto Continue; // Rule #9. A letter followed by a digit doesn't cause a word break.

                const bool bCurrentIsNumeric = IsLineBreakNumeric(cCurrent);

                if(bCurrentIsNumeric)
                {
                    if(bNextIsNumeric || bNextIsALetter) // If we have a case like "56" or "5a"...
                        goto Continue; // Rule #8 & #10. Letters and digits next to each other don't cause word breaks.

                    if(IsMidNum(cNext)) // If cNext is '.' or ',' or some other chars that can appear within a number.
                    {
                        // We need to peek at the letter after cNext. We are looking for a sequence such as "3.7" in the word "163.765".
                        const Char cNextNext = GetNextChar(*this);

                        if(IsLineBreakNumeric(cNextNext)) // If the character after the (e.g.) decimal point is a digit...
                            goto Continue; // Rule #12. Don't break within a number.
                    }
                }

                if(IsMidNum(cCurrent) && bNextIsNumeric) // If we have a case like ".7"...
                {
                    // We need to peek at the letter before cCurrent. We are looking for a sequence such as "3.7" in the word "163.765".
                    const Char cPrev = GetPrevChar(*this);

                    if(IsLineBreakNumeric(cPrev)) // If the character before the (e.g.) decimal point is a digit...
                        goto Continue; // Rule #11. Don't break within a number.
                }

                const bool bCurrentIsKatakana = IsKatakana(cCurrent);
                const bool bNextIsKatakana    = IsKatakana(cNext);

                if(bCurrentIsKatakana && bNextIsKatakana)
                    goto Continue; // Rule #13. Don't break within Katakana.

                // To consider: Include '.' to count towards bNextIsExtendNumLet.
                const bool bNextIsExtendNumLet = IsCharCategory(cNext, kCCFlagConnectorPunctuation); // These are '_' chars and are similar connector chars that Japanese uses.

                if(bNextIsExtendNumLet) // if cNext is '_' or a similar connector char...
                {
                    if(bCurrentIsALetter || bCurrentIsNumeric || bCurrentIsKatakana)
                        goto Continue; // Rule #13a. Don't break between alphanumerics and connector chars.
                }

                const bool bCurrentIsExtendNumLet = IsCharCategory(cCurrent, kCCFlagConnectorPunctuation);

                if(bCurrentIsExtendNumLet)
                {
                    if(bNextIsALetter || bNextIsNumeric || bNextIsKatakana || bNextIsExtendNumLet)
                        goto Continue; // Rule #13b. Don't break between alphanumerics and connector chars.
                }
            }

            // We are at a word break. However, the user may have set mWordBreakType to filter 
            // some types of word breaks (e.g. user wants just beginning-of-word) word breaks.
            if((mWordBreakType & kWordBreakTypeAll) != kWordBreakTypeAll) // If the user specified anything but all... 
            {
                // Note: This is not a fully correct solution, as words can break 
                // when there is something other than space between them. A proper 
                // solution probably involves addition of some state maintenance above.

                // For this code, let's assume we have the string "abc  def".
                //                                                    ^^^
                //                                                    eib
                // The three positions marked above refer to word end, word inter, and word begin break positions.

                const bool bCurrentIsSpace = IsSpace(cCurrent, kSTAll, false);
                const bool bNextIsSpace    = IsSpace(cNext,    kSTAll, false);

                if(mWordBreakType & kWordBreakTypeBegin)
                {
                    if(bCurrentIsSpace && !bNextIsSpace)
                        break;
                }

                if(mWordBreakType & kWordBreakTypeEnd)
                {
                    if(!bCurrentIsSpace && bNextIsSpace)
                        break;
                }

                if(mWordBreakType & kWordBreakTypeInter)
                {
                    if(bCurrentIsSpace && bNextIsSpace)
                        break;
                }
            }
            else
                break; // The user wants to break at all WordBreakTypes

            Continue:
            cCurrent = cNext;
            GetNextCharBreak();     // Go to the beginning of the next character cluster.
            cNext    = *mIterator;  // Note that cNext might possibly be kCharInvalid, in the case that mIterator hit the end.
        }
    }

    return mIterator.GetPosition();
}

///////////////////////////////////////////////////////////////////////////////
// SentenceBreakIterator
///////////////////////////////////////////////////////////////////////////////

static bool IsBreakUppercase(Char c)
{
    return IsCharCategory(c, kCCFlagUppercaseLetter | kCCFlagTitlecaseLetter);

    // Also, strictly speaking, 0x2160 - 0x216F (Roman numerals) and
    // 0x24B6 - 0x24CF (Latin letters with circles around them) are upper case. 
    // We'll ignore them for now.
}

/*
static bool IsLineBreakQuotation(Char c) // This branch is taken the large majority of the time.
{
    if(c < 0x0218) // This branch is taken the large majority of the time.
        return ((c == 0x0022) || (c == 0x0027) || (c == 0x00AB) || (c == 0x00BB));

    if(c < 0x021E)
    {
        // To consider: we can possibly dispose of these checks, as these are uncommon chars.
        if((c - 0x2E00u) <= (0x2E0Du - 0x2E00u))
            return true;

        switch (c)
        {
            case 0x0218:
            case 0x2019:
            case 0x201B:
            case 0x201C:
            case 0x201D:
            case 0x201F:
            case 0x2039:
            case 0x203A:
            case 0x23B6:
            case 0x275B:
            case 0x275C:
            case 0x275D:
            case 0x275E:
            case 0x2E1C:
            case 0x2E1D:
                return true;
        }
    }

    return false;
}

static bool IsSep(Char c)
{
    return ((c == 0x000A) || // LINE FEED (LF)
            (c == 0x000D) || // CARRIAGE RETURN (CR)
            (c == 0x0085) || // NEXT LINE (NEL)
            (c == 0x2028) || // LINE SEPARATOR (LS)
            (c == 0x2029));  // PARAGRAPH SEPARATOR (PS)
}

static bool IsSentenceSpace(Char c)
{
    return IsCharWhiteSpace(c) && !IsSep(c) && (c != 0x00A0);
}

static bool IsSentenceClose(Char c)
{
    if(IsCharCategory(c, kCCFlagStartPunctuation | kCCFlagEndPunctuation) || IsLineBreakQuotation(c))
    {
        if((c != 0x002E) && !IsCharSTerm(c) && (c != 0x05F3))
            return true;
    }

    return false;
}
*/

uint32_t SentenceBreakIterator::GetPrevSentenceBreak()
{
    // Currently we do the not-highly-efficient technique of starting
    // at the front and iterating forwards, as opposed to the technique
    // of iterating backwards. The latter would require logic similar to
    // but not identical to iterating fowards. 
    const uint32_t nOriginalPosition = mIterator.GetPosition();

    uint32_t nCurrentPosition = 0;
    mIterator.SetPosition(0);

    while(!mIterator.AtEnd())
    {
        const uint32_t nNewPosition = GetNextSentenceBreak();

        if(nNewPosition >= nOriginalPosition)
        {
            mIterator.SetPosition(nCurrentPosition);
            break;
        }

        nCurrentPosition = nNewPosition;
    }

    return mIterator.GetPosition();
}

uint32_t SentenceBreakIterator::GetNextSentenceBreak()
{
    // See Unicode technical report #29.
    // We need to iterate by grapheme clusters, and thus will use our CharBreakIterator
    // to do the base navigation instead of directly using our mIterator.
    // We interpret the rules in TR 29 in a fairly direct way. Our best alternative
    // may be to employ a regular expression evaluator.

    if(!mIterator.AtEnd())
    {
        int nRelativePosition(0);

        Char cCurrent = *mIterator; // As per rule 4, the first char of the cluster is the char used for the word break determination.
        GetNextCharBreak();
        Char cNext    = *mIterator; // Note that cNext might possibly be kCharInvalid, in the case that mIterator hit the end.

        while(!mIterator.AtEnd())
        {
            if((cCurrent == kCharLF) || (cCurrent == kCharCR) || (cCurrent == kCharNEL) || (cCurrent == kCharLSEP) || (cCurrent == kCharPSEP))
                break; // As per rule 3, break after paragraph separators.

            // As per rule #5, if we have a format character, we ignore it and use whatever character was before it.
            // Note: We need to do the same thing forward if cNext is a format character.
            if((cCurrent != kCharZWNJ) && (cCurrent != kCharZWJ) && (GetCharCategory(cCurrent) == kCCFormatChar))
            {
                CharacterBreakIterator cbiPrev(*this);
                cbiPrev.GetPrevCharBreak(); // Go back to cCurrent. Then we'll go back to cCurrent - 1.
            
                while(!cbiPrev.AtBegin())
                {
                    cbiPrev.GetPrevCharBreak();
                    cCurrent = *cbiPrev;
            
                    if((cCurrent == kCharZWNJ) || (cCurrent == kCharZWJ) || (GetCharCategory(cCurrent) != kCCFormatChar))
                        break;
                }
            }

            if((cNext != kCharZWNJ) && (cNext != kCharZWJ) && (GetCharCategory(cNext) == kCCFormatChar))
                goto Continue; // Rule #5.

            // What we do here is look for character sequences that involve periods but which 
            // don't terminate sentences. This kind of pattern matching is better done with 
            // conventional pattern matching such as regular expressions. However, it would be
            // fairly expensive computation-wise to do such a thing, so we attempt to hard-code
            // a reasonable implementation here. These are rules #6 - #11.

            {
                const bool bCurrentIsATerm = (cCurrent == 0x002E); // 002E is FULL STOP (i.e. period)

                if(bCurrentIsATerm)
                {
                    const bool bNextIsNumeric = IsLineBreakNumeric(cNext);

                    if(bNextIsNumeric)
                        goto Continue; // Rule #6.

                    const bool bNextIsUpper = IsBreakUppercase(cNext);

                    if(bNextIsUpper)
                    {
                        // If prev is uppercase, we have an acronym like U.S. and we  
                        // don't want to consider the period to be a sentence ender.
                        const Char cPrev = GetPrevChar(*this);
                        const bool bPrevIsUpper = IsBreakUppercase(cPrev);

                        if(bPrevIsUpper)
                            goto Continue; // Rule #7
                    }
                }
            }

            // To do: Need to implement rules 8-11. These rules require more complicated 
            // wildcard-like matching, but aren't too hard to implement directly.

            // Check for that which can end a sentence. This is a poor man's version of rule #11.
            if(IsCharSTerm(cCurrent))
                break;

            Continue:
            ++nRelativePosition;
            cCurrent = cNext;
            GetNextCharBreak();
            cNext    = *mIterator;  // Note that cNext might possibly be kCharInvalid, in the case that mIterator hit the end.
        }
    }

    return mIterator.GetPosition();
}

///////////////////////////////////////////////////////////////////////////////
// ParagraphBreakIterator
///////////////////////////////////////////////////////////////////////////////

uint32_t ParagraphBreakIterator::GetPrevParagraphBreak()
{
    // Currently we do the not-highly-efficient technique of starting
    // at the front and iterating forwards, as opposed to the technique
    // of iterating backwards. The latter would require logic similar to
    // but not identical to iterating fowards. 
    const uint32_t nOriginalPosition = mIterator.GetPosition();

    uint32_t nCurrentPosition = 0;
    mIterator.SetPosition(0);

    while(!mIterator.AtEnd())
    {
        const uint32_t nNewPosition = GetNextParagraphBreak();

        if(nNewPosition >= nOriginalPosition)
        {
            mIterator.SetPosition(nCurrentPosition);
            break;
        }

        nCurrentPosition = nNewPosition;
    }

    return mIterator.GetPosition();
}

uint32_t ParagraphBreakIterator::GetNextParagraphBreak()
{
    if(!mIterator.AtEnd())
    {
        Char cCurrent = *mIterator;
        ++mIterator;
        Char cNext    = *mIterator; // Note that cNext might possibly be kCharInvalid in the case that mIterator hit the end.

        while(!mIterator.AtEnd())
        {
            if(cCurrent == kCharCR)
            {
                if(cNext != kCharLF)
                    break; // We can break here.
                // Else we can never break between CR and LF.
            }
            else if(cCurrent == kCharLF)
            {
                break; // We can break here (as \n\r counts as two line breaks.)
            }
            else if(cCurrent  == kCharPSEP)
                break;

            cCurrent = cNext;
            ++mIterator;
            cNext    = *mIterator; // Note that cNext might possibly be kCharInvalid, in the case that mIterator hit the end.
        }
    }

    return mIterator.GetPosition();
}

///////////////////////////////////////////////////////////////////////////////
// LineBreakIterator
///////////////////////////////////////////////////////////////////////////////

enum BreakAction
{
    kBADirect,              // A line break opportunity exists between two adjacent characters of the given line breaking classes. e.g. "a b"
    kBAIndirect,            // A line break opportunity exists between two characters of the given line breaking classes only if they are separated by one or more spaces. e.g. "a \"b"
    kBACombiningIndirect,   // 
    kBACombiningProhibited, // 
    kBAProhibited,          // No line break opportunity exists between two characters of the given line breaking classes, even if they are separated by one or more space characters.
    kBAExplicit,            // \n, paragraph separator, etc.
    kBAHangulSpace          // 
};

// Define some short-cuts for the table
#define oo kBADirect
#define SS kBAIndirect
#define cc kBACombiningIndirect
#define CC kBACombiningProhibited 
#define XX kBAProhibited

// Break table
//
// The Southeast Asian (Thai/Lao) column is the same as AL for this table, 
// as we use this row of the table only when we are analyzing a transition from non-Thai to Thai.
//
static const char kBreakTable[][kLBCSoutheastAsian + 1] =
{   //                  ---     'after'  class  ------
    //        1   2   3   4   5   6   7   8   9  10  11  12  13  14  15  16  17  18  19  20  21   22  23  24  25  26  27
    //       OP, CL, QU, GL, NS, EX, SY, IS, PR, PO, NU, AL, ID, IN, HY, BA, BB, B2, ZW, CM, WJ,  H2, H3, JL, JV, JT, SA = after class
    /*OP*/ { XX, XX, XX, XX, XX, XX, XX, XX, XX, XX, XX, XX, XX, XX, XX, XX, XX, XX, XX, CC, XX,  XX, XX, XX, XX, XX, XX, }, // OP open
    /*CL*/ { oo, XX, SS, SS, XX, XX, XX, XX, oo, SS, oo, oo, oo, oo, SS, SS, oo, oo, XX, cc, XX,  oo, oo, oo, oo, oo, oo, }, // CL close
    /*QU*/ { XX, XX, SS, SS, SS, XX, XX, XX, SS, SS, SS, SS, SS, SS, SS, SS, SS, SS, XX, cc, XX,  SS, SS, SS, SS, SS, SS, }, // QU quotation
    /*GL*/ { SS, XX, SS, SS, SS, XX, XX, XX, SS, SS, SS, SS, SS, SS, SS, SS, SS, SS, XX, cc, XX,  SS, SS, SS, SS, SS, SS, }, // GL glue
    /*NS*/ { oo, XX, SS, SS, SS, XX, XX, XX, oo, oo, oo, oo, oo, oo, SS, SS, oo, oo, XX, cc, XX,  oo, oo, oo, oo, oo, oo, }, // NS no-start
    /*EX*/ { oo, XX, SS, SS, SS, XX, XX, XX, oo, oo, oo, oo, oo, oo, SS, SS, oo, oo, XX, cc, XX,  oo, oo, oo, oo, oo, oo, }, // EX exclamation/interrogation
    /*SY*/ { oo, XX, SS, SS, SS, XX, XX, XX, oo, oo, SS, oo, oo, oo, SS, SS, oo, oo, XX, cc, XX,  oo, oo, oo, oo, oo, oo, }, // SY Syntax (slash)
    /*IS*/ { oo, XX, SS, SS, SS, XX, XX, XX, oo, oo, SS, SS, oo, oo, SS, SS, oo, oo, XX, cc, XX,  oo, oo, oo, oo, oo, SS, }, // IS infix (numeric) separator
    /*PR*/ { SS, XX, SS, SS, SS, XX, XX, XX, oo, oo, SS, SS, SS, oo, SS, SS, oo, oo, XX, cc, XX,  SS, SS, SS, SS, SS, SS, }, // PR prefix
    /*PO*/ { oo, XX, SS, SS, SS, XX, XX, XX, oo, oo, oo, oo, oo, oo, SS, SS, oo, oo, XX, cc, XX,  oo, oo, oo, oo, oo, oo, }, // NU numeric
    /*NU*/ { oo, XX, SS, SS, SS, XX, XX, XX, oo, SS, SS, SS, oo, SS, SS, SS, oo, oo, XX, cc, XX,  oo, oo, oo, oo, oo, SS, }, // AL alphabetic
    /*AL*/ { oo, XX, SS, SS, SS, XX, XX, XX, oo, oo, SS, SS, oo, SS, SS, SS, oo, oo, XX, cc, XX,  oo, oo, oo, oo, oo, SS, }, // AL alphabetic
    /*ID*/ { oo, XX, SS, SS, SS, XX, XX, XX, oo, SS, oo, oo, oo, SS, SS, SS, oo, oo, XX, cc, XX,  oo, oo, oo, oo, oo, oo, }, // ID ideograph (atomic)
    /*IN*/ { oo, XX, SS, SS, SS, XX, XX, XX, oo, oo, oo, oo, oo, SS, SS, SS, oo, oo, XX, cc, XX,  oo, oo, oo, oo, oo, oo, }, // IN inseparable
    /*HY*/ { oo, XX, SS, SS, SS, XX, XX, XX, oo, oo, SS, oo, oo, oo, SS, SS, oo, oo, XX, cc, XX,  oo, oo, oo, oo, oo, oo, }, // HY hyphens and spaces
    /*BA*/ { oo, XX, SS, SS, SS, XX, XX, XX, oo, oo, oo, oo, oo, oo, SS, SS, oo, oo, XX, cc, XX,  oo, oo, oo, oo, oo, oo, }, // BA break after 
    /*BB*/ { SS, XX, SS, SS, SS, XX, XX, XX, SS, SS, SS, SS, SS, SS, SS, SS, SS, SS, XX, cc, XX,  SS, SS, SS, SS, SS, SS, }, // BB break before 
    /*B2*/ { oo, XX, SS, SS, SS, XX, XX, XX, oo, oo, oo, oo, oo, oo, SS, SS, oo, XX, XX, cc, XX,  oo, oo, oo, oo, oo, oo, }, // B2 break either side, but not pair
    /*ZW*/ { oo, oo, oo, oo, oo, oo, oo, oo, oo, oo, oo, oo, oo, oo, oo, oo, oo, oo, XX, oo, oo,  oo, oo, oo, oo, oo, oo, }, // ZW zero width space
    /*CM*/ { oo, XX, SS, SS, SS, XX, XX, XX, oo, oo, SS, SS, oo, SS, SS, SS, oo, oo, XX, cc, XX,  oo, oo, oo, oo, oo, SS, }, // CM combining mark
    /*WJ*/ { SS, XX, SS, SS, SS, XX, XX, XX, SS, SS, SS, SS, SS, SS, SS, SS, SS, SS, XX, cc, XX,  SS, SS, SS, SS, SS, SS, }, // WJ word joiner
                                                                                                                        
    /*H2*/ { oo, XX, SS, SS, SS, XX, XX, XX, oo, SS, oo, oo, oo, SS, SS, SS, oo, oo, XX, cc, XX,  oo, oo, oo, SS, SS, oo, }, // Hangul 2 Jamo syllable
    /*H3*/ { oo, XX, SS, SS, SS, XX, XX, XX, oo, SS, oo, oo, oo, SS, SS, SS, oo, oo, XX, cc, XX,  oo, oo, oo, oo, SS, oo, }, // Hangul 3 Jamo syllable
    /*JL*/ { oo, XX, SS, SS, SS, XX, XX, XX, oo, SS, oo, oo, oo, SS, SS, SS, oo, oo, XX, cc, XX,  SS, SS, SS, SS, oo, oo, }, // Jamo Leading Consonant
    /*JV*/ { oo, XX, SS, SS, SS, XX, XX, XX, oo, SS, oo, oo, oo, SS, SS, SS, oo, oo, XX, cc, XX,  oo, oo, oo, SS, SS, oo, }, // Jamo Vowel
    /*JT*/ { oo, XX, SS, SS, SS, XX, XX, XX, oo, SS, oo, oo, oo, SS, SS, SS, oo, oo, XX, cc, XX,  oo, oo, oo, oo, SS, oo, }, // Jamo Trailing Consonant 
};

#undef oo
#undef SS
#undef cc
#undef CC
#undef XX

uint32_t LineBreakIterator::GetPrevLineBreak(int lineBreakType)
{
    // Currently we do the not-highly-efficient technique of starting
    // at the front and iterating forwards, as opposed to the technique
    // of iterating backwards. The latter would require logic similar to
    // but not identical to iterating fowards.
    const uint32_t nOriginalPosition = mIterator.GetPosition();

    uint32_t nCurrentPosition = 0;
    mIterator.SetPosition(0);

    while(!mIterator.AtEnd())
    {
        const uint32_t nNewPosition = GetNextLineBreak(lineBreakType);

        if(nNewPosition >= nOriginalPosition)
        {
            mIterator.SetPosition(nCurrentPosition);
            break;
        }

        nCurrentPosition = nNewPosition;
    }

    return mIterator.GetPosition();
}

///////////////////////////////////////////////////////////////////////////////
// GetLineBreakCategoryFiltered
//
// This is a filtered version of GetLineBreakCategory which modifes some of 
// the results for our LineBreakIterator's purposes.
//
static LineBreakCategory GetLineBreakCategoryFiltered(Char c)
{

    LineBreakCategory lbc = GetLineBreakCategory(c);

    switch(lbc)
    {
        case kLBCContingentBreak:
        case kLBCSurrogate:
        case kLBCAmbiguous:
        case kLBCUnknown:
            return kLBCAlphabetic;

        case kLBCParagraphSeparator:
        case kLBCNextLine:
            return kLBCMandatoryBreak;

        default:
            break;
    }

    return lbc;
}

///////////////////////////////////////////////////////////////////////////////
// GetNextSoutheastAsianLineBreak
//
// This function returns kLineBreakTypeNone or kLineBreakTypePossible, 
// based on a lookup for Thai (or similar) line breaks. If this function returns 
// kLineBreakTypePossible, cCurrent is set to the last char before the break,
// cNext is set to the first char after the break, lbcCurrent and lbcBase 
// equal to the line break category of cCurrent, lbcNext equal to the line 
// break category of cNext.
//
LineBreakType LineBreakIterator::GetNextSoutheastAsianLineBreak(Char& cCurrent, Char& cNext, LineBreakCategory& lbcBase, 
                                                                LineBreakCategory& lbcCurrent, LineBreakCategory& lbcNext)
{
    #if EATEXT_UNISCRIBE_ENABLED
        TextRunIterator triTemp(mIterator);
        const int       kTextCapacity = 512;
        WCHAR           text[kTextCapacity];
        int             textCount = 0;
        const int       kScriptItemCapacity = 32;
        SCRIPT_ITEM*    pScriptItemArray;
        SCRIPT_ITEM     scriptItemArrayLocal[kScriptItemCapacity];
        SCRIPT_ITEM*    pScriptItemArrayAllocated = NULL;
        int             scriptItemCount = 0;
        HRESULT         hr;
        LineBreakType   lbtResult = kLineBreakTypeNone;

        #ifdef EA_DEBUG
            memset(text, 0, sizeof(text));
            memset(scriptItemArrayLocal, 0, sizeof(scriptItemArrayLocal));
        #endif

        // Copy our iterated text into text/textCount.
        text[textCount++] = cCurrent;
        while(!triTemp.AtEnd() && (textCount < kTextCapacity))
            text[textCount++] = *triTemp++;

        // Check gBreakDictionaryAdditionList for additional dictionary items.
        // This is a linear check. If it turns out that we end up having more 
        // than about 50 dictionary entries, we may need to use a different 
        // data structure and search method.
        if(gpBreakDictionaryAdditionList)
        {
            for(StringList::const_iterator it = gpBreakDictionaryAdditionList->begin(), itEnd = gpBreakDictionaryAdditionList->end(); it != itEnd; ++it)
            {
                const String& sWord = *it;
                const Char*   pW    = sWord.data();
                const Char*   pT    = reinterpret_cast<EA::Text::Char *>(text);

                while(*pW && (*pW == *pT))
                {
                    ++pW;
                    ++pT;
                }

                if(*pW == 0) // If there is a match... return the entire word.
                {
                    for(eastl_size_t i = 1, iEnd = sWord.size(); i != iEnd; ++i, ++mIterator)
                        cCurrent = *mIterator;

                    cNext      = *mIterator;
                    lbcCurrent = GetLineBreakCategoryFiltered(cCurrent);
                    lbcNext    = GetLineBreakCategoryFiltered(cNext);

                    return kLineBreakTypePossible;
                }
            }
        }

        // First try to use our local buffer. Usually this will be enough.
        pScriptItemArray = scriptItemArrayLocal;
        hr = ScriptItemize(text, textCount, kScriptItemCapacity - 1, NULL, NULL, pScriptItemArray, &scriptItemCount);

        if(FAILED(hr) && (hr == E_OUTOFMEMORY))
        {
            // Try again with a larger amount. There is a minor weakness here in that a
            // long string can result in this GetNextSoutheastAsianLineBreak function being
            // called repeatedly as break positions are found and result in a number of 
            // Alloc/Free pairs for each call. It would be better to have a growable buffer
            // which sticks around until library shutdown. 
            const size_t kAllocationSize = sizeof(SCRIPT_ITEM) * (kTextCapacity + 1);
            pScriptItemArray = pScriptItemArrayAllocated = (SCRIPT_ITEM*)EA::Text::GetAllocator()->Alloc(kAllocationSize, EATEXT_ALLOC_PREFIX, 0);

            if(pScriptItemArray)
            {
                #ifdef EA_DEBUG
                    memset(pScriptItemArray, 0, kAllocationSize);
                #endif
                hr = ScriptItemize(text, textCount, kTextCapacity, NULL, NULL, pScriptItemArray, &scriptItemCount);
            }
        }

        if(SUCCEEDED(hr))
        {
            // To do: Write a loop here which continues until it finds the next break.
            // This is better than using just the first itemization because it may turn 
            // out that there's a break right after the Thai code but which is somehow 
            // in a separate itemization. We don't do this now because this code is new
            // as of this writing and we'll see how things go in practice before worrying
            // about this. 
            SCRIPT_LOGATTR scriptLogAttrArray[kTextCapacity];
          //const int      nItemLength = (scriptItemCount > 1) ? pScriptItemArray[1].iCharPos : textCount;  // Disabled because it has the problem of stopping at the end of the current script, whereas the Thai might be followed by Western punctuation (for example) that it cannot break before.
            const int      nItemLength = textCount;

            memset(scriptLogAttrArray, 0, sizeof(scriptLogAttrArray));

            hr = ScriptBreak(text, nItemLength, &pScriptItemArray[0].a, scriptLogAttrArray);

            if(SUCCEEDED(hr))
            {
                const SCRIPT_LOGATTR* pLogAttr    = scriptLogAttrArray + 1;
                const SCRIPT_LOGATTR* pLogAttrEnd = scriptLogAttrArray + nItemLength;

                for(; pLogAttr < pLogAttrEnd; ++pLogAttr)
                {
                    if(pLogAttr->fSoftBreak && pLogAttr->fCharStop)
                    {
                        lbtResult = kLineBreakTypePossible;
                        break;
                    }

                    cCurrent   = cNext;
                    cNext      = *++mIterator; // Note that cNext might possibly be kCharInvalid, in the case that mIterator hit the end.
                    lbcBase    = lbcNext;
                    lbcCurrent = lbcNext;
                    lbcNext    = GetLineBreakCategoryFiltered(cNext);
                }
            }
        }

        if(pScriptItemArrayAllocated)
            EA::Text::GetAllocator()->Free(pScriptItemArrayAllocated);

        return lbtResult;
    #else
        (void)cCurrent;
        (void)cNext;
        (void)lbcBase;
        (void)lbcCurrent;
        (void)lbcNext;

        return kLineBreakTypeNone;
    #endif
}

uint32_t LineBreakIterator::GetNextLineBreak(int lineBreakType)
{
    // We implement Unicode Standard Annex #14 (a.k.a. Unicode TR14)

    if(!mIterator.AtEnd())
    {
        Char cCurrent = *mIterator;
        ++mIterator;
        Char cNext    = *mIterator; // Note that cNext might possibly be kCharInvalid, in the case that mIterator hit the end.

        LineBreakCategory lbcBase    = GetLineBreakCategoryFiltered(cCurrent);
        LineBreakCategory lbcCurrent = lbcBase;
        LineBreakCategory lbcNext;

        bool bLoopEndedDueToLoopBreak = false; // True if a 'break' statement ended the loop instead of the loop condition being false.

        if(lbcBase != kLBCLineFeed)
        {
            // If we're starting with space, we don't 
            if(lbcBase == kLBCSpace)
                lbcBase = kLBCAlphabetic;

            lbcNext = GetLineBreakCategoryFiltered(cNext);

            if(mbUseWesternBreaksWithKorean)
            {
                // Korean text sometimes works like other Asian scripts and can break lines between ideographs,
                // but other times it acts like Western script and breaks only between sentences (e.g. between spaces).
                // The Unicode Standard says that the former is used for justified alignment while the latter is used
                // for ragged (i.e. left, right, center alignment). 
                EA_COMPILETIME_ASSERT((kLBCHangulJamo2 + 4) == kLBCHangulJamoTrailing);
                if((lbcBase >= kLBCHangulJamo2) && (lbcBase <= kLBCHangulJamoTrailing))
                    lbcBase = lbcCurrent = kLBCAlphabetic;
                if((lbcNext >= kLBCHangulJamo2) && (lbcNext <= kLBCHangulJamoTrailing))
                    lbcNext = kLBCAlphabetic;
            }

            while(!mIterator.AtEnd() && 
                  (lbcBase != kLBCMandatoryBreak) && 
                  ((lbcBase != kLBCCarriageReturn) || (lbcNext == kLBCLineFeed)))
            {
                bLoopEndedDueToLoopBreak = true;

                // Handle rule #4 (spaces) outside of the table lookup.
                if(lbcNext == kLBCSpace)
                    goto ContinueWithoutBaseUpdate;

                // Implement rules #3a - #3c.
                if((lbcNext == kLBCMandatoryBreak) || (lbcNext == kLBCLineFeed))
                {
                    lbcBase = kLBCMandatoryBreak;
                    goto ContinueWithoutBaseUpdate;
                }

                // Implement rules #3a - #3c.
                if(lbcNext == kLBCCarriageReturn)
                {
                    lbcBase = kLBCCarriageReturn;
                    goto ContinueWithoutBaseUpdate;
                }

                // To do: Handle hyphenation break opportunities here.
                // if(lineBreakType & kLineBreakTypeHyphen)
                // {
                //     // We need to step back and get the current word with a 
                //     // WordBreakIterator and do a hyphenation dictionary lookup.
                //     // If there is a hyphenation opportunity and it is here,
                //     // then break out with kLineBreakTypeHyphen here.
                // }

                // Handle rule-less scripts.
                if((lbcBase == kLBCSoutheastAsian) || (lbcNext == kLBCSoutheastAsian)) // If we are dealing with a script that has rule-less breaks (such as Thai, Lao, Myanmar, Khmer)...
                {
                    #if defined(EATEXT_THAI_SCRIPT_SUPPORTED) && EATEXT_THAI_SCRIPT_SUPPORTED
                        // The code here is a little weird. We have a separate routine to do Thai (and other Southeast Asian) breaking and we 
                        // call it while in the middle of our loop. But our state needs to be consistent, so we try to maintain the state 
                        // appropriately during the call to our separate routine. 
                        if(lineBreakType & kLineBreakTypePossible)
                        {
                            if(lbcBase == kLBCSoutheastAsian)
                            {
                                // At this point, we are in the middle or end of a Thai word. Call our Thai word break function.
                                const LineBreakType lbt = GetNextSoutheastAsianLineBreak(cCurrent, cNext, lbcBase, lbcCurrent, lbcNext);
    
                                if(lbt == kLineBreakTypeNone)
                                    mLineBreakType = mIterator.AtEnd() ? kLineBreakTypeMandatory : kLineBreakTypePossible;
                                else
                                    mLineBreakType = lbt;
                                break; // We can't tell from here what rule the GetNextSoutheastAsianLineBreak function applied, but the break usually occurred because the beginning of a new Thai word was found. 
                            }
                            // Else lbcBase is non-Thai or is a special Thai char and lbcNext refers to Thai. In this case we 
                            // fall through and let the regular logic handle this case.
                        }
                        else
                        {
                            if(lineBreakType & kLineBreakTypeEmergency)
                                goto ContinueWithEmergencyCheck;    // This isn't exactly right. We need to use this goto only if we are on a breakable character boundary.
                            else
                                goto ContinueWithoutBaseUpdate;
                        }
                    #else
                        if(lbcBase == kLBCSoutheastAsian)
                            lbcBase = kLBCAlphabetic;
                        if(lbcNext == kLBCSoutheastAsian)
                            lbcNext = kLBCAlphabetic;

                        if(lineBreakType & kLineBreakTypeEmergency)
                            goto ContinueWithEmergencyCheck;    // This isn't exactly right. We need to use this goto only if we are on a breakable character boundary.
                        else
                            goto ContinueWithoutBaseUpdate;
                    #endif
                }

                {
                    // We will be using the pairing table from here on, and so we want to
                    // make sure cCurrent and cNext come from within that table's bounds.
                    EA_ASSERT((lbcBase < kLBCSoutheastAsian) && (lbcNext <= kLBCSoutheastAsian));

                    const BreakAction ba = (BreakAction)kBreakTable[lbcBase][lbcNext];

                    if(ba == kBAIndirect)
                    {
                        if((lineBreakType & kLineBreakTypePossible) && (lbcCurrent == kLBCSpace)) // If the context is (A SP * B) ...
                        {
                            mLineBreakType = kLineBreakTypePossible;
                            break; // Rule #12. Break after spaces.
                        }
                    }
                    else if((ba == kBADirect) || (ba == kBAHangulSpace))
                    {
                        if(lineBreakType & kLineBreakTypePossible)
                        {
                            mLineBreakType = kLineBreakTypePossible;
                            break;
                        }
                    }
                    else if(ba == kBACombiningProhibited) // This is the case (OP SP* CM)
                    {
                        // We are dealing with rule #7b here.
                        if(lbcCurrent != kLBCSpace)
                            goto ContinueWithoutBaseUpdate;
                    }
                    else if(ba == kBACombiningIndirect) // If dealing with a combining mark break...
                    {
                        // We never break before a combining mark, unless it is a space.
                        if(lbcCurrent == kLBCSpace)
                        {
                            if(lineBreakType & kLineBreakTypePossible)
                            {
                                mLineBreakType = kLineBreakTypePossible;
                                break; // Rule #12. Break after spaces.
                            }
                        }
                        else
                            goto ContinueWithoutBaseUpdate;
                    }
                    else if(ba == kBAExplicit)
                    {
                        // If (ba == kBAExplicit), then regardless  of the user's input 'lineBreakType' value, 
                        // we break here. Note also that if lineBreakType is kLineBreakTypeEmergency then we 
                        // will always be breaking here for that break type.
                        mLineBreakType = kLineBreakTypeMandatory;
                        break;
                    }
                }

                ContinueWithEmergencyCheck:
                // Handle emergency break opportunities here.
                // In emergency breaking, we simply break on every grapheme cluster. 
                // This is the same thing as if the user simply used the CharacterBreakIterator.
                if(lineBreakType & kLineBreakTypeEmergency)
                {
                    mLineBreakType = kLineBreakTypeEmergency;
                    break;
                }

                // At this point, we will be moving onto the next character (without a break) and 
                // falling through to the next iteration.
                lbcBase = lbcNext;

                ContinueWithoutBaseUpdate:
                cCurrent = cNext;
                ++mIterator;
                cNext    = *mIterator; // Note that cNext might possibly be kCharInvalid, in the case that mIterator hit the end.

                lbcCurrent = lbcNext;
                lbcNext    = GetLineBreakCategoryFiltered(cNext);

                if(mbUseWesternBreaksWithKorean)
                {
                    if((lbcNext >= kLBCHangulJamo2) && (lbcNext <= kLBCHangulJamoTrailing))
                        lbcNext = kLBCAlphabetic;
                }

                bLoopEndedDueToLoopBreak = false;
            }
        }

        // If we exited the loop above due to the loop condition, 
        // then we call it a mandatory break;
        if(!bLoopEndedDueToLoopBreak)
            mLineBreakType = kLineBreakTypeMandatory;
    }

    return mIterator.GetPosition();
}

} // namespace Text

} // namespace EA

///////////////////////////////////////////////////////////////////////////////
// EATextCache.cpp
//
// By Paul Pedriana - 2004
//
///////////////////////////////////////////////////////////////////////////////

#include <EAText/EATextCache.h>
#include <EAText/EATextFont.h>
#include <EAStdC/EAString.h>
using namespace EA::StdC;
#include <EAText/internal/EATextSquish.h>
#include <coreallocator/icoreallocatormacros.h>
#include <stdio.h>
#include EA_ASSERT_HEADER

namespace EA
{

namespace Text
{

///////////////////////////////////////////////////////////////////////////////
// TextureInfo
///////////////////////////////////////////////////////////////////////////////

TextureInfo::TextureInfo() : 
  //mLockInformation[]
    mpSource(NULL),
    mpStream(NULL),
    mPixelData(EA::Allocator::EASTLICoreAllocator(EASTL_NAME(EATEXT_ALLOC_PREFIX "TextureInfo/mPixelData"))), // Initialize with no particular allocator. We'll set it when we first use mPixelData.
    mTexture(0),
    mpData(NULL),
    mnStride(0),
    mfSizeInverse(0),
    mFormat(0),
    mnSize(0),
    mnGeneration(0),
  //mnColumnHeights[]
    mnOpenAreaX(0),
    mnOpenAreaY(0),
    mnOpenAreaLineH(0),
    mnColumnCount(0),
  //mnColumnWidths[kTextureColumnCountMax];
    mbWritable(true),
    mRefCount(0),
    mpCoreAllocator(NULL)
{
    memset(mLockInformation, 0, sizeof(mLockInformation));
    memset(mnColumnHeights, 0, sizeof(mnColumnHeights));
    memset(mnColumnWidths, 0, sizeof(mnColumnWidths));
}

TextureInfo::~TextureInfo()
{
}

int TextureInfo::AddRef()
{
    EA_ASSERT(mRefCount < 50000); // Sanity check.
    return ++mRefCount;
}

int TextureInfo::Release()
{
    #if EATEXT_THREAD_SAFETY_ENABLED
        int32_t rc = mRefCount.Decrement();
        if(rc)
            return rc;
        mRefCount.SetValue(1); // Prevent double destroy if AddRef/Release is called while in destructor. This can happen if the destructor does things like debug traces.
    #else
        if(mRefCount > 1)
            return --mRefCount;
    #endif

    if(mpCoreAllocator)
        CORE_DELETE(mpCoreAllocator, this);

    return 0;
}

///////////////////////////////////////////////////////////////////////////////
// GlyphCache
///////////////////////////////////////////////////////////////////////////////

    #ifdef EA_DEBUG
    #endif

GlyphCache::GlyphCache(Allocator::ICoreAllocator* pCoreAllocator)
  : mpCoreAllocator(pCoreAllocator ? pCoreAllocator : EA::Text::GetAllocator()),
	mGlyphTextureMap(EA::Allocator::EASTLICoreAllocator(EATEXT_ALLOC_PREFIX "GlyphTextureMap", mpCoreAllocator)),
	mnTextureInfoCountMax(kTextureSlotCount),
	mnTextureSizeDefault(kTextureSizeDefault),
	mnTextureFormatDefault(kTextureFormatDXT3),
	mOptionColumnWidthScale(1.f),
	mnColumnCountDefault(0), 
	mbAutoTextureCreate(kTextureAutoCreateDefault),
	mbDoubleBuffer(false),
	mbAssertOnFailure(true),
	mnGlyphPadding(1),
	mRecursionCounter(0),
	mnInitCount(0)
{
	mbAutoTextureCreate = true;

	// For some textures, such as DXT, we may want to make sure 
	// the columns are on 4 pixel boundaries.
	mnColumnWidthsDefault[0] =  4;
	mnColumnWidthsDefault[1] =  8;
	mnColumnWidthsDefault[2] = 12;
	mnColumnWidthsDefault[3] = 12;
	mnColumnWidthsDefault[4] = 16;
	mnColumnWidthsDefault[5] = 16;
	mnColumnWidthsDefault[6] = 20;
	mnColumnWidthsDefault[7] = 20;
	mnColumnCountDefault     =  8;

	#ifdef EA_DEBUG
		mbDebugBitmapEnable      = false;
		mDebugBitmapCounter      = 0;
		mDebugBitmapDirectory[0] = 0;
	#endif
}

GlyphCache::GlyphCache(const GlyphCache& glyphCache)
{
    operator=(glyphCache);
}

GlyphCache::~GlyphCache()
{
    // Force a call to Shutdown, regardless of the init state.
    mnInitCount = 1; // Set to 1 so Shutdown unilaterally executes the shutdown code.
    Shutdown();      // It turns out that this Shutdown call can crash if there are outstanding textures, due to a virtual call to DestroyTexture. Solution: Call Shutdown manually before destructing this class.
}

GlyphCache& GlyphCache::operator=(const GlyphCache&)
{
    EA_FAIL(); // This is not yet supported.
    return *this;
}

///////////////////////////////////////////////////////////////////////////////
// SetAllocator
//
void GlyphCache::SetAllocator(Allocator::ICoreAllocator* pCoreAllocator)
{
    mpCoreAllocator = pCoreAllocator;
    mGlyphTextureMap.get_allocator().set_allocator(pCoreAllocator);
}

///////////////////////////////////////////////////////////////////////////////
// Init
//
void GlyphCache::SetOption(int32_t option, int32_t value)
{
    switch (option)
    {
        case kOptionDefaultSize:
            mnTextureSizeDefault = (uint32_t)value;
            return;

        case kOptionDefaultFormat:
            mnTextureFormatDefault = (uint32_t)value;
            return;

        case kOptionAutoTextureCreate:
            mbAutoTextureCreate = (value != 0);
            return;

        case kOptionDoubleBuffer:
            mbDoubleBuffer = (value != 0);
            return;

        case kOptionGlyphPadding:
            mnGlyphPadding = eastl::max_alt<int32_t>(0, value);
            return;

        case kOptionColumnCount:
            mnColumnCountDefault = (uint32_t)value;
            return;

        case kOptionColumnWidthScale:
            mOptionColumnWidthScale = (value / 65536.f); // Convert to 16:16 fixed point.
            return;

        case kOptionAssertOnFailure:
            mbAssertOnFailure = (value != 0);
            return;
    }

    if((option >= kOptionColumnValueBase) && (option < (kOptionColumnValueBase + kTextureColumnCountMax)))
        mnColumnWidthsDefault[option - kOptionColumnValueBase] = (uint32_t)value;
}

int32_t GlyphCache::GetOption(int32_t option) const
{
    switch (option)
    {
        case kOptionMaxTextureCount:
            return (int32_t)mnTextureInfoCountMax;

        case kOptionDefaultSize:
            return (int32_t)mnTextureSizeDefault;

        case kOptionDefaultFormat:
            return (int32_t)mnTextureFormatDefault ;

        case kOptionAutoTextureCreate:
            return (int32_t)(mbAutoTextureCreate  ? 1 : 0);

        case kOptionDoubleBuffer:
            return (int32_t)(mbDoubleBuffer  ? 1 : 0);

        case kOptionGlyphPadding:
            return (int32_t)mnGlyphPadding;

        case kOptionColumnCount:
            return (int32_t)mnColumnCountDefault;

        case kOptionColumnWidthScale:
            return (int32_t)(mOptionColumnWidthScale * 65536.f); // Convert from float to 16:16 fixed point.
    }

    if((option >= kOptionColumnValueBase) && (option < (kOptionColumnValueBase + kTextureColumnCountMax)))
        return (int32_t)mnColumnWidthsDefault[option - kOptionColumnValueBase];
    else 
        return 0;
}

int GlyphCache::Init(uint32_t nMaxTextureCount, uint32_t nInitialTextureCount)
{
    if(mnInitCount++ == 0) // Only pay attention to these parameters the first time this is called. If somebody tries to call this function again, ignore them.
    {
        mnTextureInfoCountMax = nMaxTextureCount;

        EA_ASSERT(nInitialTextureCount <= nMaxTextureCount);

        for(uint32_t i = 0; i < nInitialTextureCount; i++)
            AddTextureInfo(NULL, false, false);
    }

    return mnInitCount;
}

///////////////////////////////////////////////////////////////////////////////
// GetGlyphTextureInfo
//
bool GlyphCache::GetGlyphTextureInfo(Font* pFont, GlyphId glyphId, GlyphTextureInfo& glyphTextureInfo) const
{
    return GetGlyphTextureInfo(pFont, glyphId, 1.0f, 1.0f, glyphTextureInfo);
}

///////////////////////////////////////////////////////////////////////////////
// SetGlyphTextureInfo
//
bool GlyphCache::SetGlyphTextureInfo(Font* pFont, GlyphId glyphId, const GlyphTextureInfo& glyphTextureInfo)
{
    return SetGlyphTextureInfo(pFont, glyphId, 1.0f, 1.0f, glyphTextureInfo);
}

bool GlyphCache::SetGlyphTextureInfo(Font* pFont, GlyphId glyphId, float fScaleX, float fScaleY, const GlyphTextureInfo& glyphTextureInfo)
{
    const GlyphInfo glyphInfo(pFont, glyphId, fScaleX, fScaleY);

    mGlyphTextureMap[glyphInfo] = glyphTextureInfo; // This will auto-create the entry if not present.

    return true;
}

///////////////////////////////////////////////////////////////////////////////
// RemoveTextureInfo
//
void GlyphCache::RemoveTextureInfo(const Font* pFont)
{
    for(GlyphTextureMap::iterator it = mGlyphTextureMap.begin(); it != mGlyphTextureMap.end(); )
    {
        const GlyphInfo& glyphInfo = it->first;

        if(glyphInfo.mpFont == pFont)
            it = mGlyphTextureMap.erase(it);
        else
            ++it;
    }
}

///////////////////////////////////////////////////////////////////////////////
// ValidateGlyphTextureMap
//
#ifdef EA_DEBUG
    template <typename T>
    inline bool EATextCache_IsPowerOf2(T x){
        return (x & (x - 1)) == 0;
    }

    bool GlyphCache::ValidateGlyphTextureMap() const
    {
        // Test all glyphs by calling this function recursively.
        // This is an O(n^2) algorithm and is going to be pretty slow.
        for(GlyphTextureMap::const_iterator it = mGlyphTextureMap.begin(), itEnd = mGlyphTextureMap.end(); it != itEnd; ++it)
        {
            const GlyphTextureMap::value_type& value = *it;

            EA_ASSERT(value.first.mGlyphId != kGlyphIdInvalid);
            if(value.first.mGlyphId == kGlyphIdInvalid)
                return false;

            if(!ValidateGlyphInfo(value.first))
                return false;
        }

        return true;
    }

    bool GlyphCache::ValidateGlyphInfo(const GlyphInfo& glyphInfo) const
    {
        // Verify that the glyph's GlyphInfo and associated GlyphTextureInfo are sane.
        bool            bResult(true);

        GlyphTextureMap::const_iterator itGlyph = mGlyphTextureMap.find(glyphInfo);
        EA_ASSERT(itGlyph != mGlyphTextureMap.end());
        if(itGlyph == mGlyphTextureMap.end())
            return false;

        GlyphMetrics glyphMetrics;
        bResult = glyphInfo.mpFont && glyphInfo.mpFont->GetGlyphMetrics(glyphInfo.mGlyphId, glyphMetrics);
        EA_ASSERT_MESSAGE(bResult, "ValidateGlyphTextureMap: Glyph doesn't belong to Font.");
        if(!bResult)
            return false;

        const GlyphTextureInfo& gTI = itGlyph->second;
        bResult = gTI.mpTextureInfo && EATextCache_IsPowerOf2(gTI.mpTextureInfo->mnSize);
        EA_ASSERT_MESSAGE(bResult, "ValidateGlyphTextureMap: Invalid TextureInfo");
        if(!bResult)
            return false;

        bResult = (gTI.mX1 <  gTI.mpTextureInfo->mnSize) &&
                  (gTI.mY1 <  gTI.mpTextureInfo->mnSize) &&
                  (gTI.mX2 <= gTI.mpTextureInfo->mnSize) &&
                  (gTI.mY2 <= gTI.mpTextureInfo->mnSize) &&
                  (gTI.mX1 <= gTI.mX2) &&
                  (gTI.mY1 <= gTI.mY2);
        EA_ASSERT_MESSAGE(bResult, "ValidateGlyphTextureMap: Invalid TextureInfo");
        if(!bResult)
            return false;

        // Go through all other glyphs and verify that they don't overlap the given glyph.
        // There was a bug related to this and so this test checks for that.
        for(GlyphTextureMap::const_iterator it = mGlyphTextureMap.begin(), itEnd = mGlyphTextureMap.end(); it != itEnd; ++it)
        {
            const GlyphTextureMap::value_type& value  = *it;
            const GlyphInfo&                   gI2    = value.first;
            const GlyphTextureInfo&            gTI2   = value.second;

            if(!(gI2 == glyphInfo)) // If the currently iterated glyph is different from the input glyphId...
            {
                EA_ASSERT_MESSAGE(gTI2.mpTextureInfo, "ValidateGlyphTextureMap: Bad texture info.");
                if(!gTI2.mpTextureInfo)
                    return false;

                if(gTI2.mpTextureInfo->mTexture == gTI.mpTextureInfo->mTexture) // If these two glyphs are on the same texture...
                {
                    bResult = (gTI.mX2 <= gTI2.mX1) || (gTI.mX1 >= gTI2.mX2) ||
                              (gTI.mY2 <= gTI2.mY1) || (gTI.mY1 >= gTI2.mY2);

                    EA_ASSERT_MESSAGE(bResult, "ValidateGlyphTextureMap: Overlapping glyph.");
                    if(!bResult)
                        return false;
                }
            }
        }

        return true;
    }
#endif // EA_DEBUG

///////////////////////////////////////////////////////////////////////////////
// AddGlyphTexture
//
bool GlyphCache::AddGlyphTexture(Font* pFont, GlyphId glyphId, const void* pSourceData, uint32_t nSourceSizeX, uint32_t nSourceSizeY, 
                                  uint32_t nSourceStride, uint32_t nSourceFormat, EA::Text::GlyphTextureInfo& glyphTextureInfo)
{
    return AddGlyphTexture(pFont, glyphId, 1.0f, 1.0f, pSourceData, nSourceSizeX, nSourceSizeY, nSourceStride, nSourceFormat, glyphTextureInfo);
}

bool GlyphCache::AddGlyphTexture(Font* pFont, GlyphId glyphId, float fScaleX, float fScaleY, const void* pSourceData, uint32_t nSourceSizeX,
                                 uint32_t nSourceSizeY, uint32_t nSourceStride, uint32_t nSourceFormat, EA::Text::GlyphTextureInfo& glyphTextureInfo)
{
    #if EATEXT_THREAD_SAFETY_ENABLED
        EA::Thread::AutoFutex autoMutex(mMutex);
    #endif

    EA_ASSERT_MESSAGE(mGlyphTextureMap.find(GlyphInfo(pFont, glyphId, fScaleX, fScaleY)) == mGlyphTextureMap.end(), "GlyphCache: Glyph already present.");

    uint32_t xPosition, yPosition;

    TextureInfo* pTextureInfo = AllocateTextureArea(nSourceSizeX, nSourceSizeY, xPosition, yPosition);

    if(pTextureInfo)
    {
        // If the texture isn't already locked, lock it now. The user will still have to manually  
        // unlock it with a call to EndUpdate sometime after this function has returned.
        if(!pTextureInfo->mpData)
        {
            if(!BeginUpdate(pTextureInfo))
            {
                // Note that the texture area allocated above is lost. It cannot   
                // be made available again until the entire texture is cleared.
                EA_ASSERT_MESSAGE(!pTextureInfo, "GlyphCache: Unable to lock texture.");
                pTextureInfo = NULL;
            }
        }

        const bool bResult = WriteTextureArea(pTextureInfo, xPosition, yPosition,
                                               pSourceData, nSourceSizeX, nSourceSizeY, 
                                               nSourceStride, nSourceFormat);
        EA_ASSERT(bResult);
        if(bResult)
        {
            // This operation will create the GlyphTextureInfo entry if not already present.
            // If it's already present, then this will overwrite the existing entry.
            GlyphTextureInfo& gti = mGlyphTextureMap[GlyphInfo(pFont, glyphId, fScaleX, fScaleY)];

            gti.mpTextureInfo = pTextureInfo;
            const float fSizeInverse = pTextureInfo->mfSizeInverse;
            gti.mX1           = xPosition * fSizeInverse;
            gti.mY1           = yPosition * fSizeInverse;
            gti.mX2           = (xPosition + nSourceSizeX) * fSizeInverse;
            gti.mY2           = (yPosition + nSourceSizeY) * fSizeInverse;

            glyphTextureInfo = gti;

            #if defined(EA_DEBUG) && defined(AUTHOR_PPEDRIANA)
                ValidateGlyphTextureMap(pFont, glyphId);
            #endif

            return true;
        }
    }

    return false;
}

            #if defined(EA_DEBUG) && defined(AUTHOR_PPEDRIANA)
            #endif

///////////////////////////////////////////////////////////////////////////////
// GetTextureInfo
//
TextureInfo* GlyphCache::GetTextureInfo(uint32_t nTextureIndex)
{
    if(nTextureIndex < (uint32_t)mTextureInfoArray.size())
        return mTextureInfoArray[(eastl_size_t)nTextureIndex];

    return NULL;
}

///////////////////////////////////////////////////////////////////////////////
// GetTextureInfoCount
//
uint32_t GlyphCache::GetTextureInfoCount() const
{
    return (uint32_t)mTextureInfoArray.size();
}

///////////////////////////////////////////////////////////////////////////////
// TryAllocateTextureArea
//
// Tries to allocate space from a specific texture.
//
// The texture is divided into a number of predefined vertical bins (columns).
// Also, there is an open area on the right side of the texture which handles
// overflow from the columns on the left side. The left-most columns are 
// narrow and handle thin glyphs such as the ones shown below. As we move
// rightward, successive columns are wider. Glyphs are added to each column
// until the column runs out of space, at which point the glyph is tried in 
// the next column, and so on.
//
// Each column is on a four pixel x boundary. And each character vertically
// within a column begins on a four pixel y boundary. There is at least one
// blank pixel between each glyph. This is done because some texture sampling
// will read outside of the glyph, and we don't want to read pixels from 
// other glyphs.
// 
// ------------------------------------------------------------------
// | i  |   b   |   W   |       | D3TPZ+?M                          |
// | l  |   c   |   X   |       |                                   |
// | .  |   e   |   Q   |       |                                   |
// | :  |   d   |   H   |       |                                   |
// | ;  |   r   |       |       |           (open area)             |
// | ,  |       |       |       |                                   |
// |    |       |       |       |                                   |
// |    |       |       |       |                                   |
// |    |       |       |       |                                   |
// |    |       |       |       |                                   |
// |    |       |       |       |                                   |
// |    |       |       |       |                                   |
// |    |       |       |       |                                   |
// |    |       |       |       |                                   |
// |    |       |       |       |                                   |
// |    |       |       |       |                                   |
// |    |       |       |       |                                   |
// |    |       |       |       |                                   |
// |    |       |       |       |                                   |
// |    |       |       |       |                                   |
// |    |       |       |       |                                   |
// |    |       |       |       |                                   |
// |    |       |       |       |                                   |
// ------------------------------------------------------------------
//
TextureInfo* GlyphCache::AllocateTextureArea(uint32_t xSize, uint32_t ySize, uint32_t& xPosition, uint32_t& yPosition)
{
    EA::Thread::AutoFutex autoMutex(mMutex);

    TextureInfoArray::size_type i, iEnd;
    TextureInfo* pTextureInfo = NULL;

    // Try allocating from space in existing textures.
    for(i = 0, iEnd = mTextureInfoArray.size(); i < iEnd; i++)
    {
        TextureInfo* const pTITemp = mTextureInfoArray[i];

        if(pTITemp->mbWritable)
        {
            if(TryAllocateTextureArea(xSize, ySize, *pTITemp, xPosition, yPosition))
            {
                pTextureInfo = pTITemp;
                break;
            }
        }
    }

    if(!pTextureInfo)
    {
        // At this point, no texture could be cleared or could serve the request. We possibly try to create a new texture.
        if(mbAutoTextureCreate && (mTextureInfoArray.size() < mnTextureInfoCountMax) && (mRecursionCounter == 0))
        {
            if(AddTextureInfo(NULL, false, false))
            {
                // Here we call ourself recursively. We use the recursion counter to make 
                // sure we don't get into an infinite loop of failure and texture allocation.
                mRecursionCounter++;
                pTextureInfo = AllocateTextureArea(xSize, ySize, xPosition, yPosition);
                mRecursionCounter--;
            }
        }
    }

    return pTextureInfo;
}

bool GlyphCache::TryAllocateTextureArea(uint32_t xSize, uint32_t ySize, TextureInfo& ti, uint32_t& xPosition, uint32_t& yPosition)
{
    // If we have very large glyphs then we have a problem. In reality, if the user is 
    // trying to draw very large glyphs then we really ought to be using very large 
    // textures or the user might want to use polygon glyphs instead.
    EA_ASSERT((xSize < ti.mnSize) && (ySize < ti.mnSize));

    uint32_t x = 0;

    // First try the columns on the left side of the texture.
    for(uint32_t j = 0; j < ti.mnColumnCount; j++)
    {
        EA_ASSERT((x % 4) == 0); // Assert that each column begins on a 4 pixel boundary.

        if((xSize < ti.mnColumnWidths[j]) && (ySize < (ti.mnSize - (uint32_t)ti.mnColumnHeights[j])))
        {
            xPosition = x;
            yPosition = ti.mnColumnHeights[j];

            ti.mnColumnHeights[j] = (ti.mnColumnHeights[j] + ySize + mnGlyphPadding);
            if(ti.mnColumnHeights[j] % 4)
                ti.mnColumnHeights[j] = (ti.mnColumnHeights[j] + 3) & ~3; // The +3 & ~3 is to bump to 4 pixel increment.

            EA_ASSERT(ti.mnColumnHeights[j] <= ti.mnSize);
            EA_ASSERT((ti.mnColumnHeights[j] % 4) == 0);
            EA_ASSERT(((xPosition % 4) == 0) && ((yPosition % 4) == 0));
            EA_ASSERT(((xPosition + xSize) <= ti.mnSize) && ((yPosition + ySize) <= ti.mnSize));
            return true;
        }  

        x += ti.mnColumnWidths[j];
    }

    // At this point none of the above columns had space. 
    // So we try to use the open space on the right side of the texture.
    EA_ASSERT((xSize <= ti.mnSize) && (ySize <= ti.mnSize)); // Assert that this glyph could ever fit into the space of the texture. 

    if((x < ti.mnSize) && (xSize <= (ti.mnSize - x))) // If there is an open area to the right of these columns and if this glyph could possibly ever fit into it...
    {
        EA_ASSERT(ti.mnOpenAreaX >= x); // The current free spot should always be to the right of any columns.

        Retry:
        bool bGlyphFitsY = ((ti.mnOpenAreaY + ySize) <= ti.mnSize);

        if(bGlyphFitsY)
        {
            bool bGlyphFitsX = ((ti.mnOpenAreaX + xSize) <= ti.mnSize);

            if(bGlyphFitsX) // Much of the time this will be true.
            {
                xPosition = ti.mnOpenAreaX;
                yPosition = ti.mnOpenAreaY;

                ti.mnOpenAreaX = (ti.mnOpenAreaX + xSize + mnGlyphPadding); // The +3 & ~3 is to bump to 4 pixel increment.
                if(ti.mnOpenAreaX % 4)
                    ti.mnOpenAreaX = (ti.mnOpenAreaX + 3) & ~3; // The +3 & ~3 is to bump to 4 pixel increment.

                if(ti.mnOpenAreaLineH < ySize)
                    ti.mnOpenAreaLineH = ySize;

                EA_ASSERT(((ti.mnOpenAreaX % 4) == 0) && ((ti.mnOpenAreaY % 4) == 0));
                EA_ASSERT(((xPosition % 4) == 0) && ((yPosition % 4) == 0));
                EA_ASSERT(((xPosition + xSize) <= ti.mnSize) && ((yPosition + ySize) <= ti.mnSize));

                return true;
            }
            else
            {
                // Reset mnOpenAreaX to the left side of the open area. We know from above that the glyph will fit in the x direction.
                // Move mnOpenAreaY down by one line. The + mnGlyphPadding separates each line by at least mnGlyphPadding.
                // Reset mnOpenAreaLineH to zero; we will grow it anew as we add glyphs to this line.

                ti.mnOpenAreaX = x;  
           
                ti.mnOpenAreaY += ti.mnOpenAreaLineH + mnGlyphPadding;  
                if(ti.mnOpenAreaY % 4)
                    ti.mnOpenAreaY = (ti.mnOpenAreaY + 3) & ~3; // The +3 & ~3 is to bump to 4 pixel increment.

                ti.mnOpenAreaLineH = 0;

                goto Retry;                     
            }
        }
        else
        {
            // If the glyph doesn't fit in the y direction, then it has no chance of fitting
            // in the open space unless we clear the entire texture or try a different texture.
        }
    }

    // No more space.
    return false;
}

    #ifdef EA_DEBUG
    #endif

        #ifdef EA_DEBUG
        #endif

                            #if   defined(EA_SYSTEM_BIG_ENDIAN)
                            #else
                            #endif
                            #if   defined(EA_SYSTEM_BIG_ENDIAN)
                            #else
                            #endif
                        #if EATEXT_PS3_RGBA_COMPAT  // Treat ARGB as RGBA. This is for backward compatibility for before we had kTextureFormatRGBA 
                        #else
                        #endif
                        #if EATEXT_PS3_RGBA_COMPAT  // If RGBA instead of ARGB...
                        #else
                        #endif
                    #if EATEXT_PS3_RGBA_COMPAT  // If RGBA instead of ARGB...
                    #else
                    #endif

///////////////////////////////////////////////////////////////////////////////
// ClearTextureInternal
//
void GlyphCache::ClearTextureInternal(TextureInfo* pTextureInfo)
{
    bool bLocked = BeginUpdate(pTextureInfo); // If the return value is false, it's possible the texture was already locked, as we don't currently have support for re-entrant updates.

    if(IsUpdating(pTextureInfo)) // If BeginUpdate above returned true or if it returned false only because it was already locked...
        ClearTextureImage(pTextureInfo->mpData, pTextureInfo->mnSize, (uint32_t)pTextureInfo->mnStride, pTextureInfo->mFormat);

    if(bLocked) // If we need to match BeginUpdate with EndUpdate...
        EndUpdate(pTextureInfo);
}

///////////////////////////////////////////////////////////////////////////////
// GetGlyphTextureData
//
uint32_t GlyphCache::GetGlyphTextureData(void* /*pGlyphData*/, uint32_t /*nGlyphDataSize*/, bool /*bPortable*/)
{
    EA_FAIL_MESSAGE("GlyphCache::GetGlyphTextureData(): not implemented yet.");

    return 0;
}

///////////////////////////////////////////////////////////////////////////////
// SetGlyphTextureData
//
bool GlyphCache::SetGlyphTextureData(const void* /*pGlyphData*/, uint32_t /*nGlyphDataSize*/)
{
    EA_FAIL_MESSAGE("GlyphCache::SetGlyphTextureData(): not implemented yet.");

    return true;
}

#ifdef EA_DEBUG

    inline uint32_t Multiply(uint32_t a, uint32_t b)
    {
        uint32_t c = ((a * b) + 1);     // Multiply glyph opacity * brush opacity. +1 to deal with roundoff error.
        return ((c + (c >> 8)) >> 8);   // Divide by 255, fixed point. This is a trick shifting version of this.
    }

    void GlyphCache::EnableAutoTextureWrite(const char* pDirectory, bool bEnabled)
    {
        mbDebugBitmapEnable = bEnabled;
        strncpy(mDebugBitmapDirectory, pDirectory, sizeof(mDebugBitmapDirectory));
        mDebugBitmapDirectory[sizeof(mDebugBitmapDirectory) - 1] = 0;
    }

    bool GlyphCache::WritePPMFile(const char* pPath, uint32_t pixelFormat, const void* pData, uint32_t width, 
                                    uint32_t height, uint32_t strideBytes, bool bAlphaOnly, uint32_t backgroundColorRGB)
    {
        FILE* const fp = fopen(pPath, "w");

        if(fp)
        {
            const unsigned backgroundR = (backgroundColorRGB >> 16) & 0xff;
            const unsigned backgroundG = (backgroundColorRGB >>  8) & 0xff;
            const unsigned backgroundB = (backgroundColorRGB >>  0) & 0xff;

            fprintf(fp, "P3\n");
            fprintf(fp, "# %s\n", pPath);
            fprintf(fp, "%u %u\n", (unsigned)width, (unsigned)height);
            fprintf(fp, "%d\n", 255);

            for(uint32_t j = 0; j < height; j++)
            {
                for(uint32_t i = 0; i < width; i++)
                {
                    switch (pixelFormat)
                    {
                        case kTextureFormat1Bpp:
                        case kTextureFormatDXT3:
                            // We don't currently have a way to write these formats.
                            break;

                        case kTextureFormat8Bpp:
                        {
                            const uint8_t* pData8 = (const uint8_t*)pData;
                            const unsigned a      = *(pData8 + (j * strideBytes) + i);

                            fprintf(fp, "%03u %03u %03u \t", a, a, a);

                            break;
                        }

                        case kTextureFormatARGB:
                        case kTextureFormatRGBA:
                        {
                            // We print only alpha channel.
                            const uint32_t* pData32 = (const uint32_t*)pData;
                            const uint32_t  pix = *(pData32 + (j * (strideBytes/4)) + i);
                            unsigned        a, r, g, b;

                            if(pixelFormat == kTextureFormatARGB)
                            {
                                a = (unsigned)((pix >> 24) & 0xff);
                                r = (unsigned)((pix >> 16) & 0xff);
                                g = (unsigned)((pix >>  8) & 0xff);
                                b = (unsigned)((pix >>  0) & 0xff);
                            }
                            else if(pixelFormat == kTextureFormatABGR)
                            {
                                a = (unsigned)((pix >> 24) & 0xff);
                                b = (unsigned)((pix >> 16) & 0xff);
                                g = (unsigned)((pix >>  8) & 0xff);
                                r = (unsigned)((pix >>  0) & 0xff);
                            }
                            else
                            {
                                r = (unsigned)((pix >> 24) & 0xff);
                                g = (unsigned)((pix >> 16) & 0xff);
                                b = (unsigned)((pix >>  8) & 0xff);
                                a = (unsigned)((pix >>  0) & 0xff);
                            }

                            if(bAlphaOnly)
                               fprintf(fp, "%03u %03u %03u \t", a, a, a);
                            else
                            {
                                if(a != 255) // If the pixel has any transparency...
                                {
                                    r = Multiply(r, a);
                                    g = Multiply(g, a);
                                    b = Multiply(b, a);

                                    if(backgroundColorRGB != 0x00000000)
                                    {
                                        r += Multiply(backgroundR, 255 - a);
                                        g += Multiply(backgroundG, 255 - a);
                                        b += Multiply(backgroundB, 255 - a);
                                    }
                                }

                                fprintf(fp, "%03u %03u %03u \t", r, g, b);
                            }

                            break;
                        }
                    }
                }

                fprintf(fp, "\n");
            }

            fprintf(fp, "\n");
            fclose(fp);

            return true;
        }

        return false;
    }

#endif

///////////////////////////////////////////////////////////////////////////////
// GlyphCache_Memory
///////////////////////////////////////////////////////////////////////////////

GlyphCache_Memory::GlyphCache_Memory(TextureFormat textureFormat)
  : mTextureFormat(textureFormat)
{
}

///////////////////////////////////////////////////////////////////////////////
// CreateTexture
//
uintptr_t GlyphCache_Memory::CreateTexture(TextureInfo* pTextureInfo)
{
    // Create the texture. Note that pTextureInfo->mpSource points to a file path
    // (or some other kind of asset moniker) and the CreateTexture function should 
    // pay attention to that and load that texture instead of creating a new one 
    // from nothing. User-provided subclasses of GlyphCache can customize the behaviour.
    // As of this writing we haven't yet written support for loading from mpSource.
    // See the EATextRNA package's GlyphCache_RNA::CreateTexture function for an example. 

    const uint32_t bytesPerPixel = (((mTextureFormat == kTextureFormatARGB) || (mTextureFormat == kTextureFormatRGBA) || (mTextureFormat == kTextureFormatABGR)) ? 4 : 1);
    const uint32_t nTextureArea  = (pTextureInfo->mnSize * pTextureInfo->mnSize) * bytesPerPixel;

    uint8_t* const pMemory = (uint8_t*)mpCoreAllocator->Alloc(nTextureArea, EATEXT_ALLOC_PREFIX "Cache/Texture", 0);

    #if EATEXT_DEBUG
        memset(pMemory, 0, nTextureArea);
    #endif
 
    // We intentionally ignore pTextureInfo->mFormat, though if somebody 
    // needs it we can pay attention to it.
    pTextureInfo->mFormat  = mTextureFormat;
    pTextureInfo->mpData   = pMemory;
    pTextureInfo->mnStride = pTextureInfo->mnSize * bytesPerPixel;

    return (uintptr_t)pMemory;
}

bool GlyphCache_Memory::BeginUpdate(TextureInfo* /*pTextureInfo*/)
{
    // pTextureInfo->mpData and pTextureInfo->mnStride should be set already, as they never change.
    return true;
}

bool GlyphCache_Memory::EndUpdate(TextureInfo* /*pTextureInfo*/)
{
    return true;
}

} // namespace Text

} // namespace EA

///////////////////////////////////////////////////////////////////////////////
// EATextCollation.cpp
//
// By Paul Pedriana - 2004
//
///////////////////////////////////////////////////////////////////////////////

#include <EAText/EATextCollation.h>
#include <EAText/internal/EATextScriptHangul.h>
#include <EASTL/bonus/sort_extra.h>
#include <EASTL/fixed_string.h>
#include <EAStdC/EAString.h>
using namespace EA::StdC;
#include "internal/CollationData.inl"
#include EA_ASSERT_HEADER

///////////////////////////////////////////////////////////////////////////////
// EATEXT_OS_COLLATION_ENABLED
// 
// Defined as 0 or 1. 1 is default.
// If enabled then any OS-provided collation functionality is used instead of
// our collation functionality. The OS collation functionality is likely to 
// be more correct than ours, since such functionality is usually from a major
// OS like Windows or Unix. However, you might want to disable it if you want
// it to act the same across all platforms.
#ifndef EATEXT_OS_COLLATION_ENABLED
    #define EATEXT_OS_COLLATION_ENABLED 0
#endif

///////////////////////////////////////////////////////////////////////////////
// EATEXT_OS_COLLATION_AVAILABLE
// 
// Defined as 0 or 1. The value depends on whether the OS has its own collation
// functionality and if EATEXT_OS_COLLATION_ENABLED is enabled.
// This config option is not user-settable. It's informationational and is based
// off of other config options.
//
#if EATEXT_OS_COLLATION_ENABLED
#else
    #define EATEXT_OS_COLLATION_AVAILABLE 0
#endif

namespace EA
{

namespace Text
{

typedef eastl::fixed_string<Char, 128, true> FixedBufferString;

struct SortByCombiningClass // : public eastl::binary_function<Char, Char, bool>
{
    bool operator()(Char a, Char b) const {
        return (GetCombiningClass(a) < GetCombiningClass(b));
    }
};

/*
#include <EAIO/EAFileStream.h>
#include <EAIO/EAStreamAdapter.h>
#include <stdio.h>

static void GenerateCaseTableData()
{
    EA::IO::FileStream file(EA_CHAR16("C:\\temp\\UnicodeCase.txt"));
    file.Open();

    char buffer[512];
    EA::IO::size_type size;

    while((size = EA::IO::ReadLine(&file, buffer, 512)) < EA::IO::kSizeTypeDone) // While there there were more lines...
    {
        eastl::fixed_string<char, 512> s(buffer, size);
        eastl_size_t pos = 0;
        unsigned n;

        //const int kLowerCase = 12;
        const int kUpperCase = 13;
        //const int kTitleCase = 14;

        for(int j = 0; j < kUpperCase; j++)
        {
            pos = s.find(';', pos + 1);
            EA_ASSERT(pos < s.length());
        }

        int wasRead = sscanf(s.c_str() + pos + 1, "%X", &n);
        if(!wasRead)
            n = 0;
        s.sprintf("    0x%04x,\n", n);
        OutputDebugString(s.c_str());
    }

    file.Close();
}
*/

///////////////////////////////////////////////////////////////////////////////
// UpperCaseTable
//
const Char gUpperCaseTable[0x0590] = 
{
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0041,
    0x0042,
    0x0043,
    0x0044,
    0x0045,
    0x0046,
    0x0047,
    0x0048,
    0x0049,
    0x004a,
    0x004b,
    0x004c,
    0x004d,
    0x004e,
    0x004f,
    0x0050,
    0x0051,
    0x0052,
    0x0053,
    0x0054,
    0x0055,
    0x0056,
    0x0057,
    0x0058,
    0x0059,
    0x005a,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x039c,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x00c0,
    0x00c1,
    0x00c2,
    0x00c3,
    0x00c4,
    0x00c5,
    0x00c6,
    0x00c7,
    0x00c8,
    0x00c9,
    0x00ca,
    0x00cb,
    0x00cc,
    0x00cd,
    0x00ce,
    0x00cf,
    0x00d0,
    0x00d1,
    0x00d2,
    0x00d3,
    0x00d4,
    0x00d5,
    0x00d6,
    0x0000,
    0x00d8,
    0x00d9,
    0x00da,
    0x00db,
    0x00dc,
    0x00dd,
    0x00de,
    0x0178,
    0x0000,
    0x0100,
    0x0000,
    0x0102,
    0x0000,
    0x0104,
    0x0000,
    0x0106,
    0x0000,
    0x0108,
    0x0000,
    0x010a,
    0x0000,
    0x010c,
    0x0000,
    0x010e,
    0x0000,
    0x0110,
    0x0000,
    0x0112,
    0x0000,
    0x0114,
    0x0000,
    0x0116,
    0x0000,
    0x0118,
    0x0000,
    0x011a,
    0x0000,
    0x011c,
    0x0000,
    0x011e,
    0x0000,
    0x0120,
    0x0000,
    0x0122,
    0x0000,
    0x0124,
    0x0000,
    0x0126,
    0x0000,
    0x0128,
    0x0000,
    0x012a,
    0x0000,
    0x012c,
    0x0000,
    0x012e,
    0x0000,
    0x0049,
    0x0000,
    0x0132,
    0x0000,
    0x0134,
    0x0000,
    0x0136,
    0x0000,
    0x0000,
    0x0139,
    0x0000,
    0x013b,
    0x0000,
    0x013d,
    0x0000,
    0x013f,
    0x0000,
    0x0141,
    0x0000,
    0x0143,
    0x0000,
    0x0145,
    0x0000,
    0x0147,
    0x0000,
    0x0000,
    0x014a,
    0x0000,
    0x014c,
    0x0000,
    0x014e,
    0x0000,
    0x0150,
    0x0000,
    0x0152,
    0x0000,
    0x0154,
    0x0000,
    0x0156,
    0x0000,
    0x0158,
    0x0000,
    0x015a,
    0x0000,
    0x015c,
    0x0000,
    0x015e,
    0x0000,
    0x0160,
    0x0000,
    0x0162,
    0x0000,
    0x0164,
    0x0000,
    0x0166,
    0x0000,
    0x0168,
    0x0000,
    0x016a,
    0x0000,
    0x016c,
    0x0000,
    0x016e,
    0x0000,
    0x0170,
    0x0000,
    0x0172,
    0x0000,
    0x0174,
    0x0000,
    0x0176,
    0x0000,
    0x0000,
    0x0179,
    0x0000,
    0x017b,
    0x0000,
    0x017d,
    0x0053,
    0x0243,
    0x0000,
    0x0000,
    0x0182,
    0x0000,
    0x0184,
    0x0000,
    0x0000,
    0x0187,
    0x0000,
    0x0000,
    0x0000,
    0x018b,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0191,
    0x0000,
    0x0000,
    0x01f6,
    0x0000,
    0x0000,
    0x0000,
    0x0198,
    0x023d,
    0x0000,
    0x0000,
    0x0000,
    0x0220,
    0x0000,
    0x0000,
    0x01a0,
    0x0000,
    0x01a2,
    0x0000,
    0x01a4,
    0x0000,
    0x0000,
    0x01a7,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x01ac,
    0x0000,
    0x0000,
    0x01af,
    0x0000,
    0x0000,
    0x0000,
    0x01b3,
    0x0000,
    0x01b5,
    0x0000,
    0x0000,
    0x01b8,
    0x0000,
    0x0000,
    0x0000,
    0x01bc,
    0x0000,
    0x01f7,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x01c4,
    0x01c4,
    0x0000,
    0x01c7,
    0x01c7,
    0x0000,
    0x01ca,
    0x01ca,
    0x0000,
    0x01cd,
    0x0000,
    0x01cf,
    0x0000,
    0x01d1,
    0x0000,
    0x01d3,
    0x0000,
    0x01d5,
    0x0000,
    0x01d7,
    0x0000,
    0x01d9,
    0x0000,
    0x01db,
    0x018e,
    0x0000,
    0x01de,
    0x0000,
    0x01e0,
    0x0000,
    0x01e2,
    0x0000,
    0x01e4,
    0x0000,
    0x01e6,
    0x0000,
    0x01e8,
    0x0000,
    0x01ea,
    0x0000,
    0x01ec,
    0x0000,
    0x01ee,
    0x0000,
    0x0000,
    0x01f1,
    0x01f1,
    0x0000,
    0x01f4,
    0x0000,
    0x0000,
    0x0000,
    0x01f8,
    0x0000,
    0x01fa,
    0x0000,
    0x01fc,
    0x0000,
    0x01fe,
    0x0000,
    0x0200,
    0x0000,
    0x0202,
    0x0000,
    0x0204,
    0x0000,
    0x0206,
    0x0000,
    0x0208,
    0x0000,
    0x020a,
    0x0000,
    0x020c,
    0x0000,
    0x020e,
    0x0000,
    0x0210,
    0x0000,
    0x0212,
    0x0000,
    0x0214,
    0x0000,
    0x0216,
    0x0000,
    0x0218,
    0x0000,
    0x021a,
    0x0000,
    0x021c,
    0x0000,
    0x021e,
    0x0000,
    0x0000,
    0x0000,
    0x0222,
    0x0000,
    0x0224,
    0x0000,
    0x0226,
    0x0000,
    0x0228,
    0x0000,
    0x022a,
    0x0000,
    0x022c,
    0x0000,
    0x022e,
    0x0000,
    0x0230,
    0x0000,
    0x0232,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x023b,
    0x0000,
    0x0000,
    0x2c7e,
    0x2c7f,
    0x0000,
    0x0241,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0246,
    0x0000,
    0x0248,
    0x0000,
    0x024a,
    0x0000,
    0x024c,
    0x0000,
    0x024e,
    0x2c6f,
    0x2c6d,
    0x2c70,
    0x0181,
    0x0186,
    0x0000,
    0x0189,
    0x018a,
    0x0000,
    0x018f,
    0x0000,
    0x0190,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0193,
    0x0000,
    0x0000,
    0x0194,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0197,
    0x0196,
    0x0000,
    0x2c62,
    0x0000,
    0x0000,
    0x0000,
    0x019c,
    0x0000,
    0x2c6e,
    0x019d,
    0x0000,
    0x0000,
    0x019f,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x2c64,
    0x0000,
    0x0000,
    0x01a6,
    0x0000,
    0x0000,
    0x01a9,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x01ae,
    0x0244,
    0x01b1,
    0x01b2,
    0x0245,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x01b7,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0399,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0370,
    0x0000,
    0x0372,
    0x0000,
    0x0000,
    0x0000,
    0x0376,
    0x0000,
    0x03fd,
    0x03fe,
    0x03ff,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0386,
    0x0388,
    0x0389,
    0x038a,
    0x0000,
    0x0391,
    0x0392,
    0x0393,
    0x0394,
    0x0395,
    0x0396,
    0x0397,
    0x0398,
    0x0399,
    0x039a,
    0x039b,
    0x039c,
    0x039d,
    0x039e,
    0x039f,
    0x03a0,
    0x03a1,
    0x03a3,
    0x03a3,
    0x03a4,
    0x03a5,
    0x03a6,
    0x03a7,
    0x03a8,
    0x03a9,
    0x03aa,
    0x03ab,
    0x038c,
    0x038e,
    0x038f,
    0x0000,
    0x0392,
    0x0398,
    0x0000,
    0x0000,
    0x0000,
    0x03a6,
    0x03a0,
    0x03cf,
    0x0000,
    0x03d8,
    0x0000,
    0x03da,
    0x0000,
    0x03dc,
    0x0000,
    0x03de,
    0x0000,
    0x03e0,
    0x0000,
    0x03e2,
    0x0000,
    0x03e4,
    0x0000,
    0x03e6,
    0x0000,
    0x03e8,
    0x0000,
    0x03ea,
    0x0000,
    0x03ec,
    0x0000,
    0x03ee,
    0x039a,
    0x03a1,
    0x03f9,
    0x0000,
    0x0000,
    0x0395,
    0x0000,
    0x0000,
    0x03f7,
    0x0000,
    0x0000,
    0x03fa,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0410,
    0x0411,
    0x0412,
    0x0413,
    0x0414,
    0x0415,
    0x0416,
    0x0417,
    0x0418,
    0x0419,
    0x041a,
    0x041b,
    0x041c,
    0x041d,
    0x041e,
    0x041f,
    0x0420,
    0x0421,
    0x0422,
    0x0423,
    0x0424,
    0x0425,
    0x0426,
    0x0427,
    0x0428,
    0x0429,
    0x042a,
    0x042b,
    0x042c,
    0x042d,
    0x042e,
    0x042f,
    0x0400,
    0x0401,
    0x0402,
    0x0403,
    0x0404,
    0x0405,
    0x0406,
    0x0407,
    0x0408,
    0x0409,
    0x040a,
    0x040b,
    0x040c,
    0x040d,
    0x040e,
    0x040f,
    0x0000,
    0x0460,
    0x0000,
    0x0462,
    0x0000,
    0x0464,
    0x0000,
    0x0466,
    0x0000,
    0x0468,
    0x0000,
    0x046a,
    0x0000,
    0x046c,
    0x0000,
    0x046e,
    0x0000,
    0x0470,
    0x0000,
    0x0472,
    0x0000,
    0x0474,
    0x0000,
    0x0476,
    0x0000,
    0x0478,
    0x0000,
    0x047a,
    0x0000,
    0x047c,
    0x0000,
    0x047e,
    0x0000,
    0x0480,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x048a,
    0x0000,
    0x048c,
    0x0000,
    0x048e,
    0x0000,
    0x0490,
    0x0000,
    0x0492,
    0x0000,
    0x0494,
    0x0000,
    0x0496,
    0x0000,
    0x0498,
    0x0000,
    0x049a,
    0x0000,
    0x049c,
    0x0000,
    0x049e,
    0x0000,
    0x04a0,
    0x0000,
    0x04a2,
    0x0000,
    0x04a4,
    0x0000,
    0x04a6,
    0x0000,
    0x04a8,
    0x0000,
    0x04aa,
    0x0000,
    0x04ac,
    0x0000,
    0x04ae,
    0x0000,
    0x04b0,
    0x0000,
    0x04b2,
    0x0000,
    0x04b4,
    0x0000,
    0x04b6,
    0x0000,
    0x04b8,
    0x0000,
    0x04ba,
    0x0000,
    0x04bc,
    0x0000,
    0x04be,
    0x0000,
    0x0000,
    0x04c1,
    0x0000,
    0x04c3,
    0x0000,
    0x04c5,
    0x0000,
    0x04c7,
    0x0000,
    0x04c9,
    0x0000,
    0x04cb,
    0x0000,
    0x04cd,
    0x04c0,
    0x0000,
    0x04d0,
    0x0000,
    0x04d2,
    0x0000,
    0x04d4,
    0x0000,
    0x04d6,
    0x0000,
    0x04d8,
    0x0000,
    0x04da,
    0x0000,
    0x04dc,
    0x0000,
    0x04de,
    0x0000,
    0x04e0,
    0x0000,
    0x04e2,
    0x0000,
    0x04e4,
    0x0000,
    0x04e6,
    0x0000,
    0x04e8,
    0x0000,
    0x04ea,
    0x0000,
    0x04ec,
    0x0000,
    0x04ee,
    0x0000,
    0x04f0,
    0x0000,
    0x04f2,
    0x0000,
    0x04f4,
    0x0000,
    0x04f6,
    0x0000,
    0x04f8,
    0x0000,
    0x04fa,
    0x0000,
    0x04fc,
    0x0000,
    0x04fe,
    0x0000,
    0x0500,
    0x0000,
    0x0502,
    0x0000,
    0x0504,
    0x0000,
    0x0506,
    0x0000,
    0x0508,
    0x0000,
    0x050a,
    0x0000,
    0x050c,
    0x0000,
    0x050e,
    0x0000,
    0x0510,
    0x0000,
    0x0512,
    0x0000,
    0x0514,
    0x0000,
    0x0516,
    0x0000,
    0x0518,
    0x0000,
    0x051a,
    0x0000,
    0x051c,
    0x0000,
    0x051e,
    0x0000,
    0x0520,
    0x0000,
    0x0522,
    0x0000,
    0x0524,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0531,
    0x0532,
    0x0533,
    0x0534,
    0x0535,
    0x0536,
    0x0537,
    0x0538,
    0x0539,
    0x053a,
    0x053b,
    0x053c,
    0x053d,
    0x053e,
    0x053f,
    0x0540,
    0x0541,
    0x0542,
    0x0543,
    0x0544,
    0x0545,
    0x0546,
    0x0547,
    0x0548,
    0x0549,
    0x054a,
    0x054b,
    0x054c,
    0x054d,
    0x054e,
    0x054f,
    0x0550,
    0x0551,
    0x0552,
    0x0553,
    0x0554,
    0x0555,
    0x0556,
    0x0000,
    0x0000
};

///////////////////////////////////////////////////////////////////////////////
// LowerCaseTable
//
const Char gLowerCaseTable[0x0590] = 
{
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0061,
    0x0062,
    0x0063,
    0x0064,
    0x0065,
    0x0066,
    0x0067,
    0x0068,
    0x0069,
    0x006a,
    0x006b,
    0x006c,
    0x006d,
    0x006e,
    0x006f,
    0x0070,
    0x0071,
    0x0072,
    0x0073,
    0x0074,
    0x0075,
    0x0076,
    0x0077,
    0x0078,
    0x0079,
    0x007a,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x00e0,
    0x00e1,
    0x00e2,
    0x00e3,
    0x00e4,
    0x00e5,
    0x00e6,
    0x00e7,
    0x00e8,
    0x00e9,
    0x00ea,
    0x00eb,
    0x00ec,
    0x00ed,
    0x00ee,
    0x00ef,
    0x00f0,
    0x00f1,
    0x00f2,
    0x00f3,
    0x00f4,
    0x00f5,
    0x00f6,
    0x0000,
    0x00f8,
    0x00f9,
    0x00fa,
    0x00fb,
    0x00fc,
    0x00fd,
    0x00fe,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0101,
    0x0000,
    0x0103,
    0x0000,
    0x0105,
    0x0000,
    0x0107,
    0x0000,
    0x0109,
    0x0000,
    0x010b,
    0x0000,
    0x010d,
    0x0000,
    0x010f,
    0x0000,
    0x0111,
    0x0000,
    0x0113,
    0x0000,
    0x0115,
    0x0000,
    0x0117,
    0x0000,
    0x0119,
    0x0000,
    0x011b,
    0x0000,
    0x011d,
    0x0000,
    0x011f,
    0x0000,
    0x0121,
    0x0000,
    0x0123,
    0x0000,
    0x0125,
    0x0000,
    0x0127,
    0x0000,
    0x0129,
    0x0000,
    0x012b,
    0x0000,
    0x012d,
    0x0000,
    0x012f,
    0x0000,
    0x0069,
    0x0000,
    0x0133,
    0x0000,
    0x0135,
    0x0000,
    0x0137,
    0x0000,
    0x0000,
    0x013a,
    0x0000,
    0x013c,
    0x0000,
    0x013e,
    0x0000,
    0x0140,
    0x0000,
    0x0142,
    0x0000,
    0x0144,
    0x0000,
    0x0146,
    0x0000,
    0x0148,
    0x0000,
    0x0000,
    0x014b,
    0x0000,
    0x014d,
    0x0000,
    0x014f,
    0x0000,
    0x0151,
    0x0000,
    0x0153,
    0x0000,
    0x0155,
    0x0000,
    0x0157,
    0x0000,
    0x0159,
    0x0000,
    0x015b,
    0x0000,
    0x015d,
    0x0000,
    0x015f,
    0x0000,
    0x0161,
    0x0000,
    0x0163,
    0x0000,
    0x0165,
    0x0000,
    0x0167,
    0x0000,
    0x0169,
    0x0000,
    0x016b,
    0x0000,
    0x016d,
    0x0000,
    0x016f,
    0x0000,
    0x0171,
    0x0000,
    0x0173,
    0x0000,
    0x0175,
    0x0000,
    0x0177,
    0x0000,
    0x00ff,
    0x017a,
    0x0000,
    0x017c,
    0x0000,
    0x017e,
    0x0000,
    0x0000,
    0x0000,
    0x0253,
    0x0183,
    0x0000,
    0x0185,
    0x0000,
    0x0254,
    0x0188,
    0x0000,
    0x0256,
    0x0257,
    0x018c,
    0x0000,
    0x0000,
    0x01dd,
    0x0259,
    0x025b,
    0x0192,
    0x0000,
    0x0260,
    0x0263,
    0x0000,
    0x0269,
    0x0268,
    0x0199,
    0x0000,
    0x0000,
    0x0000,
    0x026f,
    0x0272,
    0x0000,
    0x0275,
    0x01a1,
    0x0000,
    0x01a3,
    0x0000,
    0x01a5,
    0x0000,
    0x0280,
    0x01a8,
    0x0000,
    0x0283,
    0x0000,
    0x0000,
    0x01ad,
    0x0000,
    0x0288,
    0x01b0,
    0x0000,
    0x028a,
    0x028b,
    0x01b4,
    0x0000,
    0x01b6,
    0x0000,
    0x0292,
    0x01b9,
    0x0000,
    0x0000,
    0x0000,
    0x01bd,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x01c6,
    0x01c6,
    0x0000,
    0x01c9,
    0x01c9,
    0x0000,
    0x01cc,
    0x01cc,
    0x0000,
    0x01ce,
    0x0000,
    0x01d0,
    0x0000,
    0x01d2,
    0x0000,
    0x01d4,
    0x0000,
    0x01d6,
    0x0000,
    0x01d8,
    0x0000,
    0x01da,
    0x0000,
    0x01dc,
    0x0000,
    0x0000,
    0x01df,
    0x0000,
    0x01e1,
    0x0000,
    0x01e3,
    0x0000,
    0x01e5,
    0x0000,
    0x01e7,
    0x0000,
    0x01e9,
    0x0000,
    0x01eb,
    0x0000,
    0x01ed,
    0x0000,
    0x01ef,
    0x0000,
    0x0000,
    0x01f3,
    0x01f3,
    0x0000,
    0x01f5,
    0x0000,
    0x0195,
    0x01bf,
    0x01f9,
    0x0000,
    0x01fb,
    0x0000,
    0x01fd,
    0x0000,
    0x01ff,
    0x0000,
    0x0201,
    0x0000,
    0x0203,
    0x0000,
    0x0205,
    0x0000,
    0x0207,
    0x0000,
    0x0209,
    0x0000,
    0x020b,
    0x0000,
    0x020d,
    0x0000,
    0x020f,
    0x0000,
    0x0211,
    0x0000,
    0x0213,
    0x0000,
    0x0215,
    0x0000,
    0x0217,
    0x0000,
    0x0219,
    0x0000,
    0x021b,
    0x0000,
    0x021d,
    0x0000,
    0x021f,
    0x0000,
    0x019e,
    0x0000,
    0x0223,
    0x0000,
    0x0225,
    0x0000,
    0x0227,
    0x0000,
    0x0229,
    0x0000,
    0x022b,
    0x0000,
    0x022d,
    0x0000,
    0x022f,
    0x0000,
    0x0231,
    0x0000,
    0x0233,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x2c65,
    0x023c,
    0x0000,
    0x019a,
    0x2c66,
    0x0000,
    0x0000,
    0x0242,
    0x0000,
    0x0180,
    0x0289,
    0x028c,
    0x0247,
    0x0000,
    0x0249,
    0x0000,
    0x024b,
    0x0000,
    0x024d,
    0x0000,
    0x024f,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0371,
    0x0000,
    0x0373,
    0x0000,
    0x0000,
    0x0000,
    0x0377,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x03ac,
    0x0000,
    0x03ad,
    0x03ae,
    0x03af,
    0x03cc,
    0x03cd,
    0x03ce,
    0x0000,
    0x03b1,
    0x03b2,
    0x03b3,
    0x03b4,
    0x03b5,
    0x03b6,
    0x03b7,
    0x03b8,
    0x03b9,
    0x03ba,
    0x03bb,
    0x03bc,
    0x03bd,
    0x03be,
    0x03bf,
    0x03c0,
    0x03c1,
    0x03c3,
    0x03c4,
    0x03c5,
    0x03c6,
    0x03c7,
    0x03c8,
    0x03c9,
    0x03ca,
    0x03cb,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x03d7,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x03d9,
    0x0000,
    0x03db,
    0x0000,
    0x03dd,
    0x0000,
    0x03df,
    0x0000,
    0x03e1,
    0x0000,
    0x03e3,
    0x0000,
    0x03e5,
    0x0000,
    0x03e7,
    0x0000,
    0x03e9,
    0x0000,
    0x03eb,
    0x0000,
    0x03ed,
    0x0000,
    0x03ef,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x03b8,
    0x0000,
    0x0000,
    0x03f8,
    0x0000,
    0x03f2,
    0x03fb,
    0x0000,
    0x0000,
    0x037b,
    0x037c,
    0x037d,
    0x0450,
    0x0451,
    0x0452,
    0x0453,
    0x0454,
    0x0455,
    0x0456,
    0x0457,
    0x0458,
    0x0459,
    0x045a,
    0x045b,
    0x045c,
    0x045d,
    0x045e,
    0x045f,
    0x0430,
    0x0431,
    0x0432,
    0x0433,
    0x0434,
    0x0435,
    0x0436,
    0x0437,
    0x0438,
    0x0439,
    0x043a,
    0x043b,
    0x043c,
    0x043d,
    0x043e,
    0x043f,
    0x0440,
    0x0441,
    0x0442,
    0x0443,
    0x0444,
    0x0445,
    0x0446,
    0x0447,
    0x0448,
    0x0449,
    0x044a,
    0x044b,
    0x044c,
    0x044d,
    0x044e,
    0x044f,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0461,
    0x0000,
    0x0463,
    0x0000,
    0x0465,
    0x0000,
    0x0467,
    0x0000,
    0x0469,
    0x0000,
    0x046b,
    0x0000,
    0x046d,
    0x0000,
    0x046f,
    0x0000,
    0x0471,
    0x0000,
    0x0473,
    0x0000,
    0x0475,
    0x0000,
    0x0477,
    0x0000,
    0x0479,
    0x0000,
    0x047b,
    0x0000,
    0x047d,
    0x0000,
    0x047f,
    0x0000,
    0x0481,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x048b,
    0x0000,
    0x048d,
    0x0000,
    0x048f,
    0x0000,
    0x0491,
    0x0000,
    0x0493,
    0x0000,
    0x0495,
    0x0000,
    0x0497,
    0x0000,
    0x0499,
    0x0000,
    0x049b,
    0x0000,
    0x049d,
    0x0000,
    0x049f,
    0x0000,
    0x04a1,
    0x0000,
    0x04a3,
    0x0000,
    0x04a5,
    0x0000,
    0x04a7,
    0x0000,
    0x04a9,
    0x0000,
    0x04ab,
    0x0000,
    0x04ad,
    0x0000,
    0x04af,
    0x0000,
    0x04b1,
    0x0000,
    0x04b3,
    0x0000,
    0x04b5,
    0x0000,
    0x04b7,
    0x0000,
    0x04b9,
    0x0000,
    0x04bb,
    0x0000,
    0x04bd,
    0x0000,
    0x04bf,
    0x0000,
    0x04cf,
    0x04c2,
    0x0000,
    0x04c4,
    0x0000,
    0x04c6,
    0x0000,
    0x04c8,
    0x0000,
    0x04ca,
    0x0000,
    0x04cc,
    0x0000,
    0x04ce,
    0x0000,
    0x0000,
    0x04d1,
    0x0000,
    0x04d3,
    0x0000,
    0x04d5,
    0x0000,
    0x04d7,
    0x0000,
    0x04d9,
    0x0000,
    0x04db,
    0x0000,
    0x04dd,
    0x0000,
    0x04df,
    0x0000,
    0x04e1,
    0x0000,
    0x04e3,
    0x0000,
    0x04e5,
    0x0000,
    0x04e7,
    0x0000,
    0x04e9,
    0x0000,
    0x04eb,
    0x0000,
    0x04ed,
    0x0000,
    0x04ef,
    0x0000,
    0x04f1,
    0x0000,
    0x04f3,
    0x0000,
    0x04f5,
    0x0000,
    0x04f7,
    0x0000,
    0x04f9,
    0x0000,
    0x04fb,
    0x0000,
    0x04fd,
    0x0000,
    0x04ff,
    0x0000,
    0x0501,
    0x0000,
    0x0503,
    0x0000,
    0x0505,
    0x0000,
    0x0507,
    0x0000,
    0x0509,
    0x0000,
    0x050b,
    0x0000,
    0x050d,
    0x0000,
    0x050f,
    0x0000,
    0x0511,
    0x0000,
    0x0513,
    0x0000,
    0x0515,
    0x0000,
    0x0517,
    0x0000,
    0x0519,
    0x0000,
    0x051b,
    0x0000,
    0x051d,
    0x0000,
    0x051f,
    0x0000,
    0x0521,
    0x0000,
    0x0523,
    0x0000,
    0x0525,
    0x0000,
    0x0561,
    0x0562,
    0x0563,
    0x0564,
    0x0565,
    0x0566,
    0x0567,
    0x0568,
    0x0569,
    0x056a,
    0x056b,
    0x056c,
    0x056d,
    0x056e,
    0x056f,
    0x0570,
    0x0571,
    0x0572,
    0x0573,
    0x0574,
    0x0575,
    0x0576,
    0x0577,
    0x0578,
    0x0579,
    0x057a,
    0x057b,
    0x057c,
    0x057d,
    0x057e,
    0x057f,
    0x0580,
    0x0581,
    0x0582,
    0x0583,
    0x0584,
    0x0585,
    0x0586,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
    0x0000,
};

///////////////////////////////////////////////////////////////////////////////
// Collator
///////////////////////////////////////////////////////////////////////////////

namespace Internal
{

} // namespace

#if !EATEXT_OS_COLLATION_AVAILABLE

#endif // EATEXT_OS_COLLATION_AVAILABLE

} // namespace Text

} // namespace EA

///////////////////////////////////////////////////////////////////////////////
// EATextCompression.cpp
//
// By Paul Pedriana - 2004
//
///////////////////////////////////////////////////////////////////////////////

#include <EAText/EATextCompression.h>
#include EA_ASSERT_HEADER

namespace EA
{
namespace Text
{

// SCSU command values
enum SCSUCommand
{
    SQ0 = 0x01, // Quote from window pair 0
    SQU = 0x0e, // Quote a single Unicode character
    SCU = 0x0f, // Change to Unicode mode
    SC0 = 0x10, // Select window 0
    UC0 = 0xe0, // Select window 0
    UQU = 0xf0  // Quote a single Unicode character
};

// Constant kSCSUWindowOffsets for the 8 static and 8 dynamic windows 
static const Char kSCSUWindowOffsets[16] =
{
    // Initial kSCSUWindowOffsets for the 8 dynamic (sliding) windows
    0x0080, // Latin-1
    0x00c0, // Latin Extended A
    0x0400, // Cyrillic
    0x0600, // Arabic
    0x0900, // Devanagari
    0x3040, // Hiragana
    0x30a0, // Katakana
    0xff00, // Fullwidth ASCII

    // Offsets for the 8 static windows
    0x0000, // ASCII for quoted tags
    0x0080, // Latin - 1 Supplement (for access to punctuation)
    0x0100, // Latin Extended-A
    0x0300, // Combining Diacritical Marks
    0x2000, // General Punctuation
    0x2080, // Currency Symbols 
    0x2100, // Letterlike Symbols and Number Forms
    0x3000  // CJK Symbols and punctuation
};

/// kSlideValues
///
/// This table is intentionally non-const, as it is potenially 
/// modified by the DecompressSCSU function.
///
static Char kSlideValues[8] = 
{
    0x0080,
    0x00C0,
    0x0400,
    0x0600,
    0x0900,
    0x3040,
    0x30A0,
    0xFF00
};

const static Char kWindow[256]=
{
    0x0000, 0x0080, 0x0100, 0x0180, 0x0200, 0x0280, 0x0300, 0x0380,
    0x0400, 0x0480, 0x0500, 0x0580, 0x0600, 0x0680, 0x0700, 0x0780,
    0x0800, 0x0880, 0x0900, 0x0980, 0x0A00, 0x0A80, 0x0B00, 0x0B80,
    0x0C00, 0x0C80, 0x0D00, 0x0D80, 0x0E00, 0x0E80, 0x0F00, 0x0F80,
    0x1000, 0x1080, 0x1100, 0x1180, 0x1200, 0x1280, 0x1300, 0x1380,
    0x1400, 0x1480, 0x1500, 0x1580, 0x1600, 0x1680, 0x1700, 0x1780,
    0x1800, 0x1880, 0x1900, 0x1980, 0x1A00, 0x1A80, 0x1B00, 0x1B80,
    0x1C00, 0x1C80, 0x1D00, 0x1D80, 0x1E00, 0x1E80, 0x1F00, 0x1F80,
    0x2000, 0x2080, 0x2100, 0x2180, 0x2200, 0x2280, 0x2300, 0x2380,
    0x2400, 0x2480, 0x2500, 0x2580, 0x2600, 0x2680, 0x2700, 0x2780,
    0x2800, 0x2880, 0x2900, 0x2980, 0x2A00, 0x2A80, 0x2B00, 0x2B80,
    0x2C00, 0x2C80, 0x2D00, 0x2D80, 0x2E00, 0x2E80, 0x2F00, 0x2F80,
    0x3000, 0x3080, 0x3100, 0x3180, 0x3200, 0x3280, 0x3300, 0x3800,
    0xE000, 0xE080, 0xE100, 0xE180, 0xE200, 0xE280, 0xE300, 0xE380,
    0xE400, 0xE480, 0xE500, 0xE580, 0xE600, 0xE680, 0xE700, 0xE780,
    0xE800, 0xE880, 0xE900, 0xE980, 0xEA00, 0xEA80, 0xEB00, 0xEB80,
    0xEC00, 0xEC80, 0xED00, 0xED80, 0xEE00, 0xEE80, 0xEF00, 0xEF80,
    0xF000, 0xF080, 0xF100, 0xF180, 0xF200, 0xF280, 0xF300, 0xF380,
    0xF400, 0xF480, 0xF500, 0xF580, 0xF600, 0xF680, 0xF700, 0xF780,
    0xF800, 0xF880, 0xF900, 0xF980, 0xFA00, 0xFA80, 0xFB00, 0xFB80,
    0xFC00, 0xFC80, 0xFD00, 0xFD80, 0xFE00, 0xFE80, 0xFF00, 0xFF80,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x00C0, 0x0250, 0x0370, 0x0530, 0x3040, 0x30A0, 0xFF60
};

EATEXT_API uint32_t DecompressSCSU(const Char* pTextInput, uint32_t nTextInputLength, 
                                         Char* pTextOutput, uint32_t nTextOutputCapacity);

} // namespace Text

} // namespace EA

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

} // namespace Text

} // namespace EA

///////////////////////////////////////////////////////////////////////////////
// EATextStyle.cpp
// Created by Paul Pedriana - 2007
///////////////////////////////////////////////////////////////////////////////

#include <EAText/EAText.h>
#include <EAText/EATextEffects.h>
#include <EAText/EATextOutlineFont.h>
#include <EAText/internal/EATextCoreAllocatorNew.h>
#include <EAStdC/EAString.h>
using namespace EA::StdC;
#include <coreallocator/icoreallocator_interface.h>
#include EA_ASSERT_HEADER
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#if EATEXT_USE_FREETYPE
    #include <ft2build.h>
    #include FT_FREETYPE_H  // #include <freetype/freetype.h>
    #include FT_SIZES_H     // #include <freetype/ftsizes.h>
#endif

///////////////////////////////////////////////////////////////////////////////
// Defines
//
#define FFFixed16ToFloat(x) (((float)(x) * (1.f / 65536.f))) // 1/65536 optimizes to an exact floating point constant, as 65536 is a power of 2.
#define FFFixed26ToFloat(x) (((float)(x) * (1.f / 64.f)))    // 1/64 optimizes to an exact floating point constant, as 65536 is a power of 2.
#define kBrushEnd INT8_MAX
#define kPenUnset INT32_MAX
#define kPosUnset INT32_MAX

namespace EA
{

namespace Text
{

namespace Effects
{
    const int   kSampleCount        = 16;
    const int   kSampleRange        = 256 / kSampleCount;
    const float kOneDivSampleCount  = 1.f / kSampleCount;
    const float kOneDivSampleRange  = 1.f / kSampleRange;

                                               // 0, 16, 32, 48, 64, 80, 96, 112, 128, 144, 160, 176, 192, 208, 224, 240, 256       // Input
    const uint8_t kJSamples[kSampleCount + 1] = { 0,  3,  6, 12, 24, 38, 56,  76,  94, 112, 136, 154, 176, 194, 216, 235, 255 };    // Output

                                               // 0, 16, 32, 48, 64, 80, 96, 112, 128, 144, 160, 176, 192, 208, 224, 240, 256       // Input
    const uint8_t kFSamples[kSampleCount + 1] = { 0, 20, 40, 62, 80,102,120, 144, 162, 180, 200, 218, 230, 242, 248, 252, 255 };    // Output

                                               // 0, 16, 32, 48, 64, 80, 96, 112, 128, 144, 160, 176, 192, 208, 224, 240, 256       // Input
    const uint8_t kSSamples[kSampleCount + 1] = { 0,  3,  6, 12, 24, 44, 72, 100, 128, 158, 184, 214, 230, 242, 248, 252, 255 };    // Output

    //////////////////////////////////////////////////////////////////////////
    // CombineColors
    //
    // Combine source color ARGB with destination color ARGB.
    // Here is a representation of this where color are represented as float [0.0-1.0]:
    //     dest_alpha = (dest_alpha * (1 - source_alpha)) + source_alpha
    //     dest_color = (dest_color * (1 - source_alpha)) + (source_color * source_alpha)
    // However, we are working with uint8_t where components are represented as [0-255].
    //
    // We use the fast CPU fixed point multiply trick for uint8_t components:
    //      c = a * b                   // Where the values are [0-255] and represent fractions from [0.0-1.0]).
    //         ->
    //      c = ((a * b) + 1);          // Multiply glyph opacity * brush opacity. +1 to deal with roundoff error.
    //      c = ((c + (c >> 8)) >> 8);  // Divide by 255, fixed point. This is a trick shifting version of this.
    //
    // However, this function could be further optimized.
    //
    inline uint32_t Multiply(uint32_t a, uint32_t b)
    {
        uint32_t c = ((a * b) + 1);     // Multiply glyph opacity * brush opacity. +1 to deal with roundoff error.
        return ((c + (c >> 8)) >> 8);   // Divide by 255, fixed point. This is a trick shifting version of this.
    }

    inline uint32_t CombineColors(uint32_t s, uint32_t d)
    {
        const uint32_t sA  = (s >> 24) & 0xff;  // Source alpha
        const uint32_t dA  = (d >> 24) & 0xff;  // Destination alpha
        const uint32_t sR  = (s >> 16) & 0xff;
        const uint32_t dR  = (d >> 16) & 0xff;
        const uint32_t sG  = (s >>  8) & 0xff;
        const uint32_t dG  = (d >>  8) & 0xff;
        const uint32_t sB  = (s      ) & 0xff;
        const uint32_t dB  = (d      ) & 0xff;
        const uint32_t iA  = 255 - sA;          // Inverse source alpha
        const uint32_t rA  = Multiply(dA, iA) + sA;     
        const uint32_t rR  = Multiply(dR, iA) + Multiply(sR, sA);
        const uint32_t rG  = Multiply(dG, iA) + Multiply(sG, sA);
        const uint32_t rB  = Multiply(dB, iA) + Multiply(sB, sA);

        return (rA << 24) | (rR << 16) | (rG <<  8) | rB;
    }

        inline int32_t RoundToInt32(float fValue)
        {
            return (int32_t)fValue; // We don't need the additional functionality of the floorf function.
        }

} // namespace Effects

///////////////////////////////////////////////////////////////////////////////
// CreateInstructionList
///////////////////////////////////////////////////////////////////////////////

EATEXT_API uint32_t CreateInstructionList(const char* pInstructionString, EA::Text::EffectsState& es, int32_t* pError)
{
    es.ClearInstructionList();  // You normally don't need to call ClearInstructionList unless you are re-using an EffectsState.
    es.ResetParameters();       // You normally don't need to call ResetParameters unless you are re-using an EffectsState.
    es.mInstructionListSize = CreateInstructionList(pInstructionString, es.mInstructionList, EA::Text::kEffectInstructionListCapacity, pError);
    return es.mInstructionListSize;
}

///////////////////////////////////////////////////////////////////////////////
// EffectsBitmaps
///////////////////////////////////////////////////////////////////////////////

EffectsBitmaps::EffectsBitmaps()
  : mFloatImage()
  , mBaseImage()
  , mBlurPrecalcSumImage()
  , mpUser(NULL)
  , mUserCount(0)
{
}

void EffectsBitmaps::BeginUse(void* pUser, EA::Allocator::ICoreAllocator* pAllocator)
{
    #if EATEXT_THREAD_SAFETY_ENABLED
        mMutex.Lock();
    #endif

    #if defined(EA_DEBUG)
        EA_ASSERT(!mpUser);
    #endif

    mpUser = pUser;

    if(pAllocator != mFloatImage.mpCoreAllocator)
    {
        mFloatImage.Shutdown();
        mFloatImage.mpCoreAllocator = pAllocator;

        mBaseImage.Shutdown();
        mBaseImage.mpCoreAllocator = pAllocator;

        mBlurPrecalcSumImage.Shutdown();
        mBlurPrecalcSumImage.mpCoreAllocator = pAllocator;
    }

    // Don't unlock the mutex; we unlock it in the EndUse function.
}

void EffectsBitmaps::EndUse(void* pUser)
{
    // Don't shutdown the images, as we might well need the space for the next glyph drawing.

    #if defined(EA_DEBUG)
        EA_ASSERT(mpUser == pUser);
    #else
        (void)pUser;
    #endif

    mpUser = NULL;

    #if EATEXT_THREAD_SAFETY_ENABLED
        mMutex.Unlock();
    #endif
}

bool EffectsBitmaps::IsInUse() const
{
    // We don't lock the mutex because we just want to know if the pointer is NULL,
    // and synchronization of this thread's view of mpUser shouldn't matter.
    return (mpUser != NULL);
}

bool EffectsBitmaps::IsInUse(void* pUser)
{
    #if EATEXT_THREAD_SAFETY_ENABLED
        EA::Thread::AutoFutex autoFutex(mMutex);
    #endif

    return (pUser == mpUser);
}

void EffectsBitmaps::Reset()
{
    #if EATEXT_THREAD_SAFETY_ENABLED
        EA::Thread::AutoFutex autoFutex(mMutex);
    #endif

    mFloatImage.Shutdown();
    mBaseImage.Shutdown();
    mBlurPrecalcSumImage.Shutdown();
}

///////////////////////////////////////////////////////////////////////////////
// EffectsState
///////////////////////////////////////////////////////////////////////////////

EffectsBitmaps EffectsState::mEffectsBitmaps;

EffectsState::EffectsState(EA::Allocator::ICoreAllocator* pCoreAllocator)
  : mInstructionListSize(0),
    mpCurrentInstruction(mInstructionList),
    mpOutlineFont(NULL),
    mGlyphId(kGlyphIdInvalid),
    mRequiredGutterSpace(kGlyphGutterSizeDefault),
    mbFloatImageClear(true),
    mbBaseImageClear(true),
    mImagePenX(kPenUnset),
    mImagePenY(kPenUnset),
    mActualGlyphLeft(0),
    mActualGlyphTop(0),
    mActualGlyphRight(0),
    mActualGlyphBottom(0),
    mGlyphExpansion(0),
    mGlyphMetrics()
{
    // Currently we don't need to use pCoreAllocator.
    (void)pCoreAllocator;

    #if EATEXT_DEBUG
        memset(mInstructionList, 0, sizeof(mInstructionList));
        memset(mBrush, 0, sizeof(mBrush));
    #endif
    ResetParameters();
    mBrush[0].mDX = kBrushEnd;

    mEffectsBitmaps.mUserCount.Increment();
}

EffectsState::~EffectsState()
{
    if(mEffectsBitmaps.mUserCount.Decrement() == 0) // If we are the last user...
    {
        EA_ASSERT(!mEffectsBitmaps.IsInUse());  // This should be so because there are no more users.
        mEffectsBitmaps.Reset();                // Free any existing memory allocated by the shared EffectsBitmaps.
    }
}

void EffectsState::ResetParameters()
{
    mGlyphMinAlpha       = 2;
    mGlyphColor          = 0xff000000;
    mGlyphDX             = 0;
    mGlyphDY             = 0;
    mGlyphLeftSpace      = 0;
    mGlyphTopSpace       = 0;
    mGlyphRightSpace     = 0;
    mGlyphBottomSpace    = 0;
    mMaxExpansion        = kMaxExpansionDefault;
    mGlyphSmooth         = 1;
    mGlyphBrushShape     = kBSRound;
    mGlyphBrushSize      = 3;
    mGlyphBrushHardness  = 0.5f;
    mGlyphBrushOpacity   = 1.0f;
    mTargetImage         = kETIFloat;
    mTargetMask          = kECMAlpha | kECMColor;
}

void EffectsState::ResetExecution(OutlineFont* pOutlineFont, GlyphId glyphId)
{
    mpCurrentInstruction = mInstructionList;
    mpOutlineFont        = pOutlineFont;
    mGlyphId             = glyphId;
    mBrush[0].mDX        = kBrushEnd;
    mRequiredGutterSpace = kGlyphGutterSizeDefault;
    mImagePenX           = kPenUnset;
    mImagePenY           = kPenUnset;
    mActualGlyphLeft     = 0;
    mActualGlyphTop      = 0;
    mActualGlyphRight    = 0;
    mActualGlyphBottom   = 0;
    mGlyphExpansion      = 0;
  //mGlyphMetrics
}

void EffectsState::ClearInstructionList()
{
    mInstructionListSize = 0;
    #if EATEXT_DEBUG
        memset(mInstructionList, 0, sizeof(mInstructionList));
    #endif
}

void EffectsState::AppendInstructionList(const EIWord* pInstructionList, uint32_t nInstructionCount)
{
    EA_ASSERT((mInstructionListSize + nInstructionCount) <= kEffectInstructionListCapacity);
    memcpy(mInstructionList + mInstructionListSize, pInstructionList, nInstructionCount * sizeof(EIWord));
    mInstructionListSize += nInstructionCount;
}

uint32_t EffectsState::HashInstructionList(const EIWord* pInstructionList, uint32_t nInstructionCount)
{
    // Note that this function treats floating point instruction values of -0 and +0 as different.
    uint32_t h = 0;

    for(const uint8_t* p8    = (const uint8_t*)(const void*)(pInstructionList), 
                     * p8End = (const uint8_t*)(const void*)(pInstructionList + nInstructionCount); 
                         p8 != p8End; ++p8)
    {
            h = *p8 + (h << 6) + (h << 16) - h;
    }

    return h;
}

void EffectsState::SetExpansion(uint32_t gutterSize, uint32_t maxExpansion)
{
    EA_ASSERT((mInstructionListSize + 2) <= kEffectInstructionListCapacity);
    mInstructionList[mInstructionListSize++].mU32 = kEISetExpansion;
    mInstructionList[mInstructionListSize++].mU32 = gutterSize;
    mInstructionList[mInstructionListSize++].mU32 = maxExpansion;
}

void EffectsState::SetGlyphMinAlpha(uint32_t colorA)
{
    EA_ASSERT((mInstructionListSize + 2) <= kEffectInstructionListCapacity);
    mInstructionList[mInstructionListSize++].mU32 = kEISetGlyphMinAlpha;
    mInstructionList[mInstructionListSize++].mU32 = colorA;
}

void EffectsState::SetGlyphColor(uint32_t colorARGB)
{
    EA_ASSERT((mInstructionListSize + 2) <= kEffectInstructionListCapacity);
    mInstructionList[mInstructionListSize++].mU32 = kEISetGlyphColor;
    mInstructionList[mInstructionListSize++].mU32 = colorARGB;
}

void EffectsState::SetGlyphOffset(int32_t dx, int32_t dy)
{
    EA_ASSERT((mInstructionListSize + 3) <= kEffectInstructionListCapacity);
    mInstructionList[mInstructionListSize++].mU32 = kEISetGlyphOffset;
    mInstructionList[mInstructionListSize++].mI32 = dx;
    mInstructionList[mInstructionListSize++].mI32 = dy;
}

void EffectsState::SetGlyphHSpace(int32_t leftSpace, int32_t rightSpace)
{
    EA_ASSERT((mInstructionListSize + 3) <= kEffectInstructionListCapacity);
    mInstructionList[mInstructionListSize++].mU32 = kEISetGlyphHSpace;
    mInstructionList[mInstructionListSize++].mI32 = leftSpace;
    mInstructionList[mInstructionListSize++].mI32 = rightSpace;
}

void EffectsState::SetGlyphVSpace(int32_t topSpace, int32_t bottomSpace)
{
    EA_ASSERT((mInstructionListSize + 3) <= kEffectInstructionListCapacity);
    mInstructionList[mInstructionListSize++].mU32 = kEISetGlyphVSpace;
    mInstructionList[mInstructionListSize++].mI32 = topSpace;
    mInstructionList[mInstructionListSize++].mI32 = bottomSpace;
}

void EffectsState::SetGlyphSmooth(bool bEnable)
{
    EA_ASSERT((mInstructionListSize + 2) <= kEffectInstructionListCapacity);
    mInstructionList[mInstructionListSize++].mU32  = kEISetGlyphSmooth;
    mInstructionList[mInstructionListSize++].mBool = bEnable ? 1 : 0;
}

void EffectsState::SetGlyphBrush(uint32_t shape, uint32_t size, float hardness, 
                                  float opacity)
{
    EA_ASSERT((mInstructionListSize + 5) <= kEffectInstructionListCapacity);
    mInstructionList[mInstructionListSize++].mU32 = kEISetGlyphBrush;
    mInstructionList[mInstructionListSize++].mU32 = shape;
    mInstructionList[mInstructionListSize++].mU32 = size;
    mInstructionList[mInstructionListSize++].mF32 = hardness;
    mInstructionList[mInstructionListSize++].mF32 = opacity;
}

void EffectsState::SetTargetImage(uint32_t image)
{
    EA_ASSERT((mInstructionListSize + 2) <= kEffectInstructionListCapacity);
    mInstructionList[mInstructionListSize++].mU32 = kEISetTargetImage;
    mInstructionList[mInstructionListSize++].mU32 = image;
}

void EffectsState::SetTargetMask(uint32_t mask)
{
    EA_ASSERT((mInstructionListSize + 2) <= kEffectInstructionListCapacity);
    mInstructionList[mInstructionListSize++].mU32 = kEISetTargetMask;
    mInstructionList[mInstructionListSize++].mU32 = mask;
}

void EffectsState::DrawGlyphSmearOutline()
{
    EA_ASSERT((mInstructionListSize + 1) <= kEffectInstructionListCapacity);
    mInstructionList[mInstructionListSize++].mU32 = kEIDrawGlyphSmearOutline;
}

void EffectsState::DrawGlyphBrushOutline()
{
    EA_ASSERT((mInstructionListSize + 1) <= kEffectInstructionListCapacity);
    mInstructionList[mInstructionListSize++].mU32 = kEIDrawGlyphBrushOutline;
}

void EffectsState::DrawGlyph()
{
    EA_ASSERT((mInstructionListSize + 1) <= kEffectInstructionListCapacity);
    mInstructionList[mInstructionListSize++].mU32 = kEIDrawGlyph;
}

void EffectsState::Clear()
{
    EA_ASSERT((mInstructionListSize + 1) <= kEffectInstructionListCapacity);
    mInstructionList[mInstructionListSize++].mU32 = kEIClear;
}

void EffectsState::ApplyCurve(uint32_t type, float strength)
{
    EA_ASSERT((mInstructionListSize + 3) <= kEffectInstructionListCapacity);
    mInstructionList[mInstructionListSize++].mU32 = kEIApplyCurve;
    mInstructionList[mInstructionListSize++].mU32 = type;
    mInstructionList[mInstructionListSize++].mF32 = strength;
}

void EffectsState::ApplyBoxBlur(float radius, float gain, uint32_t passCount)
{
    EA_ASSERT((mInstructionListSize + 4) <= kEffectInstructionListCapacity);
    mInstructionList[mInstructionListSize++].mU32 = kEIApplyBoxBlur;
    mInstructionList[mInstructionListSize++].mF32 = radius;
    mInstructionList[mInstructionListSize++].mF32 = gain;
    mInstructionList[mInstructionListSize++].mU32 = passCount;
}

void EffectsState::Merge()
{
    EA_ASSERT((mInstructionListSize + 1) <= kEffectInstructionListCapacity);
    mInstructionList[mInstructionListSize++].mU32 = kEIMerge;
}

void EffectsState::CallUser(uint32_t id)
{
    EA_ASSERT((mInstructionListSize + 2) <= kEffectInstructionListCapacity);
    mInstructionList[mInstructionListSize++].mU32 = kEICallUser;
    mInstructionList[mInstructionListSize++].mU32 = id;
}

///////////////////////////////////////////////////////////////////////////////
// EffectsProcessor
///////////////////////////////////////////////////////////////////////////////

void EffectsProcessor::DrawGlyph()
{
    SetCurrentGlyphState(mEffectsState.mGlyphSmooth ? kGlyphDrawnGray : kGlyphDrawnMono);  // This should rebuild the glyph only if not already built.

    #if EATEXT_USE_FREETYPE
        FT_GlyphSlot pGlyphSlot = mEffectsState.mpOutlineFont->mpFaceData->mpFTFace->glyph;
        EA_ASSERT(pGlyphSlot);

        const int32_t srcWidth = pGlyphSlot->bitmap.width;
    #else
        T2K* const pT2K = mEffectsState.mpOutlineFont->mpFFT2K;

        const int32_t srcWidth = pT2K->width;
    #endif

    if(srcWidth)
    {
        #if EATEXT_USE_FREETYPE
        const int32_t  srcHeight             = pGlyphSlot->bitmap.rows;
        const int32_t  xBearing              = pGlyphSlot->bitmap_left;
        const int32_t  yBearing              = pGlyphSlot->bitmap_top;
        const int32_t  nPitch                = pGlyphSlot->bitmap.pitch;
        const uint8_t* pBits                 = pGlyphSlot->bitmap.buffer;
        #else
        const int32_t  srcHeight             = pT2K->height;
        const int32_t  xBearing              = pT2K->fLeft26Dot6 >> 6;
        const int32_t  yBearing              = pT2K->fTop26Dot6 >> 6;
        const int32_t  nPitch                = pT2K->rowBytes;
        const uint8_t* pBits                 = pT2K->baseAddr;
        #endif

        const int32_t  destBufferGlyphL = (mEffectsState.mImagePenX + xBearing) + mEffectsState.mGlyphDX;
        const int32_t  destBufferGlyphT = (mEffectsState.mImagePenY - yBearing) + mEffectsState.mGlyphDY;
        const int32_t  destBufferGlyphR = destBufferGlyphL + srcWidth;
        const int32_t  destBufferGlyphB = destBufferGlyphT + srcHeight;
        const int32_t  height           = eastl::min_alt(srcHeight, (int32_t)(mEffectsState.mEffectsBitmaps.mFloatImage.mnHeight - destBufferGlyphT));
        const uint8_t* pSrc8Row         = pBits;
        const uint8_t* pSrc8RowEnd      = pSrc8Row + (height * nPitch);
        uint8_t*       pDest8Row        = mEffectsState.mEffectsBitmaps.mFloatImage.GetPixelPtrChecked(destBufferGlyphL, destBufferGlyphT); // The entire destination rect should always be valid.

        if(pDest8Row) // If the starting position is within mFloatImage... (else don't draw the glyph at all)
        {
            const int width = eastl::min_alt((int)srcWidth, (int)(mEffectsState.mEffectsBitmaps.mFloatImage.mnWidth - destBufferGlyphL));

            if(mEffectsState.mGlyphSmooth)
            {
                while(pSrc8Row < pSrc8RowEnd) // For each row...
                {
                    const uint8_t* pSrc8  = pSrc8Row;
                    uint8_t*       pDest8 = pDest8Row;

                    if(mEffectsState.mbFloatImageClear)       // This will always be so for at least the first glyph draw.
                        memcpy(pDest8, pSrc8, width);
                    else // Else we need to combine each pixel
                    {
                        const uint8_t* pSrc8End = pSrc8Row + width;

                        while(pSrc8 < pSrc8End) // For each pixel in the current row...
                        {
                            EA_ASSERT((pDest8 >= mEffectsState.mEffectsBitmaps.mFloatImage.mpData) && (pDest8 < (mEffectsState.mEffectsBitmaps.mFloatImage.mpData + (mEffectsState.mEffectsBitmaps.mFloatImage.mnWidth * mEffectsState.mEffectsBitmaps.mFloatImage.mnHeight))));

                            if(*pSrc8) // It will fairly often be that *pSrc is 0 (empty pixel), enough to make this check worthwhile.
                            {
                                if(*pSrc8 == 255)   // It will fairly often be that *pSrc is 255 (completely solid pixel).
                                    *pDest8 = 255;
                                else
                                {
                                    int32_t a = ((255 - *pSrc8) * (255 - *pDest8)) + 1; // Multiply src transparency * dest transparency. +1 to deal with roundoff error.
                                            a = ((a + (a >> 8)) >> 8);                  // Divide by 255, fixed point. This is a trick shifting version of this.
                                      *pDest8 = (uint8_t)(255 - a);                     // Set the destination to the new opacity (opacity => 255 - transparency).
                                }
                            }

                            ++pSrc8;
                            ++pDest8;
                        }
                    }

                    pSrc8Row  += nPitch;
                    pDest8Row += mEffectsState.mEffectsBitmaps.mFloatImage.mnStride;
                }
            }
            else
            {
                while(pSrc8Row < pSrc8RowEnd) // For each row...
                {
                    const uint8_t*  pSrc8       = pSrc8Row;
                    uint8_t*        pDest8      = pDest8Row;
                    const uint8_t*  pDest8End   = pDest8 + width;
                    uint32_t        nSourceMask = 0x00000080;

                    while(pDest8 < pDest8End) // For each pixel in the current row...
                    {
                        EA_ASSERT((pDest8 >= mEffectsState.mEffectsBitmaps.mFloatImage.mpData) && (pDest8 < (mEffectsState.mEffectsBitmaps.mFloatImage.mpData + (mEffectsState.mEffectsBitmaps.mFloatImage.mnWidth * mEffectsState.mEffectsBitmaps.mFloatImage.mnHeight))));

                        if(*pSrc8 & nSourceMask)        // Since all source pixels are completely opaque or completely transparent,
                            *pDest8 = 255;              // we simply copy them to the destination. There is nothing to modulate.

                        if((nSourceMask >>= 1) == 0)
                        {
                            ++pSrc8;
                            nSourceMask = 0x00000080;
                        }

                        ++pDest8;
                    }

                    pSrc8Row  += nPitch;
                    pDest8Row += mEffectsState.mEffectsBitmaps.mFloatImage.mnStride;
                }
            }
        }

        // Update the glyph bounds.
        if(mEffectsState.mActualGlyphLeft   > destBufferGlyphL)
           mEffectsState.mActualGlyphLeft   = destBufferGlyphL;
        if(mEffectsState.mActualGlyphTop    > destBufferGlyphT)
           mEffectsState.mActualGlyphTop    = destBufferGlyphT;
        if(mEffectsState.mActualGlyphRight  < destBufferGlyphR)
           mEffectsState.mActualGlyphRight  = destBufferGlyphR;
        if(mEffectsState.mActualGlyphBottom < destBufferGlyphB)
           mEffectsState.mActualGlyphBottom = destBufferGlyphB;

        mEffectsState.mbFloatImageClear = false;
    }
    else
    {
        if(mEffectsState.mActualGlyphLeft == kPosUnset)
        {
            mEffectsState.mActualGlyphLeft   = mEffectsState.mImagePenX;
            mEffectsState.mActualGlyphTop    = mEffectsState.mImagePenY;
            mEffectsState.mActualGlyphRight  = mEffectsState.mImagePenX;
            mEffectsState.mActualGlyphBottom = mEffectsState.mImagePenY;
        }
    }
}

void EffectsProcessor::DrawGlyphSmearOutline()
{
    SetCurrentGlyphState(mEffectsState.mGlyphSmooth ? kGlyphDrawnGray : kGlyphDrawnMono);  // This should rebuild the glyph only if not already built.
    BuildBrush(); // This should build the brush only if not already built.

    #if EATEXT_USE_FREETYPE
        FT_GlyphSlot pGlyphSlot = mEffectsState.mpOutlineFont->mpFaceData->mpFTFace->glyph;
        EA_ASSERT(pGlyphSlot);

        const int32_t srcWidth = pGlyphSlot->bitmap.width;
    #else
        T2K* const pT2K = mEffectsState.mpOutlineFont->mpFFT2K;

        const int32_t srcWidth = pT2K->width;
    #endif

    if(srcWidth)
    {
        #if EATEXT_USE_FREETYPE
        const int32_t  srcHeight             = pGlyphSlot->bitmap.rows;
        const int32_t  xBearing              = pGlyphSlot->bitmap_left;
        const int32_t  yBearing              = pGlyphSlot->bitmap_top;
        const int32_t  nPitch                = pGlyphSlot->bitmap.pitch;
        const uint8_t* pBits                 = pGlyphSlot->bitmap.buffer;
        #else
        const int32_t  srcHeight             = pT2K->height;
        const int32_t  xBearing              = pT2K->fLeft26Dot6 >> 6;
        const int32_t  yBearing              = pT2K->fTop26Dot6 >> 6;
        const int32_t  nPitch                = pT2K->rowBytes;
        const uint8_t* pBits                 = pT2K->baseAddr;
        #endif

        const int32_t destBufferGlyphBaseX  = (mEffectsState.mImagePenX + xBearing) + mEffectsState.mGlyphDX;
        const int32_t destBufferGlyphBaseY  = (mEffectsState.mImagePenY - yBearing) + mEffectsState.mGlyphDY;
        const int32_t destBufferGlyphL      = destBufferGlyphBaseX + (-(int32_t)mEffectsState.mGlyphBrushSize / 2);
        const int32_t destBufferGlyphT      = destBufferGlyphBaseY + (-(int32_t)mEffectsState.mGlyphBrushSize / 2);
        const int32_t destBufferGlyphR      = destBufferGlyphL + srcWidth  + mEffectsState.mGlyphBrushSize;
        const int32_t destBufferGlyphB      = destBufferGlyphT + srcHeight + mEffectsState.mGlyphBrushSize;

        // We don't clear mEffectsState.mEffectsBitmaps.mFloatImage, as we assume the user did a manual Clear on it previously. 
        for(EffectsState::BrushPixel* pBrushPixel = mEffectsState.mBrush; pBrushPixel->mDX != kBrushEnd; ++pBrushPixel) // For each pixel in the brush...
        {
            const int32_t nBrushAlpha = pBrushPixel->mAlpha;

            if(nBrushAlpha >= (int32_t)mEffectsState.mGlyphMinAlpha) // If this pixel of the brush has any opacity...
            {
                const int32_t  destBufferGlyphX = destBufferGlyphBaseX + pBrushPixel->mDX;
                const int32_t  destBufferGlyphY = destBufferGlyphBaseY + pBrushPixel->mDY;
                const int32_t  height           = eastl::min_alt(srcHeight, (int32_t)(mEffectsState.mEffectsBitmaps.mFloatImage.mnHeight - destBufferGlyphY));
                const uint8_t* pSrc8Row         = pBits;
                const uint8_t* pSrc8RowEnd      = pSrc8Row + (height * nPitch);
                uint8_t*       pDest8Row        = mEffectsState.mEffectsBitmaps.mFloatImage.GetPixelPtrChecked(destBufferGlyphX, destBufferGlyphY);

                if(pDest8Row) // If the starting position is within mFloatImage... (else don't draw the glyph at all)
                {
                    const int32_t width = eastl::min_alt((int32_t)srcWidth, (int32_t)(mEffectsState.mEffectsBitmaps.mFloatImage.mnWidth - destBufferGlyphX));

                    if(mEffectsState.mGlyphSmooth) // If the glyph data is 8 bpp (and thus directly matches mFloatImage) ...
                    {
                        while(pSrc8Row < pSrc8RowEnd) // For each row...
                        {
                            const uint8_t* pSrc8    = pSrc8Row;
                            const uint8_t* pSrc8End = pSrc8Row + width;
                            uint8_t*       pDest8   = pDest8Row;
                            int32_t        glyphAlpha;

                            while(pSrc8 < pSrc8End) // For each pixel in the current row...
                            {
                                // EA_ASSERT((pDest8 >= mEffectsState.mEffectsBitmaps.mFloatImage.mpData) && (pDest8 < (mEffectsState.mEffectsBitmaps.mFloatImage.mpData + (mEffectsState.mEffectsBitmaps.mFloatImage.mnWidth * mEffectsState.mEffectsBitmaps.mFloatImage.mnHeight))));

                                if(*pSrc8) // It will fairly often be that *pSrc is 0 (empty pixel), enough to make this check worthwhile.
                                {
                                    if(*pSrc8 == 255)               // It will fairly often be that *pSrc is 255 (completely solid pixel).
                                        glyphAlpha = nBrushAlpha;
                                    else if(nBrushAlpha == 255)     // Smaller brushes will be at least half solid.
                                        glyphAlpha = *pSrc8;
                                    else
                                    {
                                        glyphAlpha = (*pSrc8 * nBrushAlpha) + 1;                // Multiply glyph opacity * brush opacity. +1 to deal with roundoff error.
                                        glyphAlpha = ((glyphAlpha + (glyphAlpha >> 8)) >> 8);   // Divide by 255, fixed point. This is a trick shifting version of this.
                                    }

                                    int32_t a = ((255 - glyphAlpha) * (255 - *pDest8)) + 1;     // Multiply src transparency * dest transparency. +1 to deal with roundoff error.
                                            a = ((a + (a >> 8)) >> 8);                          // Divide by 255, fixed point. This is a trick shifting version of this.
                                    *pDest8   = (uint8_t)(255 - a);                             // Set the destination to the new opacity (opacity => 255 - transparency).
                                }

                                ++pSrc8;
                                ++pDest8;
                            }

                            pSrc8Row  += nPitch;
                            pDest8Row += mEffectsState.mEffectsBitmaps.mFloatImage.mnStride;
                        }
                    }
                    else // Else the glyph data is 1 bpp (and thus also bit packed)
                    {
                        while(pSrc8Row < pSrc8RowEnd) // For each row...
                        {
                            const uint8_t*  pSrc8       = pSrc8Row;
                            uint8_t*        pDest8      = pDest8Row;
                            const uint8_t*  pDest8End   = pDest8 + width;
                            uint32_t        nSourceMask = 0x00000080;

                            while(pDest8 < pDest8End) // For each pixel in the current row...
                            {
                                // EA_ASSERT((pDest8 >= mEffectsState.mEffectsBitmaps.mFloatImage.mpData) && (pDest8 < (mEffectsState.mEffectsBitmaps.mFloatImage.mpData + (mEffectsState.mEffectsBitmaps.mFloatImage.mnWidth * mEffectsState.mEffectsBitmaps.mFloatImage.mnHeight))));

                                if(*pSrc8 & nSourceMask)
                                {
                                    if(nBrushAlpha == 255)  // Smaller brushes will have a lot of 255 pixels, and solid brushes will have all 255 pixels.
                                        *pDest8 = 255;
                                    else
                                    {
                                        int32_t a = ((255 - nBrushAlpha) * (255 - *pDest8)) + 1;    // Multiply src transparency * dest transparency. +1 to deal with roundoff error.
                                                a = ((a + (a >> 8)) >> 8);                          // Divide by 255, fixed point. This is a trick shifting version of this.
                                        *pDest8   = (uint8_t)(255 - a);                             // Set the destination to the new opacity (opacity => 255 - transparency).
                                    }
                                }

                                if((nSourceMask >>= 1) == 0)
                                {
                                    ++pSrc8;
                                    nSourceMask = 0x00000080;
                                }

                                ++pDest8;
                            }

                            pSrc8Row  += nPitch;
                            pDest8Row += mEffectsState.mEffectsBitmaps.mFloatImage.mnStride;
                        }
                    }
                }
            }
        }

        // Update the glyph bounds.
        if(mEffectsState.mActualGlyphLeft   > destBufferGlyphL)
           mEffectsState.mActualGlyphLeft   = destBufferGlyphL;
        if(mEffectsState.mActualGlyphTop    > destBufferGlyphT)
           mEffectsState.mActualGlyphTop    = destBufferGlyphT;
        if(mEffectsState.mActualGlyphRight  < destBufferGlyphR)
           mEffectsState.mActualGlyphRight  = destBufferGlyphR;
        if(mEffectsState.mActualGlyphBottom < destBufferGlyphB)
           mEffectsState.mActualGlyphBottom = destBufferGlyphB;

        mEffectsState.mbFloatImageClear = false;
    }
    else
    {
        if(mEffectsState.mActualGlyphLeft == kPosUnset)
        {
            mEffectsState.mActualGlyphLeft   = mEffectsState.mImagePenX;
            mEffectsState.mActualGlyphTop    = mEffectsState.mImagePenY;
            mEffectsState.mActualGlyphRight  = mEffectsState.mImagePenX;
            mEffectsState.mActualGlyphBottom = mEffectsState.mImagePenY;
        }
    }
}

void EffectsProcessor::Execute(OutlineFont* pOutlineFont, GlyphId glyphId)
{
    // Reset the appropriate parts of our state
    mEffectsState.ResetParameters();
    mEffectsState.ResetExecution(pOutlineFont, glyphId);

    #if EATEXT_DEBUG
        bool bGlyphDrawn  = false;
        bool bGlyphCopied = false;
        mbDebugPrint = false;
    #endif

    // Possibly call the user plugin saying we are beginning.
    if(mpEffectsPlugin)
        mpEffectsPlugin->ProcessEffect(kEUIBegin, this, &mEffectsState, mpUserData);

    // Run a loop through the instruction list.
    const EIWord* const pEnd = mEffectsState.mInstructionList + mEffectsState.mInstructionListSize; 

    while(mEffectsState.mpCurrentInstruction != pEnd)
    {
        const uint32_t instruction = (mEffectsState.mpCurrentInstruction++)->mU32;

        switch(instruction)
        {
            ///////////////////////////////////////////////////////////////////
            // Drawing state
            ///////////////////////////////////////////////////////////////////
            case kEISetExpansion:
            {
                #if EATEXT_DEBUG
                    EA_ASSERT(!bGlyphDrawn);
                #endif
                mEffectsState.mRequiredGutterSpace = (mEffectsState.mpCurrentInstruction++)->mU32;
                mEffectsState.mMaxExpansion        = (mEffectsState.mpCurrentInstruction++)->mU32;
                break;
            }

            case kEISetGlyphMinAlpha:
            {
                mEffectsState.mGlyphMinAlpha = (mEffectsState.mpCurrentInstruction++)->mU32;
                break;
            }

            case kEISetGlyphColor:
            {
                mEffectsState.mGlyphColor = (mEffectsState.mpCurrentInstruction++)->mU32;
                if((mEffectsState.mGlyphColor & 0xff000000) == 0x00000000) // If the user specified no alpha...
                    mEffectsState.mGlyphColor |= 0xff000000;               // Assume full alpha.
                break;
            }

            case kEISetGlyphOffset:
            {
                mEffectsState.mGlyphDX = (mEffectsState.mpCurrentInstruction++)->mI32;
                mEffectsState.mGlyphDY = (mEffectsState.mpCurrentInstruction++)->mI32;
                break;
            }

            case kEISetGlyphHSpace:
            {
                mEffectsState.mGlyphLeftSpace  = (mEffectsState.mpCurrentInstruction++)->mI32;
                mEffectsState.mGlyphRightSpace = (mEffectsState.mpCurrentInstruction++)->mI32;
                break;
            }

            case kEISetGlyphVSpace:
            {
                mEffectsState.mGlyphTopSpace    = (mEffectsState.mpCurrentInstruction++)->mI32;
                mEffectsState.mGlyphBottomSpace = (mEffectsState.mpCurrentInstruction++)->mI32;
                break;
            }

            case kEISetGlyphSmooth:
            {
                mEffectsState.mGlyphSmooth = (mEffectsState.mpCurrentInstruction++)->mBool;
                break;
            }

            case kEISetGlyphBrush:
            {
                mEffectsState.mGlyphBrushShape    = (mEffectsState.mpCurrentInstruction++)->mU32;
                mEffectsState.mGlyphBrushSize     = (mEffectsState.mpCurrentInstruction++)->mU32;
                mEffectsState.mGlyphBrushHardness = (mEffectsState.mpCurrentInstruction++)->mF32;
                mEffectsState.mGlyphBrushOpacity  = (mEffectsState.mpCurrentInstruction++)->mF32;
                mEffectsState.mBrush[0].mDX       = kBrushEnd; // Set the brush as needing to be built.
                break;
            }

            case kEISetTargetImage:
            {
                mEffectsState.mTargetImage = (mEffectsState.mpCurrentInstruction++)->mU32;
                break;
            }

            case kEISetTargetMask:
            {
                mEffectsState.mTargetMask = (mEffectsState.mpCurrentInstruction++)->mU32;
                break;
            }


            ///////////////////////////////////////////////////////////////////
            // Glyph drawing actions
            ///////////////////////////////////////////////////////////////////
            case kEIDrawGlyphSmearOutline:
            {
                DrawGlyphSmearOutline();
                #if EATEXT_DEBUG
                    bGlyphDrawn = true;
                    if(mbDebugPrint)
                        DebugPrint();
                #endif
                break;
            }

            case kEIDrawGlyphBrushOutline:
            {
                DrawGlyphBrushOutline();
                #if EATEXT_DEBUG
                    bGlyphDrawn = true;
                    if(mbDebugPrint)
                        DebugPrint();
                #endif
                break;
            }

            case kEIDrawGlyph:
            {
                DrawGlyph();
                #if EATEXT_DEBUG
                    bGlyphDrawn = true;
                    if(mbDebugPrint)
                        DebugPrint();
                #endif
                break;
            }


            ///////////////////////////////////////////////////////////////////
            // Image actions
            ///////////////////////////////////////////////////////////////////
            case kEIClear:
            {
                Clear();
                #if EATEXT_DEBUG
                    if(mbDebugPrint)
                        DebugPrint();
                #endif
                break;
            }

            case kEIApplyCurve:
            {
                const uint32_t curveType = (mEffectsState.mpCurrentInstruction++)->mU32;
                const float    fStrength = (mEffectsState.mpCurrentInstruction++)->mF32;

                ApplyCurve(curveType, fStrength);
                #if EATEXT_DEBUG
                    if(mbDebugPrint)
                        DebugPrint();
                #endif
                break;
            }

            case kEIApplyBoxBlur:
            {
                const float    fRadius    = (mEffectsState.mpCurrentInstruction++)->mF32;
                const float    fGain      = (mEffectsState.mpCurrentInstruction++)->mF32;
                const uint32_t nPassCount = (mEffectsState.mpCurrentInstruction++)->mU32;

                ApplyBoxBlur(fRadius, fGain, nPassCount);
                #if EATEXT_DEBUG
                    if(mbDebugPrint)
                        DebugPrint();
                #endif
                break;
            }

            case kEIMerge:
            {
                Merge();
                #if EATEXT_DEBUG
                    bGlyphCopied = true;
                    if(mbDebugPrint)
                        DebugPrint();
                #endif
                break;
            }


            ///////////////////////////////////////////////////////////////////
            // User action
            ///////////////////////////////////////////////////////////////////
            case kEICallUser:
            {
                const uint32_t id = (mEffectsState.mpCurrentInstruction++)->mU32;

                if(mpEffectsPlugin)
                    mpEffectsPlugin->ProcessEffect(id, this, &mEffectsState, mpUserData);
                break;
            }

        } // switch

    } // while there are still instructions

    #if EATEXT_DEBUG
        EA_ASSERT((bGlyphDrawn && bGlyphCopied) || (mEffectsState.mInstructionListSize == 0)); // We expect that if there are instructions, they should do something. 
    #endif

    // Apply expansion
    if(mEffectsState.mGlyphExpansion > mEffectsState.mMaxExpansion)
       mEffectsState.mGlyphExpansion = mEffectsState.mMaxExpansion;
    mEffectsState.mActualGlyphLeft   -= mEffectsState.mGlyphExpansion;
    mEffectsState.mActualGlyphTop    -= mEffectsState.mGlyphExpansion;
    mEffectsState.mActualGlyphRight  += mEffectsState.mGlyphExpansion;
    mEffectsState.mActualGlyphBottom += mEffectsState.mGlyphExpansion;

    // Do some clipping.
    if(mEffectsState.mActualGlyphLeft < 0)
       mEffectsState.mActualGlyphLeft = 0;
    if(mEffectsState.mActualGlyphTop  < 0)
       mEffectsState.mActualGlyphTop  = 0;
    if(mEffectsState.mActualGlyphRight  >= mEffectsState.mEffectsBitmaps.mFloatImage.mnWidth)
       mEffectsState.mActualGlyphRight   = mEffectsState.mEffectsBitmaps.mFloatImage.mnWidth;
    if(mEffectsState.mActualGlyphBottom >= mEffectsState.mEffectsBitmaps.mFloatImage.mnHeight)
       mEffectsState.mActualGlyphBottom  = mEffectsState.mEffectsBitmaps.mFloatImage.mnHeight;

    // Calculate the new glyph position metrics.
    #if EATEXT_USE_FREETYPE
        FT_Face const pFace = mEffectsState.mpOutlineFont->mpFaceData->mpFTFace;
        EA_ASSERT(pFace && pFace->glyph);
        const float xAdvance = FFFixed26ToFloat(pFace->glyph->advance.x);

        //#if EATEXT_DEBUG
        //    EA_ASSERT(!bGlyphDrawn || pFace->glyph->WhatDoWeUseHereToTellThatItWasDrawn);
        //#endif
    #else
        T2K* const  pT2K     = mEffectsState.mpOutlineFont->mpFFT2K;
        const float xAdvance = pT2K->horizontalMetricsAreValid ? (pT2K->xAdvanceWidth16Dot16 * (1.f / 65536.f)) : 0.f;
    #endif

    mEffectsState.mGlyphMetrics.mfSizeX     = (float)(mEffectsState.mActualGlyphRight  - mEffectsState.mActualGlyphLeft);
    mEffectsState.mGlyphMetrics.mfSizeY     = (float)(mEffectsState.mActualGlyphBottom - mEffectsState.mActualGlyphTop);
    mEffectsState.mGlyphMetrics.mfHBearingX = (float)(mEffectsState.mActualGlyphLeft   - mEffectsState.mImagePenX);
    mEffectsState.mGlyphMetrics.mfHBearingY = (float)(mEffectsState.mImagePenY         - mEffectsState.mActualGlyphTop);
    mEffectsState.mGlyphMetrics.mfHAdvanceX = xAdvance;

    // Glyphs that have no initial size are deemed to be intentionally invisible and 
    // thus we don't apply any modifications to them. We may need to distinguish
    // between intentionally non-spacing glyphs (e.g. ZWG) and simply invisible 
    // glyphs (e.g. space). The latter have advance while the former do not.
    // We always apply the metrics changes for fixed-pitch fonts so they continue to
    // act as fixed-pitch.

    const bool bFixedPitch = (mEffectsState.mpOutlineFont->mFontDescription.mPitch == kPitchFixed);

    if((mEffectsState.mGlyphMetrics.mfSizeX != 0.f) || bFixedPitch)
    {
        // Non-advancing glyphs but non-zero width glyphs are presumed to be special 
        // glyphs such as diacritics, and so we don't want to modify their advance.
        if(mEffectsState.mGlyphMetrics.mfHAdvanceX != 0.f)
        {
            // Apply any explicit metrics modifiers applied by the user.
            // Account for mEffectsState.mGlyphLeftSpace (which may be zero).
            mEffectsState.mGlyphMetrics.mfHBearingX += mEffectsState.mGlyphLeftSpace;
            mEffectsState.mGlyphMetrics.mfHAdvanceX += mEffectsState.mGlyphLeftSpace;

            // Account for mEffectsState.mGlyphRightSpace (which may be zero).
            mEffectsState.mGlyphMetrics.mfHAdvanceX += mEffectsState.mGlyphRightSpace;
        }
    }

    // Do some sanity checks on the resulting metrics.
    #if EATEXT_DEBUG
        if(bGlyphDrawn)
        {
            EA_ASSERT(mEffectsState.mGlyphMetrics.mfSizeX     >= 0.f    &&
                      mEffectsState.mGlyphMetrics.mfSizeX     <  1000.f &&
                      mEffectsState.mGlyphMetrics.mfSizeY     >= 0.f    &&
                      mEffectsState.mGlyphMetrics.mfSizeY     <  1000.f &&
                      mEffectsState.mGlyphMetrics.mfHBearingX >= -100.f &&
                      mEffectsState.mGlyphMetrics.mfHBearingX <  1000.f &&
                      mEffectsState.mGlyphMetrics.mfHBearingY >= -100.f &&
                      mEffectsState.mGlyphMetrics.mfHBearingY <  1000.f &&
                      mEffectsState.mGlyphMetrics.mfHAdvanceX >=    0.f &&
                      mEffectsState.mGlyphMetrics.mfHAdvanceX <  1000.f);
        }
    #endif

    // Possibly call the user plugin saying that this glyph is done.
    if(mpEffectsPlugin)
        mpEffectsPlugin->ProcessEffect(kEUIEnd, this, &mEffectsState, mpUserData);

    // Free the glyph
    SetCurrentGlyphState(kGlyphNotDrawn);
}

EffectsProcessor::EffectsProcessor(EA::Allocator::ICoreAllocator* pCoreAllocator)
  : mpCoreAllocator(pCoreAllocator ? pCoreAllocator : EA::Text::GetAllocator()),
    mEffectsState(mpCoreAllocator),
    mpEffectsPlugin(NULL),
    mpUserData(NULL),
    mGlyphState(kGlyphNotDrawn)
{
    #if EATEXT_DEBUG
        mbDebugPrint = false;
    #endif
}

EffectsProcessor::~EffectsProcessor()
{
}

void EffectsProcessor::SetAllocator(Allocator::ICoreAllocator* pCoreAllocator)
{
    mpCoreAllocator = pCoreAllocator;
}

void EffectsProcessor::SetUserCallback(EffectsPlugin* pEffectsPlugin, void* pUserData)
{
    mpEffectsPlugin = pEffectsPlugin;
    mpUserData      = pUserData;
}

EffectsState* EffectsProcessor::GetEffectsState()
{
    return &mEffectsState;
}

void EffectsProcessor::BeginEffectBitmapsUse(void* pUser, EA::Allocator::ICoreAllocator* pAllocator)
{
    EffectsState::mEffectsBitmaps.BeginUse(pUser, pAllocator);
}

void EffectsProcessor::EndEffectBitmapsUse(void* pUser)
{
    EffectsState::mEffectsBitmaps.EndUse(pUser);
}

bool EffectsProcessor::IsEffectBitmapsInUse(void* pUser)
{
    return EffectsState::mEffectsBitmaps.IsInUse(pUser);
}

void EffectsProcessor::ResetEffectBitmaps()
{
    EffectsState::mEffectsBitmaps.Reset();
}

    #if EATEXT_DEBUG
    #endif
                #if EATEXT_DEBUG
                #endif
                #if EATEXT_DEBUG
                #endif
                #if EATEXT_DEBUG
                #endif
                #if EATEXT_DEBUG
                #endif
                #if EATEXT_DEBUG
                #endif
                #if EATEXT_DEBUG
                #endif
                #if EATEXT_DEBUG
                #endif
                #if EATEXT_DEBUG
                #endif
    #if EATEXT_DEBUG
    #endif
    #if EATEXT_USE_FREETYPE
    #endif
    #if EATEXT_DEBUG
    #endif

    #if EATEXT_USE_FREETYPE
    #endif
        #if EATEXT_USE_FREETYPE
        #endif

///////////////////////////////////////////////////////////////////////////////
// DrawGlyphBrushOutline
//
bool EffectsProcessor::SetCurrentGlyphState(GlyphState glyphState)
{
    bool bReturnValue = true;

    const GlyphState glyphStateCurrent = GetCurrentGlyphState();

    if(glyphStateCurrent != glyphState)
    {
        T2K* const pT2K = mEffectsState.mpOutlineFont->mpFFT2K;
        int        nFFError;

        if(pT2K->baseAddr)
        {
            T2K_PurgeMemory(pT2K, 1, &nFFError);
            pT2K->baseAddr = NULL;
        }

        if(glyphState != kGlyphNotDrawn)
        {
            const uint16 cmd = T2K_NAT_GRID_FIT | T2K_CODE_IS_GINDEX | T2K_SCAN_CONVERT | T2K_GRID_FIT;

            uint8 greyScaleLevel;

            if(glyphState == kGlyphDrawnGray)
                greyScaleLevel = GREY_SCALE_BITMAP_HIGH_QUALITY;
            else
            {
                T2K_RenderGlyph(pT2K, mEffectsState.mGlyphId, 0, 0, BLACK_AND_WHITE_BITMAP, cmd, &nFFError);
                T2K_PurgeMemory(pT2K, 1, &nFFError);
                greyScaleLevel = BLACK_AND_WHITE_BITMAP;
            }

            T2K_RenderGlyph(pT2K, mEffectsState.mGlyphId, 0, 0, greyScaleLevel, cmd, &nFFError);

            bReturnValue = (nFFError == 0);

            if(bReturnValue && (mEffectsState.mImagePenX == kPenUnset)) // If OK and if we haven't created mFloatImage/mBaseImage yet...
                SetupImages();
        }

        mGlyphState = glyphState;
    }

    return bReturnValue;
}

void EffectsProcessor::SetupImages()
{
    T2K* const pT2K = mEffectsState.mpOutlineFont->mpFFT2K;

    const int32_t srcWidth  = pT2K->width;
    const int32_t srcHeight = pT2K->height;
    const int32_t xBearing  = pT2K->fLeft26Dot6 >> 6;
    const int32_t yBearing  = pT2K->fTop26Dot6 >> 6;

    const int imageWidth  = srcWidth  + (mEffectsState.mRequiredGutterSpace * 2);
    const int imageHeight = srcHeight + (mEffectsState.mRequiredGutterSpace * 2);

    mEffectsState.mEffectsBitmaps.mFloatImage.SetSize(imageWidth, imageHeight);
    mEffectsState.mEffectsBitmaps.mFloatImage.Clear();
    mEffectsState.mbFloatImageClear = true;

    mEffectsState.mEffectsBitmaps.mBaseImage.SetSize(imageWidth, imageHeight);
    mEffectsState.mEffectsBitmaps.mBaseImage.Clear();
    mEffectsState.mbBaseImageClear = true;

    // Set the glyph dimensions to be a rect with impossible dimensions so they are reset during any compare.
    mEffectsState.mActualGlyphLeft = kPosUnset;
    mEffectsState.mActualGlyphTop  = kPosUnset;

    // Set pen position for this set of instructions.
    mEffectsState.mImagePenX = ((mEffectsState.mEffectsBitmaps.mBaseImage.mnWidth  / 2) - (srcWidth  / 2)) - xBearing;
    mEffectsState.mImagePenY = ((mEffectsState.mEffectsBitmaps.mBaseImage.mnHeight / 2) - (srcHeight / 2)) + yBearing;
}

void EffectsProcessor::ApplyCurve(uint32_t curveType, float /*fStrength*/)
{
    using namespace Effects;

    if(mEffectsState.mTargetImage == kETIFloat)
    {
        const uint8_t* pCurveSamples;

        if(curveType == kECTS)
            pCurveSamples = kSSamples;
        else if(curveType == kECTF)
            pCurveSamples = kFSamples;
        else // kECTJ
            pCurveSamples = kJSamples;

        uint8_t* pDstRow = mEffectsState.mEffectsBitmaps.mFloatImage.mpData;

        for(int y = 0, yEnd = mEffectsState.mEffectsBitmaps.mFloatImage.mnHeight; y < yEnd; y++)
        {
            for(int x = 0, xEnd = mEffectsState.mEffectsBitmaps.mFloatImage.mnWidth; x < xEnd; x++)
            {
                const int c = pDstRow[x];

                // We expect that a lot of pixels will be zero.
                // We make the assumption that pCurveSamples[0] is always zero, as it is for our j, s, f curves.
                // Thus we do nothing to c if it is already zero.
                if(c != 0) 
                {
                    const int   index  = c / kSampleRange;                                      // Convert 0-255 range to 0-31 range.
                    const float fValue = (c - (index * kSampleRange)) * kOneDivSampleCount;     // fValue is in the range of [0, 1).
                    const float fSlope = (float)(pCurveSamples[index + 1] - pCurveSamples[index]);

                    pDstRow[x] = (uint8_t)(unsigned)RoundToInt32(pCurveSamples[index] + (fValue * fSlope));
                }
            }

            pDstRow += mEffectsState.mEffectsBitmaps.mFloatImage.mnStride;
        }
    }
}

///////////////////////////////////////////////////////////////////////////////
// BuildBrush
//
// Consult the 'EATextEffects Brushes.png' file in the EAText documentation
// for a picture of these brushes.
//
void EffectsProcessor::BuildBrush()
{
    if(mEffectsState.mBrush[0].mDX == kBrushEnd) // If the brush is empty (not built)...
    {
        int   n = 0;
        int   nBrushSize = (mEffectsState.mGlyphBrushSize <= kEffectMaxBrushSize) ? (int)mEffectsState.mGlyphBrushSize : (int)kEffectMaxBrushSize;
        float fOpacity = mEffectsState.mGlyphBrushOpacity;
        int   x, y, yBegin, yEnd;

        // If the brush is a small round brush (which is square) or any kind of square brush then we do a simple 2D loop.
        if((mEffectsState.mGlyphBrushSize <= 4) || (mEffectsState.mGlyphBrushShape == kBSSquare))
        {
            for(yBegin = -nBrushSize / 2, y = yBegin, yEnd = yBegin + nBrushSize; y < yEnd; ++y)
            {
                for(x = yBegin; x < yEnd; ++x, ++n) // We intentionally use x = yBegin and x < yEnd. This is because x and y are symmetrical about 0.
                {
                    mEffectsState.mBrush[n].mDX    = (int8_t)x;
                    mEffectsState.mBrush[n].mDY    = (int8_t)y;
                    mEffectsState.mBrush[n].mAlpha = 255;
                }
            }

            if(mEffectsState.mGlyphBrushShape == kBSRound)
            {
                if(mEffectsState.mGlyphBrushSize == 3) // Size 3 round brushes are square but have just a tad of alpha at the four corners.
                {
                    mEffectsState.mBrush[0].mAlpha = 
                    mEffectsState.mBrush[2].mAlpha = 
                    mEffectsState.mBrush[6].mAlpha = 
                    mEffectsState.mBrush[8].mAlpha = (int8_t)(255 * mEffectsState.mGlyphBrushHardness);
                }
                else if(mEffectsState.mGlyphBrushSize == 4) // Size 4 round brushes are square but are absent at the four corners.
                {
                    mEffectsState.mBrush[ 0].mAlpha = 
                    mEffectsState.mBrush[ 3].mAlpha = 
                    mEffectsState.mBrush[12].mAlpha = 
                    mEffectsState.mBrush[15].mAlpha = 0;
                }
            }
            else
            {
                // We follow the convention that a square brush is not hard simply contributes to opacity.
                fOpacity = mEffectsState.mGlyphBrushOpacity * mEffectsState.mGlyphBrushHardness;
            }
        }
        else
        {
            // In this case we have size 5+ round brushes. These are uncommon, and we take a little more time to build them.
            const float fInverseRadiusSquared = 1.f / /*sqrtf*/(((float)nBrushSize / 2) * ((float)nBrushSize / 2));

            for(yBegin = -nBrushSize / 2, y = yBegin, yEnd = yBegin + nBrushSize; y < yEnd; ++y)
            {
                for(x = yBegin; x < yEnd; ++x) // We intentionally use x = yBegin and x < yEnd. We can do this because x and y are symmetrical about 0.
                {
                    const float fDistanceFromCenterSquared = /*sqrtf*/((float)(y * y) + (float)(x * x));
                    const float fClosenessToCenter         = 1.f - (fDistanceFromCenterSquared * fInverseRadiusSquared);
                    const float fAlpha                     = (fClosenessToCenter * (mEffectsState.mGlyphBrushHardness * 255));

                    //if(fAlpha > 0)
                    {
                        mEffectsState.mBrush[n].mDX    = (int8_t)x;
                        mEffectsState.mBrush[n].mDY    = (int8_t)y;
                        //mEffectsState.mBrush[n].mAlpha = (int8_t)fAlpha;
                        mEffectsState.mBrush[n].mAlpha = (int8_t)fmaxf(fAlpha, 0.f);
                        ++n;
                    }
                }
            }
        }

        // Possibly apply the opacity setting.
        if(fOpacity != 1.f)
        {
            for(int i = 0; i < n; i++)
                mEffectsState.mBrush[i].mAlpha = (int8_t)(mEffectsState.mBrush[i].mAlpha * fOpacity);
        }

        // Set the end indicator, which tells where the end of the brush data is.
        mEffectsState.mBrush[n].mDX = kBrushEnd;
    }
}


void EffectsProcessor::DrawGlyphBrushOutline()
{
    // What we want to do here is implement a span list-based renderer, 
    // at least for glyphs that are >= size 20 (at 96 dpi). For the 
    // time being, we revert to a slower smear-based draw.
    DrawGlyphSmearOutline();
}

    #if EATEXT_USE_FREETYPE
    #endif
        #if EATEXT_USE_FREETYPE
        #endif

///////////////////////////////////////////////////////////////////////////////
// GetCurrentGlyphState
//
EffectsProcessor::GlyphState EffectsProcessor::GetCurrentGlyphState() const
{
    return mGlyphState;
}

            #if EATEXT_USE_FREETYPE
            #endif

    #if EATEXT_USE_FREETYPE
    #endif

///////////////////////////////////////////////////////////////////////////////
// Clear
//
void EffectsProcessor::Clear()
{
    if(mEffectsState.mTargetImage == kETIFloat)
    {
        mEffectsState.mEffectsBitmaps.mFloatImage.Clear();
        mEffectsState.mbFloatImageClear = true;
    }
    else
    {
        mEffectsState.mEffectsBitmaps.mBaseImage.Clear();
        mEffectsState.mbBaseImageClear = true;
    }
}

///////////////////////////////////////////////////////////////////////////////
// ApplyBoxBlur
//
// Box blur info:
//     http://www.gamasutra.com/features/20010209/evans_01.htm
//
// Gaussian blur info:
//     http://en.wikipedia.org/wiki/Gaussian_blur
//     http://ciri.be/blog/?p=14
// 
void EffectsProcessor::ApplyBoxBlur(float fRadius, float gain, uint32_t passCount)
{
    using namespace Effects;

    if(mEffectsState.mTargetImage == kETIFloat)
    {
        // We skip blurring if the image is empty partly for performance, but more important so that the glyph 
        // metrics calculations aren't modified. A blurred empty glyph is still empty, and we should know that.
        if(!mEffectsState.mbFloatImageClear)
        {
            const int   nRadius = RoundToInt32(fRadius); // We don't currently have a means to implement a fractional radius.
            const float mul     = (gain / (((nRadius * 2) + 1) * ((nRadius * 2) + 1)));
            const int   srcW    = mEffectsState.mEffectsBitmaps.mFloatImage.mnWidth;          // To do: Reduce the blur bounds to include just the used sub-area of mFloatImage.
            const int   srcH    = mEffectsState.mEffectsBitmaps.mFloatImage.mnHeight;
            int         x, y;

            mEffectsState.mEffectsBitmaps.mBlurPrecalcSumImage.SetSize(srcW, srcH);
            mEffectsState.mEffectsBitmaps.mBlurPrecalcSumImage.Clear();

            for(uint32_t i = 0; i < passCount; ++i)
            {
                // We do the common optimization of generating a sum precalculation.
                uint8_t*  pSrcRow8     = mEffectsState.mEffectsBitmaps.mFloatImage.mpData;
                uint8_t*  pSrcRow8End  = mEffectsState.mEffectsBitmaps.mFloatImage.mpData + (mEffectsState.mEffectsBitmaps.mFloatImage.mnHeight * mEffectsState.mEffectsBitmaps.mFloatImage.mnStride);
                uint32_t* pDestRow32   = mEffectsState.mEffectsBitmaps.mBlurPrecalcSumImage.mpData;
                uint8_t*  pDestRow8    = mEffectsState.mEffectsBitmaps.mFloatImage.mpData;

                // Generate the precalc buffer.
                EA_ASSERT((mEffectsState.mEffectsBitmaps.mBlurPrecalcSumImage.mnStride) == mEffectsState.mEffectsBitmaps.mBlurPrecalcSumImage.mnWidth * 4); // The code below assumes that (pixel stride == pixel width).

                while(pSrcRow8 < pSrcRow8End)
                {
                    const uint8_t* pSrc8    = pSrcRow8;
                    const uint8_t* pSrc8End = pSrcRow8 + mEffectsState.mEffectsBitmaps.mFloatImage.mnWidth;
                    uint32_t*      pDest32  = pDestRow32;

                    while(pSrc8 < pSrc8End)
                    {
                        uint32_t sum = *pSrc8;

                        if(pSrc8 > pSrcRow8) // If the x position > 0...
                        {
                            //EA_ASSERT((pDest32 - 1) >= mEffectsState.mEffectsBitmaps.mBlurPrecalcSumImage.mpData);
                            sum += pDest32[-1];
                        }

                        if(pSrcRow8 > pDestRow8) // If the y position > 0...
                        {
                            //EA_ASSERT((pDest32 - srcW) >= mEffectsState.mEffectsBitmaps.mBlurPrecalcSumImage.mpData);
                            sum += pDest32[-srcW];

                            if(pSrc8 > pSrcRow8) // If the x position > 0...
                            {
                                //EA_ASSERT((pDest32 - srcW - 1) >= mEffectsState.mEffectsBitmaps.mBlurPrecalcSumImage.mpData);
                                sum -= pDest32[-srcW - 1];
                            }
                        }

                        ++pSrc8;
                        *pDest32++ = sum;
                    }

                    pSrcRow8   += mEffectsState.mEffectsBitmaps.mFloatImage.mnStride / sizeof(uint8_t);
                    pDestRow32 += mEffectsState.mEffectsBitmaps.mBlurPrecalcSumImage.mnStride / sizeof(uint32_t);
                }


                // Write the blurred image into mEffectsState.mEffectsBitmaps.mFloatImage over its previous image.
                // mEffectsState.mEffectsBitmaps.mFloatImage.Clear();      We will be overwriting every non-zero pixel, so it's redundant to clear.
                // mEffectsState.mbFloatImageClear = true; Pointless to do this because we will write on it below.
                y = 0;

                while(pDestRow8 < pSrcRow8End)
                {
                    uint8_t*       pDest8    = pDestRow8;
                    const uint8_t* pDest8End = pDestRow8 + mEffectsState.mEffectsBitmaps.mFloatImage.mnWidth;
                    x = 0;

                    while(pDest8 < pDest8End)
                    {
                        const int   br    = mEffectsState.mEffectsBitmaps.mBlurPrecalcSumImage.GetPixelClamped(x + nRadius,     y + nRadius    );
                        const int   tl    = mEffectsState.mEffectsBitmaps.mBlurPrecalcSumImage.GetPixelClamped(x - nRadius - 1, y - nRadius - 1);
                        const int   bl    = mEffectsState.mEffectsBitmaps.mBlurPrecalcSumImage.GetPixelClamped(x - nRadius - 1, y + nRadius    );
                        const int   tr    = mEffectsState.mEffectsBitmaps.mBlurPrecalcSumImage.GetPixelClamped(x + nRadius,     y - nRadius - 1);
                        const int   sum   = +br +tl -bl -tr; 
                        const float fVal  = (sum * mul);
                        const int   iVal  = RoundToInt32(fVal);

                        *pDest8++ = (uint8_t)((iVal < 256) ? iVal : 255);
                        ++x;
                    }

                    pDestRow8 += mEffectsState.mEffectsBitmaps.mFloatImage.mnStride / sizeof(uint8_t);
                    ++y;
                }
            }

            // Adjust the actual glyph metrics based on the blur parameters. 
            // We probably need to do a more involved calculation whereby we
            // look at the pixel data and compare to mGlyphMinAlpha instead of 
            // trying to calculate the bounds.
            const int32_t expansion = (int32_t)(fRadius * (gain / 2) * (float)(int32_t)passCount); // We may need to tweak this calculation; it's a 'guesstimate.'
            mEffectsState.mGlyphExpansion += expansion;
        }
    }
    else // (mEffectsState.mTargetImage == kETIBase)
    {
        // We don't yet support applying this to the ARGB dest image, though really 
        // it isn't very hard to implement. It's just a matter of priorities.
        EA_FAIL_MSG("EffectsProcessor::ApplyBoxBlur: Not supported.");
    }
}


///////////////////////////////////////////////////////////////////////////////
// Merge
//
// We blend the source 8 bit alphamap to the destination 32 bit ARGB pixmap.
//
void EffectsProcessor::Merge()
{
    using namespace Effects;

    EA_ASSERT(((mEffectsState.mEffectsBitmaps.mBaseImage.mnWidth  >= mEffectsState.mEffectsBitmaps.mFloatImage.mnWidth) && 
               (mEffectsState.mEffectsBitmaps.mBaseImage.mnHeight >= mEffectsState.mEffectsBitmaps.mFloatImage.mnHeight)) && mEffectsState.mEffectsBitmaps.mFloatImage.mpData && mEffectsState.mEffectsBitmaps.mBaseImage.mpData);

    const uint32_t cAlpha       = (mEffectsState.mGlyphColor & 0xff000000) >> 24;
    const uint32_t cSolid       = mEffectsState.mGlyphColor | 0xff000000;
    const uint32_t cTransparent = mEffectsState.mGlyphColor & 0x00ffffff;
    const uint8_t* pSrcRow8     = mEffectsState.mEffectsBitmaps.mFloatImage.mpData;
    const uint8_t* pSrcRow8End  = mEffectsState.mEffectsBitmaps.mFloatImage.mpData + (mEffectsState.mEffectsBitmaps.mFloatImage.mnHeight * mEffectsState.mEffectsBitmaps.mFloatImage.mnStride);
    uint32_t*      pDestRow32   = mEffectsState.mEffectsBitmaps.mBaseImage.mpData;

    while(pSrcRow8 < pSrcRow8End)
    {
        const uint8_t* pSrc8    = pSrcRow8;
        const uint8_t* pSrc8End = pSrcRow8 + mEffectsState.mEffectsBitmaps.mFloatImage.mnWidth;
        uint32_t*      pDest32  = pDestRow32;

        while(pSrc8 < pSrc8End)
        {
            int32_t aSrc;

            // If source color alpha == 0xff then just overwrite the dest with the source color (cSolid).
            // If source color alpha != 0xff then multiply the source color alpha with the source glyph alpha at the given pixel.
            if(cAlpha == 0xff)  // This will often be so with plain glyph draws.
                aSrc = *pSrc8;
            else
            {   // The following implements (aSrc = *pSrc8 * cAlpha), where the values are [0-255] and represent fractions from [0.0-1.0]
                aSrc = ((*pSrc8 * cAlpha) + 1);         // Multiply glyph opacity * brush opacity. +1 to deal with roundoff error.
                aSrc = ((aSrc + (aSrc >> 8)) >> 8);     // Divide by 255, fixed point. This is a trick shifting version of this.
            }

            if(aSrc == 255)         // This will often be so for a lot of the pixels in a glyph.
                *pDest32 = cSolid;
            else if(aSrc != 0)
            {
                const uint32_t argbSrc = ((uint32_t)aSrc << 24) | cTransparent;

                if(*pDest32)    // If the dest has anything on it... do a combine.
                    *pDest32 = CombineColors(argbSrc, *pDest32);
                else            // Else just do a copy.
                    *pDest32 = argbSrc;
            }

            ++pSrc8;
            ++pDest32;
        }

        pSrcRow8   += mEffectsState.mEffectsBitmaps.mFloatImage.mnStride  / sizeof(uint8_t);
        pDestRow32 += mEffectsState.mEffectsBitmaps.mBaseImage.mnStride / sizeof(uint32_t);
    }

    mEffectsState.mbBaseImageClear = mEffectsState.mbFloatImageClear;  // If SrcImage is clear then so will DestImage be.
}

///////////////////////////////////////////////////////////////////////////////
// AdjustFontMetrics
//
// Must be called right after rendering a glyph. This is because we use the
// results of a glyph render to calculate the metrics. 
//
void EffectsProcessor::AdjustFontMetrics(FontMetrics& fontMetrics)
{
    // If we haven't executed yet, we run though just the instructions we 
    // need to tell the font metrics.
    if(mEffectsState.mpCurrentInstruction == mEffectsState.mInstructionList)
    {
        for(const EIWord* pWord = mEffectsState.mInstructionList; pWord < mEffectsState.mInstructionList + mEffectsState.mInstructionListSize; )
        {
            const uint32_t instruction = (pWord++)->mU32;

            switch(instruction)
            {
                case kEISetGlyphHSpace:
                    mEffectsState.mGlyphLeftSpace  = (pWord++)->mI32;
                    mEffectsState.mGlyphRightSpace = (pWord++)->mI32;
                    break;

                case kEISetGlyphVSpace:
                    mEffectsState.mGlyphTopSpace    = (pWord++)->mI32;
                    mEffectsState.mGlyphBottomSpace = (pWord++)->mI32;
                    break;

                case kEISetGlyphBrush:          // These instructions have four arguments.
                    ++pWord;
                    // Fall through

                case kEIApplyBoxBlur:           // These instructions have three arguments.
                    ++pWord;
                    // Fall through

                case kEISetExpansion:
                case kEISetGlyphOffset:         // These instructions have two arguments.
                case kEIApplyCurve:
                    ++pWord;
                    // Fall through

                case kEISetGlyphMinAlpha:       // These instructions have one argument.
                case kEISetGlyphColor:
                case kEISetGlyphSmooth:
                case kEISetTargetImage:
                case kEISetTargetMask:
                case kEICallUser:
                    ++pWord;
                    // Fall through

                case kEIDrawGlyphSmearOutline:  // These instructions have no arguments.
                case kEIDrawGlyphBrushOutline:
                case kEIDrawGlyph:
                case kEIClear:
                case kEIMerge:
                    break;
            }
        }
    }

    // Leave fontMetrics.mfSize alone. It does not explicitly refer to any specific pixel metric.
    // Leave fontMetrics.mPitch alone. It is unaffected by this.
    fontMetrics.mfHAdvanceXMax      += mEffectsState.mGlyphLeftSpace + mEffectsState.mGlyphRightSpace;
    // Leave fontMetrics.mfVAdvanceYMax alone. We don't currently support vertical metrics.
    fontMetrics.mfAscent            += mEffectsState.mGlyphTopSpace;
    fontMetrics.mfDescent           -= mEffectsState.mGlyphBottomSpace;
    // Leave mfLeading alone. It is unaffected by this.
    fontMetrics.mfBaseline          += mEffectsState.mGlyphTopSpace;
    fontMetrics.mfLineHeight        = fontMetrics.mfBaseline - fontMetrics.mfDescent;
    fontMetrics.mfXHeight           += mEffectsState.mGlyphTopSpace;
    fontMetrics.mfCapsHeight        += mEffectsState.mGlyphTopSpace;
    fontMetrics.mfUnderlinePosition -= mEffectsState.mGlyphBottomSpace;
    // Leave fontMetrics.mfUnderlineThickness alone.
    // Leave fontMetrics.fontMetrics.mfLinethroughPosition alone.
    // Leave fontMetrics.mfLinethroughThickness alone.
    fontMetrics.mfOverlinePosition  += mEffectsState.mGlyphTopSpace;
    // Leave fontMetrics.mfOverlineThickness alone.
}

#if EATEXT_DEBUG
    void EffectsProcessor::DebugPrint()
    {
        char filePath[64];

        sprintf(filePath, "C:\\temp\\glyph\\SrcImage_%u.ppm", mEffectsState.mpCurrentInstruction - mEffectsState.mInstructionList);
        mEffectsState.mEffectsBitmaps.mFloatImage.WritePPMFile(filePath, 0x00);

        sprintf(filePath, "C:\\temp\\glyph\\DestImage_%u.ppm", mEffectsState.mpCurrentInstruction - mEffectsState.mInstructionList);
        mEffectsState.mEffectsBitmaps.mBaseImage.WritePPMFile(filePath, 0xff000000);
    }
#endif

} // namespace Text

} // namespace EA

// Undefine values defined earlier.
#undef FFFixed16ToFloat
#undef FFFixed26ToFloat

///////////////////////////////////////////////////////////////////////////////
// EATextFont.cpp
//
// By Paul Pedriana - 2004
//
///////////////////////////////////////////////////////////////////////////////

#include <EAText/EATextFont.h>
#include <EAText/internal/EATextCoreAllocatorNew.h>
#include <EAStdC/EAString.h>
using namespace EA::StdC;
#include <coreallocator/icoreallocator_interface.h>
#include <coreallocator/icoreallocatormacros.h>
#include EA_ASSERT_HEADER
#include <stddef.h>
#include <string.h>
#include <math.h>

namespace EA
{

namespace Text
{

///////////////////////////////////////////////////////////////////////////////
// FontDescription
///////////////////////////////////////////////////////////////////////////////

bool FontDescription::operator==(const FontDescription& fd) const
{
    return  (mfSize   == fd.mfSize) &&
            (mStyle   == fd.mStyle) &&
            (mfWeight == fd.mfWeight) &&
            (mSmooth  == fd.mSmooth) &&
            (Stricmp(mFamily, fd.mFamily) == 0) &&
            (mEffect  == fd.mEffect);

    // We currently leave out the following, which isn't entirely correct, but is
    // more efficient. It turns out that we can leave these out very often because
    // the above entities will already uniquely identify the font in most cases.
    //    float     mfStretch;
    //    Pitch     mPitch;
    //    Variant   mVariant;
    //    float     mfEffectX;
    //    float     mfEffectY;
    //    Color     mEffectBaseColor;
    //    Color     mEffectColor;
    //    Color     mHighLightColor;
}

///////////////////////////////////////////////////////////////////////////////
// Font
///////////////////////////////////////////////////////////////////////////////

Font::Font(Allocator::ICoreAllocator* pCoreAllocator)
  : mpCoreAllocator(pCoreAllocator ? pCoreAllocator : EA::Text::GetAllocator()),
    mpUserData(NULL),
    mpStream(NULL),
    mReplacementGlyphId(0), // Will be set to something else later.
    mSupportedScriptSet(),
    mRefCount(0)
{
    // Empty
}

Font::Font(const Font& font)
{
    operator=(font);
}

Font& Font::operator=(const Font&)
{
    EA_FAIL(); // This is not yet supported.
    return *this;
}

Font::~Font()
{
    // Empty
}

void Font::SetAllocator(Allocator::ICoreAllocator* pCoreAllocator)
{
    mpCoreAllocator = pCoreAllocator;
}

int Font::AddRef()
{
    EA_ASSERT(mRefCount < 50000); // Sanity check.
    return ++mRefCount;
}

int Font::Release()
{
    #if EATEXT_THREAD_SAFETY_ENABLED
        int32_t rc = mRefCount.Decrement();
        if(rc)
            return rc;
    #else
        if(mRefCount > 1)
            return --mRefCount;
    #endif

    if(mpCoreAllocator)
        CORE_DELETE(mpCoreAllocator, this);

    return 0;
}

void Font::SetOption(int32_t /*option*/, int32_t /*value*/)
{
    // Currently we do nothing.
}

void* Font::GetUserData() const
{
    // Intentionally not thread safe.
    return mpUserData;
}

void Font::SetUserData(void* pUserData)
{
    // Intentionally not thread safe.
    mpUserData = pUserData;
}

IO::IStream* Font::GetStream()
{
    return mpStream;
}

void Font::SetupSupportedScriptSet()
{
    mSupportedScriptSet.reset();

    // kScriptCommon includes punctuation, spaces, control characters, symbols, etc.
    // Every font will support at least some common script characters. But almost no
    // font will support all of them.
    mSupportedScriptSet.set((size_t)kScriptCommon);

    if(IsCharSupported(0x0621, kScriptUnknown) && IsCharSupported(0x0641, kScriptUnknown))
        mSupportedScriptSet.set(kScriptArabic);

    if(IsCharSupported(0x0401, kScriptUnknown) && IsCharSupported(0x0414, kScriptUnknown))
        mSupportedScriptSet.set(kScriptCyrillic);

    if(IsCharSupported(0x0909, kScriptUnknown) && IsCharSupported(0x092A, kScriptUnknown))
        mSupportedScriptSet.set(kScriptDevanagari);

    if(IsCharSupported(0x0391, kScriptUnknown) && IsCharSupported(0x03B8, kScriptUnknown))
        mSupportedScriptSet.set(kScriptGreek);

    if(IsCharSupported(0x70A7, kScriptUnknown) && IsCharSupported(0x7535, kScriptUnknown))   // <-- These test characters need to be revised.
        mSupportedScriptSet.set(kScriptHan);

    if(IsCharSupported(0xC2B9, kScriptUnknown) && IsCharSupported(0xC9D1, kScriptUnknown))
        mSupportedScriptSet.set(kScriptHangul);

    if(IsCharSupported(0x05D0, kScriptUnknown) && IsCharSupported(0x05E2, kScriptUnknown))
        mSupportedScriptSet.set(kScriptHebrew);

    if(IsCharSupported(0x3061, kScriptUnknown) && IsCharSupported(0x3078, kScriptUnknown))
        mSupportedScriptSet.set(kScriptHiragana);

    if(IsCharSupported(0x30A4, kScriptUnknown) && IsCharSupported(0x30EE, kScriptUnknown))
        mSupportedScriptSet.set(kScriptKatakana);

    if(IsCharSupported(0x0041, kScriptUnknown) && IsCharSupported(0x007A, kScriptUnknown))
        mSupportedScriptSet.set(kScriptLatin);

    if(IsCharSupported(0x0E01, kScriptUnknown) && IsCharSupported(0x0E2C, kScriptUnknown))
        mSupportedScriptSet.set(kScriptThai);
}

} // namespace Text

} // namespace EA

///////////////////////////////////////////////////////////////////////////////
// EATextFontServer.cpp
//
// By Paul Pedriana - 2004
//
///////////////////////////////////////////////////////////////////////////////

#include <EAText/EATextFontServer.h>
#include <EAText/EATextOutlineFont.h>
#include <EAText/EATextBmpFont.h>
#include <EAText/EATextPolygonFont.h>
#include <EAText/EATextScript.h>
#include <EAText/internal/EATextStream.h>
#include <EAStdC/EAString.h>
#include <EAStdC/EATextUtil.h>
using namespace EA::StdC;
#include <coreallocator/icoreallocatormacros.h>
#include <EAIO/EAStream.h>
#include <EAIO/PathString.h>
#include <EAIO/EAFileBase.h>
#include <EAIO/EAFileDirectory.h>
#include <EAIO/EAFileStream.h>
#include <EAIO/EAStreamMemory.h>
#include <EAIO/FnEncode.h>
#include <EASTL/fixed_string.h>
#include <EASTL/algorithm.h>
#include EA_ASSERT_HEADER
#include <stddef.h>
#include <string.h>
#include <math.h>

#if EATEXT_USE_FREETYPE
    #include <ft2build.h>
    #include FT_FREETYPE_H  // #include <freetype/freetype.h>
    #include FT_SIZES_H     // #include <freetype/ftsizes.h>
#endif

namespace EA
{
namespace Text
{

#if EATEXT_USE_FREETYPE
    extern volatile FT_Library gFTLibrary;
#endif

#if EATEXT_EMBEDDED_BACKUP_FONT_ENABLED
    // Here we #include an embedded TrueType font which is located inside 
    // a .inl file and which is declared as a C char array like this:
    //   const unsigned char pTrueTypeFont[] = { 0x23, 0xa2, ... }; 
    #include "internal/EmbeddedFont.inl"
#endif

EATEXT_API uint32_t GetSystemFontDirectory(FilePathChar* pFontDirectory, uint32_t nFontDirectoryCapacity)
{
        // To consider: Pick a directory to use for the given platform.
        EA_UNUSED(nFontDirectoryCapacity);
        if(pFontDirectory)
            pFontDirectory[0] = 0;
        return 0;
}

EATEXT_API FontType GetFontTypeFromFilePath(const FilePathChar* pFontFilePath)
{
    const FilePathChar* const pExtension = EA::IO::Path::GetFileExtension(pFontFilePath);

    if(Stricmp(pExtension, EATEXT_FILE_PATH_CHAR(".bmpFont")) == 0)
        return kFontTypeBitmap;

    if(Stricmp(pExtension, EATEXT_FILE_PATH_CHAR(".polygonFont")) == 0)
        return kFontTypePolygon;

    // We could conceivably check for specific types such as .tt?, .otf.
    return kFontTypeOutline;
}

#ifdef EATEXT_FONT_SERVER_ENABLED

///////////////////////////////////////////////////////////////////////////////
// FontServer
///////////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
// FontServer::~FaceSource
//
bool FontServer::AddFaceSource(FaceSource& faceSource, FontDescription* pFontDescription)
{
	#if EATEXT_THREAD_SAFETY_ENABLED
		EA::Thread::AutoFutex autoMutex(mMutex);
	#endif

    bool bReturnValue = false;

    eastl::fixed_string<Char, 48> sFamily(faceSource.mFontDescription.mFamily);

    EA_ASSERT_FORMATTED(sFamily.length() < kFamilyNameCapacity, ("FontServer: Family name (%ls) is too long; max supported length is %d.", faceSource.mFontDescription.mFamily, (int)kFamilyNameCapacity - 1));
    if(sFamily.length() < kFamilyNameCapacity) // If the name is not too long...
    {
        sFamily.make_lower();
        FaceMap::iterator it = mFaceMap.find_as(sFamily.c_str());

        if(it == mFaceMap.end()) // If this family doesn't already have an entry... create one.
        {
            Face face(mpCoreAllocator);
            EA::StdC::Strlcpy(face.mFamily, sFamily.c_str(), kFamilyNameCapacity);  // It's not a critical problem if there wasn't enough capacity for the full string.
            const FaceMap::value_type entry(FontServerString(face.mFamily, mFaceMap.get_overflow_allocator()), face);
            mFaceMap.insert(entry);
            it = mFaceMap.find(entry.first);

        }

        // If the face isn't already in the list, add it.
        bool        bFaceAlreadyPresent = false;
        Face* const pFace = &(*it).second;

        for(FaceSourceList::const_iterator itFs = pFace->mFaceSourceList.begin(); !bFaceAlreadyPresent && (itFs != pFace->mFaceSourceList.end()); ++itFs)
        {
            const FaceSource& fs = *itFs;

            if(faceSource.mFontDescription == fs.mFontDescription)
            {
                bFaceAlreadyPresent = true;
                if(pFontDescription)
                    *pFontDescription = fs.mFontDescription;
            }
        }

        if(!bFaceAlreadyPresent)
        {
            bReturnValue = true;

            pFace->mFaceSourceList.push_back(faceSource);
            if(pFontDescription)
                *pFontDescription = faceSource.mFontDescription;
        }
    }
    // Else pFontDescription remains unchanged.

    return bReturnValue;
}

FontServer::FontServer(Allocator::ICoreAllocator* pCoreAllocator)
	: mbInitialized(false),
	  mpCoreAllocator(pCoreAllocator ? pCoreAllocator : EA::Text::GetAllocator()),
	  mTextStyleDefault(),
	  mFaceMap(EA::Allocator::EASTLICoreAllocator(EATEXT_ALLOC_PREFIX "FontServer/FaceMap", mpCoreAllocator)),
	  mpGlyphCacheDefault(),
	  mFaceArray(EA::Allocator::EASTLICoreAllocator(EATEXT_ALLOC_PREFIX "FontServer/FaceArray", mpCoreAllocator)),
	  mEffectDataList(EA::Allocator::EASTLICoreAllocator(EATEXT_ALLOC_PREFIX "FontServer/EffectDataList", mpCoreAllocator)),
	  mDPI(EATEXT_DPI),
	  mIgoredFontCharSet()
	#if EATEXT_FAMILY_SUBSTITUTION_ENABLED
	, mFamilySubstitutionMap(EA::Allocator::EASTLICoreAllocator(EATEXT_ALLOC_PREFIX "FontServer/FamilySubstitutionMap", mpCoreAllocator))
	#endif
	#if EATEXT_THREAD_SAFETY_ENABLED
	, mMutex()
	#endif
{
	mOptions[kOptionOpenTypeFeatures]            = -1;
	mOptions[kOptionDPI]                         = -1;
	mOptions[kOptionEnableHinting]               = -1;
	mOptions[kOptionUseAutoHinting]              = -1;
	mOptions[kOptionLCD]                         = -1;
	mOptions[kOptionEnableDirectGlyphCacheUse]   = -1;
	mOptions[kOptionSystemMemoryCopy]            = -1;
	mOptions[kOptionSmartFallback]               =  0;
	mOptions[kOptionRequireFontFamilyMatch]      =  kMatchOptionNone;

	// These are Chars that we pretend are present in all fonts, as they are not really characters but
	// rather instructions. Thus it's pointless to use font matching for these characters, as it would
	// make for in efficient layout.
	const Char gIgnoredFontCharArray[] = 
	{
		kCharNUL, kCharBS, kCharHT, kCharLF, kCharVT, kCharFF, kCharCR, kCharESC, kCharNEL, kCharNBSP,
		kCharCGJ, kCharZWSP, kCharZWNJ, kCharZWJ, kCharLRM, kCharRLM, kCharLSEP, kCharPSEP, kCharLRE,
		kCharRLE, kCharPDF, kCharLRO, kCharRLO, kCharWJoin, kCharISS, kCharASS, kCharIAFS, kCharAAFS,
		kCharNADS, kCharNODS, kCharOBJ, kCharREPL, kCharZWNBSP, kCharBOM, kCharBOM_R, kCharInvalid,
	};

	for(eastl_size_t i = 0; i < EAArrayCount(gIgnoredFontCharArray); i++)
		mIgoredFontCharSet.insert(gIgnoredFontCharArray[i]);
}

FontServer::FaceSource::~FaceSource()
{
    for(FontList::iterator itF = mFontList.begin(); itF != mFontList.end(); ++itF)
    {
        Font* const pFont = *itF;
        pFont->Release();
    }

    if(mpStream)
        mpStream->Release();

    if(mpFaceData)
        mpFaceData->Release();
}

///////////////////////////////////////////////////////////////////////////////
// FontServer::operator=
//
FontServer::FaceSource& FontServer::FaceSource::operator=(const FaceSource& fs)
{
    if(&fs != this)
    {
        mFontType        = fs.mFontType;
        mFontDescription = fs.mFontDescription;
        mnFaceIndex      = fs.mnFaceIndex;
        mFontList        = fs.mFontList;

        for(FontList::iterator itF = mFontList.begin(); itF != mFontList.end(); ++itF)
        {
            Font* const pFont = *itF;
            pFont->AddRef();
        }

        if(fs.mpStream)
            fs.mpStream->AddRef();
        if(mpStream)
            mpStream->Release();
        mpStream = fs.mpStream;

        if(fs.mpFaceData)
            fs.mpFaceData->AddRef();
        if(mpFaceData)
            mpFaceData->Release();
        mpFaceData = fs.mpFaceData;
    }

    return *this;
}

    #if EATEXT_FAMILY_SUBSTITUTION_ENABLED
    #endif

///////////////////////////////////////////////////////////////////////////////
// ~FontServer
//
FontServer::~FontServer()
{
    // Assert that Shutdown was called.
    EA_ASSERT_MESSAGE(!mbInitialized, "FontServer::~FontServer: Shutdown needs to be called.");

    FontServer::Shutdown(); // Preface call with FontServer:: because we are in a destructor and virtual functions don't work in destructors and the compiler would issue a warning.
}

        #if EATEXT_EMBEDDED_BACKUP_FONT_ENABLED
        #endif

///////////////////////////////////////////////////////////////////////////////
// Init
//
bool FontServer::Init()
{
    #if EATEXT_THREAD_SAFETY_ENABLED
        EA::Thread::AutoFutex autoMutex(mMutex);
    #endif

    EA_ASSERT_MESSAGE(mpCoreAllocator, "FontServer::mpCoreAllocator is NULL. You need to call EA::Text::SetAllocator on startup, and FontServer will pick up the value during its construction. If you call EA::Text::SetAllocator after the Font Server is constructed, then you will need to call FontServer::SetAllocator with the same value before using the Font Server.");

    if(!mbInitialized)
    {
        mbInitialized = true;

        #if EATEXT_EMBEDDED_BACKUP_FONT_ENABLED
            EA::IO::EATextMemoryStream* const pMemoryStream = CORE_NEW(mpCoreAllocator, EATEXT_ALLOC_PREFIX "MemoryStream", 0)
                                                                 EA::IO::EATextMemoryStream((void*)pTrueTypeFont, sizeof(pTrueTypeFont), true, false, mpCoreAllocator);
            if(pMemoryStream)
            {
                pMemoryStream->AddRef();
                pMemoryStream->mpCoreAllocator = mpCoreAllocator;
                AddFace(pMemoryStream, kFontTypeOutline);
                pMemoryStream->Release();
            }
        #endif
    }

    return true;
}

///////////////////////////////////////////////////////////////////////////////
// Shutdown
//
bool FontServer::Shutdown()
{
    #if EATEXT_THREAD_SAFETY_ENABLED
        EA::Thread::AutoFutex autoMutex(mMutex);
    #endif

    mFaceMap.clear(); // This clear will take care of releasing any allocated font resources.
    mEffectDataList.clear();

    mbInitialized = false;

    return true;
}

///////////////////////////////////////////////////////////////////////////////
// SetOption
//
void FontServer::SetOption(int32_t option, int32_t value)
{
    EA_ASSERT((option != kOptionDPI) || (value > 0));  // kOptionDPI value must be > 0

    if(option < kOptionCount)
        mOptions[option] = value;
}

///////////////////////////////////////////////////////////////////////////////
// SetOption
//
int32_t FontServer::GetOption(int32_t option) const
{
    if(option < kOptionCount)
        return mOptions[option];

    return 0;
}

///////////////////////////////////////////////////////////////////////////////
// SetDefaultGlyphCache
//
void FontServer::SetDefaultGlyphCache(GlyphCache* pGlyphCache)
{
    mpGlyphCacheDefault = pGlyphCache;
}

///////////////////////////////////////////////////////////////////////////////
// GetDefaultGlyphCache
//
GlyphCache* FontServer::GetDefaultGlyphCache()
{
    return mpGlyphCacheDefault;
}

///////////////////////////////////////////////////////////////////////////////
// GetFont
//
Font* FontServer::GetFont(const TextStyle* pTextStyle, FontSelection& fontSelection, 
                            uint32_t maxCount, Char c, Script script, bool bManaged)
{
    const uint32_t kFontArraySize = 32;
    Font*          pFontArray[kFontArraySize];
    uint32_t       nFontArrayCapacity = (maxCount < kFontArraySize ? maxCount : kFontArraySize);

    // The GetFont call will AddRef the fonts written to pFontArray.
    Font* const pPrimaryFont = GetFont(pTextStyle, pFontArray, nFontArrayCapacity, c, script, bManaged);

    // Transfer the fonts into the FontSelection.
    for(uint32_t i = 0; (i < nFontArrayCapacity) && pFontArray[i]; i++)
    {
        fontSelection.insert(pFontArray[i]); // This will AddRef the Font for the caller.
        pFontArray[i]->Release();            // Matches AddRef from the GetFont above. Since the font is AddRefd for fontSelection, this Release will not destroy the Font.
    }

    return pPrimaryFont;
}

    #if EATEXT_FAMILY_SUBSTITUTION_ENABLED
    #endif // EATEXT_FAMILY_SUBSTITUTION_ENABLED
        #if ((defined(EAASSERT_EAASSERT_H) && defined(EA_ASSERT_ENABLED)) || (defined(EATRACE_EATRACE_H) && EA_TRACE_ENABLED))
        #else
        #endif

            #if EASTL_NAME_ENABLED // There isn't an easy way around using const_cast here, due to the way STL maps work.
            #endif

                            #if EATEXT_USE_FREETYPE
                            #endif

///////////////////////////////////////////////////////////////////////////////
// FreeUnusedFonts
//
uint32_t FontServer::FreeUnusedFonts()
{
    EA::Thread::AutoFutex autoMutex(mMutex);

    uint32_t count = 0;

    for(FaceMap::iterator it = mFaceMap.begin(); it != mFaceMap.end(); ++it) // For each face family we manage (e.g. Arial)...
    {
        Face& face = (*it).second;

        for(FaceSourceList::iterator itFSL = face.mFaceSourceList.begin(), itFSLEnd = face.mFaceSourceList.end(); // For each specific face we manage (e.g. Arial Bold)...
            itFSL != itFSLEnd;
            ++itFSL)
        {
            FaceSource& faceSource = *itFSL;

            for(FontList::iterator itFL = faceSource.mFontList.begin(), itFLEnd = faceSource.mFontList.end(); // For each existing Font we are managing for the given face (e.g. Font of Arial 12)...
                itFL != itFLEnd; )
            {
                Font* pFont = *itFL;
                int   refCount = pFont->AddRef();

                EA_ASSERT(refCount>= 1); // There should always be a value of at least one (our AddRef on it).

                if(refCount == 2) // If the previous RefCount was 1 and thus if we were the only one using it...
                {
                    if(mpGlyphCacheDefault)
                        mpGlyphCacheDefault->RemoveTextureInfo(pFont);

                    pFont->Release();   // Matches above AddRef.
                    pFont->Release();   // Matches original AddRef for the mFontList container.

                    itFL = faceSource.mFontList.erase(itFL);
                    count++;
                }
                else // Else there were more than two, meaning there are additional uses of it outside of our own.
                {
                    pFont->Release();   // Matches above AddRef.
                    ++itFL;
                }
            }
        }
    }

    return count;
}


///////////////////////////////////////////////////////////////////////////////
// AddFace
//
Font* FontServer::GetFont(const TextStyle* pTextStyle, Font* pFontArray[], uint32_t nFontArrayCapacity, 
                            Char c, Script script, bool bManaged)
{
	#if EATEXT_THREAD_SAFETY_ENABLED
		EA::Thread::AutoFutex autoMutex(mMutex);
	#endif

    Font*           pPrimaryFont = NULL;    // This is the first font returned and is the "best match" of the fonts matching the requested style.
    Char            familyNameArray[kFamilyNameArrayCapacity][kFamilyNameCapacity];
    uint32_t        nFamilyNameCount = 0;
    const uint32_t  kFaceSourceCount = 32;
    int             nScoreArray[kFaceSourceCount];
    FaceSource*     pFaceSourceArray[kFaceSourceCount];
    uint32_t        nFaceSourceArraySize = 0;
    uint32_t        nMaxFaceSourceArraySize = kFaceSourceCount;
    uint32_t        i, iEnd;
    bool            bSmartFallbackEnabled = (mOptions[kOptionSmartFallback] > 0);

    if(nFontArrayCapacity > kFaceSourceCount)
        nFontArrayCapacity = kFaceSourceCount;

    if(!pTextStyle)
        pTextStyle = &mTextStyleDefault;

    if(nFontArrayCapacity)
        memset(pFontArray, 0, sizeof(Font*) * nFontArrayCapacity);

    mFaceArray.clear();

    // Do checks for user errors.
    EA_ASSERT_MESSAGE(!mFaceMap.empty(), "The FontServer has no fonts to serve.");
    EA_ASSERT_MESSAGE(pTextStyle->mfSize > 0.f, "The style specification requires a size > 0.");


    // Copy the input style specification and make it lower-case while doing so.
    for(i = 0; (i < kFamilyNameArrayCapacity) && pTextStyle->mFamilyNameArray[i][0]; i++)
    {
        EA::StdC::Strcpy(familyNameArray[i], pTextStyle->mFamilyNameArray[i]);
        EA::StdC::Strlwr(familyNameArray[i]);
        ++nFamilyNameCount;
    }

    // There are some characters that we ignore for the purpose of font lookups (e.g. zero-width non-breaking space).
    // We want to pretend that every Font works for such characters, even if those characters aren't represented in
    // the font. This situation comes about because text is a string of characters and it uses the same number space
    // to encode regular characters (e.g. 'a') but also to encode instructions (e.g. start a new line, reverse display direction).
    bool bIgnoreChar;

    if(c == kCharInvalid)   // We are commonly called with c == kCharInvalid, so do a quick check here in order to avoid the hash table lookup two lines below.
        bIgnoreChar = true;
    else
        bIgnoreChar = (mIgoredFontCharSet.find(c) != mIgoredFontCharSet.end());


    #if EATEXT_FAMILY_SUBSTITUTION_ENABLED
        // Test for font substitutions. These are font names that are to be checked if the original name doesn't exist.
        // What we do here is possibly modify familyNameArray entries to use substituted values.
        // If you are using family substitution, it may be a good idea that the user set up the 
        // CSS generic family names (e.g. "serif") as substitution values. See enum Family.
        if(!mFamilySubstitutionMap.empty())
        {
            for(int n = (int)nFamilyNameCount - 1; n >= 0; --n)
            {
                Char* const pFamily = familyNameArray[n];

                FamilySubstitutionMap::iterator it = mFamilySubstitutionMap.find_as(pFamily);
                if(it != mFamilySubstitutionMap.end())
                {
                    const FontServerString& sFamilySubstitution = (*it).second;

                    EA_ASSERT(sFamilySubstitution.length() < kFamilyNameCapacity);
                    EA::StdC::Strncpy(pFamily, sFamilySubstitution.c_str(), kFamilyNameCapacity);
                    pFamily[kFamilyNameCapacity - 1] = 0;
                }
            }
        }
    #endif // EATEXT_FAMILY_SUBSTITUTION_ENABLED


    // Find the FaceMap entries that match familyNameArray.
    for(i = 0; i < nFamilyNameCount; i++)
    {
        const FaceMap::iterator it = mFaceMap.find_as(familyNameArray[i]);

        if(it != mFaceMap.end())
        {
            Face& face = (*it).second;
            mFaceArray.push_back(&face);
        }
    }

    // At this point, hopefully we have some candidate FaceArray entries to work with.
    // We work with these entities now and no longer need the input family name information.
    // We go through each entry and search for matches to the input TextStyle information.
    TryFaceArray:
    for(i = 0, iEnd = (uint32_t)mFaceArray.size(); (i < iEnd) && (nFaceSourceArraySize < nMaxFaceSourceArraySize); i++)
    {
        Face* const pFace                = mFaceArray[i];
        FaceSource* pFaceSourceBestMatch = NULL;
        int         nScoreBestMatch      = -1; // Higher scores are better.
        int         nCharSupported       = -1; // -1 means not tried, 0 means tried and failed, 1 means tried and succeeded.

        for(FaceSourceList::iterator it = pFace->mFaceSourceList.begin(); (it != pFace->mFaceSourceList.end()) && (nCharSupported != 0); ++it)
        {
            FaceSource& faceSource = *it;

            if((nCharSupported == -1) && !faceSource.mFontList.empty()) // If we don't know if the char/script is supported but we can find out because we have a Font.
            {
                Font* const pFont = faceSource.mFontList.front();
                nCharSupported    = ((bIgnoreChar || pFont->IsCharSupported(c, script)) ? 1 : 0);
            }

            // If the char/script is known to be unsupported, we might as well give up on this FaceSource.
            if(nCharSupported != 0) // If the char is supported by this face...
            {
                const int nScore = GetFontDescriptionScore(faceSource.mFontDescription, *pTextStyle);

                if(nScore > nScoreBestMatch)
                {
                    pFaceSourceBestMatch = &faceSource;
                    nScoreBestMatch      = nScore;
                }
            }
        }

        if(pFaceSourceBestMatch)
        {
            if(nCharSupported == -1) // If we have no idea if the char/script is supported (because this face has no fonts open)...
            {
                // We can open a font and check the char/script or we can just assume the face supports the char/script.
                // In the case of Eastern chars/scripts we would need to check and in the case of English chars/scripts we probably don't need to.
                if((c < 0x0080) || ((c == kCharInvalid) && (script == kScriptUnknown)))  // To consider: We could possibly also assume that all chars of kScriptLatin will also be supported. That would however require all fonts to have the entire Latin set if they have any Latin characters.
                    nCharSupported = 1;
                else
                {
                    // We go ahead and make an instance of the font. We will be wasting some memory if the 
                    // font doesn't turn out to support the char/script requirements. On the other hand, 
                    // the code wouldn't get to here unless the user specifically asked to consider a 
                    // font of this given family in the user's style specification.
                    Font* const pFont = CreateNewFont(pFaceSourceBestMatch, *pTextStyle, true); // This AddRefs pFont for us.

                    if(pFont)
                    {
                        nCharSupported = ((bIgnoreChar || pFont->IsCharSupported(c, script)) ? 1 : 0);
                        pFont->Release(); // Match the AddRef from CreateNewFont above. But the font will stay alive because CreateNewFont will have AddRef'd the font for future use.
                    }
                }
            }

            if(nCharSupported == 1) // If the char/script is known to be supported...
            {
                // 2/19/09 Change by Chris Sidhall to implement duplication testing. 
                // The list is usually pretty small so a full search is usually OK here.
                bool duplicate = false;

                for(uint32_t j = 0; j < nFaceSourceArraySize; j++)
                {
                    if(pFaceSourceArray[j] == pFaceSourceBestMatch)    
                    {
                        duplicate = true;        
                        break;
                    }
                }

                if(!duplicate)
                {
                    pFaceSourceArray[nFaceSourceArraySize] = pFaceSourceBestMatch;
                    nScoreArray[nFaceSourceArraySize]      = nScoreBestMatch;
                    ++nFaceSourceArraySize;
                }
            }
        }
    }


    // Safety fallback. Just use the first font source that is usable or if not then just use the first font source there is.
    if(!nFaceSourceArraySize) // If no match was found...
    {
        if(bSmartFallbackEnabled)
        {
            // What we do now is check all typefaces for support of the given char/script.
            bSmartFallbackEnabled   = false; // Set this to false in order to prevent infinite recursion.
            nMaxFaceSourceArraySize = 1;     // Stop at the first match, no need to collect extra fonts and pick the best. To consider: Provide an advanced configurable option to in fact look for the best fallback match.
            mFaceArray.clear();

            for(FaceMap::iterator itFM = mFaceMap.begin(); itFM != mFaceMap.end(); ++itFM)
            {
                Face& face = (*itFM).second;
                mFaceArray.push_back(&face); // To consider: Might it be slightly more optimal if we only push_back faces that weren't checked already?
            }

            goto TryFaceArray; // We go back above and try matching faces again, but this time our selection includes our entire face set and not just the ones the user passed in.
        }
        else
        {
            // Here we simply pick the first typeface we have. 
            // In general it is a bad thing to be executing this code, as it almost always
            // is going to result in some font that is different from what was intended and 
            // may not support the required characters or may even be fixed at a given size.
            // Problem: If our typeface list includes fonts of alternative types such as 
            // polygonal fonts, then the returned font could be completely unusable.
            for(FaceMap::iterator itFM(mFaceMap.begin()); itFM != mFaceMap.end(); ++itFM)
            {
                FaceSourceList& faceSourceList = (*itFM).second.mFaceSourceList;

                EA_ASSERT(!faceSourceList.empty()); // We don't allow Faces without sources (i.e. with an empty mFaceSourceList).
                if(!faceSourceList.empty())
                {
                    FaceSource& faceSource = *faceSourceList.begin();
                    pFaceSourceArray[nFaceSourceArraySize] = &faceSource;
                    nScoreArray[nFaceSourceArraySize]      = 0;
                    nFaceSourceArraySize++; // Note that nFaceSourceArraySize is known to be zero here.
                    break;
                }
            }
        }
    }


    // If there are more than one face sources, make the highest scoring one be listed first.
    for(uint32_t j = 1; j < nFaceSourceArraySize; j++)
    {
        if(nScoreArray[j] > nScoreArray[0])
        {
            eastl::swap(pFaceSourceArray[j], pFaceSourceArray[0]);
            eastl::swap(nScoreArray[j],      nScoreArray[0]);
        }
    }


    // We (probably) have a FaceSource to work with. Now let's search for an existing 
    // Font or create one if there isn't an existing match.
    FontDescription fontDescription;

    for(uint32_t k = 0; k < nFaceSourceArraySize; k++)
    {
        Font* pFontCurrent = NULL;

        // We only check our list of pre-made fonts if the user requests a managed font.
        if(bManaged) 
        {
            for(FontList::iterator it = pFaceSourceArray[k]->mFontList.begin(); it != pFaceSourceArray[k]->mFontList.end(); ++it)
            {
                pFontCurrent = *it;

                EA_ASSERT(pFontCurrent);
                pFontCurrent->GetFontDescription(fontDescription);

                // We have a problem here. We probably need to have a more detailed match
                // check than that done here. Currently we check only a few properties, 
                // whereas there are other important characteristics of a font.
                if((fabs(fontDescription.mfSize - pTextStyle->mfSize) < 0.05f) && // If there is a font match...
                    (fontDescription.mSmooth == pTextStyle->mSmooth) &&
                    (fontDescription.mEffect == pTextStyle->mEffect))
                {
                    pFontCurrent->AddRef(); // AddRef it once for the user. The ref count on the font will now be at least 2 (once for our container, and once for the user here).
                    break;
                }
                else
                    pFontCurrent = NULL;
            }
        }

        if(!pFontCurrent) // If no size matched or (bManaged == false), we create the font ourselves to match the size (and style).
        {
            if(!pPrimaryFont || (k < nFontArrayCapacity))
            {
                pFontCurrent = CreateNewFont(pFaceSourceArray[k], *pTextStyle, bManaged);
                EA_ASSERT(pFontCurrent);
                // Pass on the AddRef that CreateNewFont did to the caller. The ref count on the font will now be at least 2 (once for our container, and once for the user here).
            }
        }

        if(pFontCurrent)
        {
            if(!pPrimaryFont)
                pPrimaryFont = pFontCurrent;

            if(k < nFontArrayCapacity)
                pFontArray[k] = pFontCurrent;
            else if(pFontCurrent != pPrimaryFont) // If we won't be returning this font to the user...
                pFontCurrent->Release(); // Matches the AddRef above for the user. Since we won't be returning this font to the user, we let go of the reference.
        }
    } // for()


    // The only way we should not have at least some kind of font to offer is if we simply have no fonts.
    EA_ASSERT(pPrimaryFont || mFaceMap.empty());

    if(pPrimaryFont && (mOptions[kOptionRequireFontFamilyMatch] > 0)) // If we should handle font name matching failures...
    {
        // If using the EAAssert package and assertions are enabled, or if using the EATrace package and assertions are enabled...
        #if ((defined(EAASSERT_EAASSERT_H) && defined(EA_ASSERT_ENABLED)) || (defined(EATRACE_EATRACE_H) && EA_TRACE_ENABLED))
            bool shouldDoMatch = true;
        #else
            bool shouldDoMatch = ((mOptions[kOptionRequireFontFamilyMatch] & kMatchOptionFail) != 0);
        #endif

        if(shouldDoMatch)
        {
            bool            bFamilyNameMatch = false;

            // We test only the name of the primary font, as that one at least must match.
            pPrimaryFont->GetFontDescription(fontDescription);

            for(uint32_t i = 0; i < nFamilyNameCount; i++) // For each of the family name options in the list the user gave us...
            {
                if(EA::StdC::Stricmp(fontDescription.mFamily, familyNameArray[i]) == 0)
                {
                    bFamilyNameMatch = true;
                    break;
                }
            }

            if(!bFamilyNameMatch) // If the above check found that pPrimaryFont's name doesn't match any of the 1 or more names requested by the user...
            {
                if(mOptions[kOptionRequireFontFamilyMatch] & kMatchOptionAssert)
                {
                    EA_FAIL_MESSAGE("FontServer::GetFont: Failed to find a matching font by name.");
                }

                if(mOptions[kOptionRequireFontFamilyMatch] & kMatchOptionFail)
                {
                    // Release all the fonts and return NULL.
                    if(pFontArray)
                    {
                        for(uint32_t f = 0; pFontArray[f] && (f < nFontArrayCapacity); f++)
                            pFontArray[f]->Release();
                    }

                    pPrimaryFont->Release();
                    pPrimaryFont = NULL;
                }
            }
        }
    }

    return pPrimaryFont; // This font will be AddRefd for the caller. Any *other* fonts in the pFontArray argument will also be AddRef'd. 
}

uint32_t FontServer::AddFace(IO::IStream* pStream, FontType fontType, FontDescription* pFontDescription)
{
	#if EATEXT_THREAD_SAFETY_ENABLED
		EA::Thread::AutoFutex autoMutex(mMutex);
	#endif

    uint32_t nFaceSourceCount = 0; // This is the number of successfully added faces for the Font. Usually this value is 0 (on error) or 1.

    EA_ASSERT(pStream);
    pStream->AddRef(); // AddRef for this function.

    FaceSource faceSource(mpCoreAllocator);
    faceSource.mpStream = pStream;
    faceSource.mpStream->AddRef(); // AddRef it for FaceSource, which will release it in its dtor.
    faceSource.mFontType = fontType;
    faceSource.mnFaceIndex = 0;

    if(fontType == kFontTypeOutline)
    {
        // In the case of outline (e.g. .ttf) fonts, we have the possibility that multiple
        // font images are stored inside a particular font file. .ttc files are .ttf files
        // that specifically hold collections of TrueType fonts.
        int nFaceSourceCountMax = 32;

        for(int faceIndex = 0; faceIndex < nFaceSourceCountMax; faceIndex++)
        {
            faceSource.mnFaceIndex = (uint8_t)faceIndex;

            // What we do here is create a dummy Font whose purpose is to tell us about
            // the font information. We won't keep this font around, but instead we'll 
            // create specific instances (e.g. per-size) of it later as-needed.
            OutlineFont font;

            font.AddRef(); // AddRef it for its place on the stack here.
            font.SetAllocator(mpCoreAllocator);

            if(mOptions[kOptionOpenTypeFeatures] != -1)
                font.SetOption(Font::kOptionOpenTypeFeatures, mOptions[kOptionOpenTypeFeatures]);
            if(mOptions[kOptionDPI] != -1)
                font.SetOption(Font::kOptionDPI, mOptions[kOptionDPI]);
            if(mOptions[kOptionEnableHinting] != -1)
                font.SetOption(Font::kOptionEnableHinting, mOptions[kOptionEnableHinting]);
            if(mOptions[kOptionUseAutoHinting] != -1)
                font.SetOption(Font::kOptionUseAutoHinting, mOptions[kOptionUseAutoHinting]);
            if(mOptions[kOptionLCD] != -1)
                font.SetOption(Font::kOptionLCD, mOptions[kOptionLCD]);

            // We are using the faceSource variable as a basis for possibly 
            // multiple (but usually just one) FaceSource objects. These FaceSource
            // objects will have identical information except for their mpFaceData.
            // So we vary the mpFaceData for each faceIndex.
            EA_ASSERT(faceSource.mpFaceData == NULL);
            faceSource.mpFaceData = OutlineFont::CreateFaceData(mpCoreAllocator, pStream, NULL, 0, faceIndex);

            if(faceSource.mpFaceData)
            {
                font.SetFaceData(faceSource.mpFaceData);

                if(font.Open(pStream, faceIndex))
                {
                    if(font.GetFontDescription(faceSource.mFontDescription))
                    {
                        if(AddFaceSource(faceSource, pFontDescription))
                            nFaceSourceCount++;

                        // The first time we read a font, we adjust the source count number. 
                         // This is not just an optimization but can fix certain bugs. 
                        if(faceIndex == 0)
                        {
                            #if EATEXT_USE_FREETYPE
                                EA_ASSERT(gFTLibrary && faceSource.mpFaceData && faceSource.mpFaceData->mpFTFace);
                                nFaceSourceCountMax = (int)faceSource.mpFaceData->mpFTFace->num_faces;
                            #else
                                nFaceSourceCountMax = (int)font.mpFFFont->numberOfLogicalFonts;
                            #endif
                        }
                    }
                    else
                        nFaceSourceCountMax = 0; // Discontinue the loop.
                }
                else
                    nFaceSourceCountMax = 0; // Discontinue the loop.

                faceSource.mpFaceData->Release();
                faceSource.mpFaceData = NULL;
            }
            else
                nFaceSourceCountMax = 0; // Discontinue the loop.
        }
    }
    else if(fontType == kFontTypeBitmap)
    {
        // There can only ever be a single font represented by a .bmpFont file. There can't be multiple faces like with outline fonts.
        // We create temporary dummy font here for the purposes of reading the .bmpFont info and
        // giving us a FontDescription. We'll use that FontDescription later for picking fonts
        // based on a user specification.
        BmpFont font;
        font.AddRef(); // AddRef it for its place on the stack here.
        font.SetAllocator(mpCoreAllocator);

        if(mOptions[kOptionEnableDirectGlyphCacheUse] != -1)
            font.SetOption(Font::kOptionEnableDirectGlyphCacheUse, mOptions[kOptionEnableDirectGlyphCacheUse]);
        if(mOptions[kOptionSystemMemoryCopy] != -1)
            font.SetOption(Font::kOptionSystemMemoryCopy, mOptions[kOptionSystemMemoryCopy]);

        if(font.Open(&pStream, 1)) // Open it with just the .bmpFont stream.
        {
            if(font.GetFontDescription(faceSource.mFontDescription))
            {
                if(AddFaceSource(faceSource, pFontDescription))
                    nFaceSourceCount++;
            }
        }
    }
    else if(fontType == kFontTypePolygon)
    {
        // There can only ever be a single font represented by a .polygonFont file. There can't be multiple faces like with outline fonts.
        // We create temporary dummy font here for the purposes of reading the .polygonFont info and
        // giving us a FontDescription. We'll use that FontDescription later for picking fonts
        // based on a user specification.
        PolygonFont font;
        font.AddRef(); // AddRef it for its place on the stack here.
        font.SetAllocator(mpCoreAllocator);

        if(font.Open(pStream)) // Open it with just the .bmpFont stream.
        {
            if(font.GetFontDescription(faceSource.mFontDescription))
            {
                if(AddFaceSource(faceSource, pFontDescription))
                    nFaceSourceCount++;
            }
        }
    }

    pStream->Release(); // Match the AddRef above for this function.

    return nFaceSourceCount;
}

uint32_t FontServer::AddFace(const FilePathChar* pFacePath, FontType fontType, FontDescription* pFontDescription)
{
    #ifdef EA_DEBUG
        const FilePathChar* const pExtension = EA::IO::Path::GetFileExtension(pFacePath); 
        EA_UNUSED(pExtension);

        #if EATEXT_USE_FREETYPE
            // To consider: Add some asserts here.
        #endif
    #endif

    // Thread safey not required here, as we aren't accessing member data.
    uint32_t nFaceSourceCount = 0;

    if(fontType == kFontTypeUnknown)
        fontType = GetFontTypeFromFilePath(pFacePath);

    if(fontType != kFontTypeUnknown)
    {
        EA::IO::EATextFileStream* const pFileStream = CORE_NEW(mpCoreAllocator, EATEXT_ALLOC_PREFIX "FileStream", 0) EA::IO::EATextFileStream(pFacePath);

        if(pFileStream)
        {
            pFileStream->AddRef();
            pFileStream->mpCoreAllocator = mpCoreAllocator;

            if(pFileStream->Open(IO::kAccessFlagRead))
                nFaceSourceCount = AddFace(pFileStream, fontType, pFontDescription);

            pFileStream->Release();
        }
    }

    return nFaceSourceCount;
}

///////////////////////////////////////////////////////////////////////////////
// AddDirectory
//
uint32_t FontServer::AddDirectory(const FilePathChar* pFaceDirectory, const FilePathChar* pFilterList)
{
    #if EATEXT_THREAD_SAFETY_ENABLED
        EA::Thread::AutoFutex autoMutex(mMutex);
    #endif

    uint32_t       nCount(0);
    const uint32_t kPathCapacity = 512; // This is usually a good enough size for the platforms we will encounter.
    FilePathChar   pLocalDirectory[kPathCapacity];
    uint32_t       nDirectoryLength;

    if(pFaceDirectory)
        nDirectoryLength = (uint32_t)EA::StdC::Strlen(pFaceDirectory);
    else
    {
        pFaceDirectory   = pLocalDirectory;
        nDirectoryLength = GetSystemFontDirectory(pLocalDirectory, kPathCapacity);
    }

    if((nDirectoryLength > 0) && (nDirectoryLength < (kPathCapacity - 1)))
    {
        // Read all font files from the directory. We assume for now that the user has
        // specified a filter specification that won't generate file duplications.
        using namespace EA::IO;

        DirectoryIterator            directoryIterator;
        DirectoryIterator::EntryList entryList(DirectoryIterator::EntryList::allocator_type(EASTL_NAME_VAL(EATEXT_ALLOC_PREFIX "FontServer")));
        FilePathChar                 pFilter[kPathCapacity] = { 0 };
        const FilePathChar           pFilterAll[] = { '*', '.', 't', 't', '?', ',', '*', '.', 'o', 't', 'f', ',', '*', '.', 'b', 'm', 'p', 'F', 'o', 'n', 't', ',', '*', '.', 'f', 'f', 's', '\0' }; // "*.tt?,*.otf,*.bmpFont,*.ffs" (ffs fonts are "Font Fusion Stroke" fonts).
        FilePathChar                 pPath[kPathCapacity];

        if(!pFilterList)
            pFilterList = pFilterAll;

        entryList.get_allocator().set_allocator(mpCoreAllocator);

        while(EA::StdC::SplitTokenDelimited(pFilterList, (uint32_t)-1, ',', pFilter, sizeof(pFilter) / sizeof(pFilter[0]), &pFilterList))
        {
            #if defined(EA_WCHAR_UNIQUE) && EA_WCHAR_UNIQUE
                EA::IO::Path::PathStringW path, filter;
                EA::IO::ConvertPath(path, pFaceDirectory);
                EA::IO::ConvertPath(filter, pFilter);
                directoryIterator.ReadRecursive(path.c_str(), entryList, filter.c_str(), EA::IO::kDirectoryEntryFile, true, false);
            #else
                directoryIterator.ReadRecursive(pFaceDirectory, entryList, pFilter, EA::IO::kDirectoryEntryFile, true, false);
            #endif
        }

        if(!entryList.empty())
        {
            EA::StdC::Strlcpy(pPath, pFaceDirectory, kPathCapacity);

            if(!IsFilePathSeparator(pPath[nDirectoryLength - 1]))
                pPath[nDirectoryLength++] = kFilePathSeparator16; // This leaves pPath unterminated, but that's OK.

            for(DirectoryIterator::EntryList::iterator it = entryList.begin(); it != entryList.end(); ++it)
            {
                const DirectoryIterator::Entry& entry = *it;

                EA_ASSERT(entry.msName.length());
                EA_ASSERT((nDirectoryLength + entry.msName.length()) < kPathCapacity);
                EA::StdC::Strlcpy(pPath + nDirectoryLength, entry.msName.c_str(), kPathCapacity - nDirectoryLength);
                pPath[kPathCapacity - 1] = 0;

                const uint32_t nAddedCount = AddFace(pPath);
                nCount += nAddedCount;
            }
        }
    }

    return nCount;
}

///////////////////////////////////////////////////////////////////////////////
// CreateNewFont
//
Font* FontServer::CreateNewFont(int fontType)
{
    Font* pFont = NULL;

    switch (fontType)
    {
        case kFontTypeOutline:
            pFont = CORE_NEW(mpCoreAllocator, EATEXT_ALLOC_PREFIX "OutlineFont", 0) OutlineFont(mpCoreAllocator); // This is like saying: pFont = new OutlineFont(mpCoreAllocator);
            break;

        case kFontTypeBitmap:
            pFont = CORE_NEW(mpCoreAllocator, EATEXT_ALLOC_PREFIX "BmpFont", 0) BmpFont(mpCoreAllocator);
            break;

        case kFontTypePolygon:
            pFont = CORE_NEW(mpCoreAllocator, EATEXT_ALLOC_PREFIX "PolygonFont", 0) PolygonFont(mpCoreAllocator);
            break;
    }

    if(pFont)
        pFont->AddRef();

    return pFont;
}

///////////////////////////////////////////////////////////////////////////////
// CreateNewFont
//
// This function AddRefs the returned Font for the caller, regardless of the value of bManaged. 
// This function AddRefs the Font internally for internal listkeeping.
//
Font* FontServer::CreateNewFont(FaceSource* pFaceSource, const TextStyle& ssCSS, bool bManaged)
{
    bool  bResult = false;
    Font* pFont   = NULL;

    if(pFaceSource->mFontType == kFontTypeOutline)
    {
        OutlineFont* const pOutlineFont = (OutlineFont*)CreateNewFont(kFontTypeOutline);

        if(pOutlineFont)
        {
            EA_ASSERT((mpCoreAllocator != NULL) && (pFaceSource->mpFaceData != NULL));
            pOutlineFont->SetFaceData(pFaceSource->mpFaceData);

            if(mOptions[kOptionOpenTypeFeatures] != -1)
                pOutlineFont->SetOption(Font::kOptionOpenTypeFeatures, mOptions[kOptionOpenTypeFeatures]);
            if(mOptions[kOptionDPI] != -1)
                pOutlineFont->SetOption(Font::kOptionDPI, mOptions[kOptionDPI]);
            if(mOptions[kOptionEnableHinting] != -1)
                pOutlineFont->SetOption(Font::kOptionEnableHinting, mOptions[kOptionEnableHinting]);
            if(mOptions[kOptionUseAutoHinting] != -1)
                pOutlineFont->SetOption(Font::kOptionUseAutoHinting, mOptions[kOptionUseAutoHinting]);
            if(mOptions[kOptionLCD] != -1)
                pOutlineFont->SetOption(Font::kOptionLCD, mOptions[kOptionLCD]);

            bResult = pOutlineFont->Open(pFaceSource->mpStream, pFaceSource->mnFaceIndex);

            if(bResult)
            {
                EA_ASSERT(ssCSS.mfSize > 0);
                pOutlineFont->SetTransform(ssCSS.mfSize, 0.f, 0.f);
                pOutlineFont->SetSmoothing(ssCSS.mSmooth);

                if(ssCSS.mEffect != kEffectNone)
                    pOutlineFont->SetEffect(ssCSS.mEffect, ssCSS.mfEffectX, ssCSS.mfEffectY, ssCSS.mEffectBaseColor, ssCSS.mEffectColor, ssCSS.mHighLightColor);
            }

            pFont = pOutlineFont;
        }
    }
    else if(pFaceSource->mFontType == kFontTypeBitmap)
    {
        BmpFont* const pBmpFont = (BmpFont*)CreateNewFont(kFontTypeBitmap);

        if(pBmpFont)
        {
            if(mOptions[kOptionEnableDirectGlyphCacheUse] != -1)
                pBmpFont->SetOption(Font::kOptionEnableDirectGlyphCacheUse, mOptions[kOptionEnableDirectGlyphCacheUse]);
            if(mOptions[kOptionSystemMemoryCopy] != -1)
                pBmpFont->SetOption(Font::kOptionSystemMemoryCopy, mOptions[kOptionSystemMemoryCopy]);

            // We set pBmpFont to use the global GlyphCache, but unilaterally doing this is not
            // how we would like our system to work. The user should have higher level control
            // over the association (or lack thereof) of glyph caches with BmpFonts. 
            GlyphCache* const pGlyphCache = pBmpFont->GetGlyphCache();
            if(!pGlyphCache)
                pBmpFont->SetGlyphCache(mpGlyphCacheDefault);

            bResult = pBmpFont->Open(&pFaceSource->mpStream, 1);

            // Without understand the given application's storage system, we don't know how to 
            // read named streams except when they are native system disk file paths. The user
            // can override this class to provide extended behaviour. 

            if(bResult)
            {
                EATextPathString sDirectory;
                BmpTextureInfo*  pBmpTextureInfo = pBmpFont->GetBitmapTextureInfo(0);
                const uint32_t   streamType = pFaceSource->mpStream->GetType();

                if(pBmpTextureInfo && (streamType == EA::IO::FileStream::kTypeFileStream) && // If the name of the BmpFont's (first) texture is just a file name and not a path (as is typically the case)...
                   (EA::IO::Path::GetFileName(pBmpTextureInfo->mTextureFilePath.c_str()) == pBmpTextureInfo->mTextureFilePath.c_str()))
                {
                    // We assume that the Bmp textures are in the same directory as the main Bmp font file.
                    EA::IO::FileStream* const pFileStream = static_cast<EA::IO::FileStream*>(pFaceSource->mpStream);
                    sDirectory.resize(IO::kMaxDirectoryLength);
                    pFileStream->GetPath(&sDirectory[0], IO::kMaxDirectoryLength);
                    sDirectory.resize((eastl_size_t)(EA::IO::Path::GetFileName(sDirectory.c_str()) - sDirectory.c_str()));
                }

                // Here we load the BmpFont textures. At this time we only know how to read
                // the textures from file streams (i.e. disk files). However, the user can 
                // override this function to provide a different interpretation of the font source name.
                const uint32_t count = pBmpFont->GetTextureCount();

                for(uint32_t i = 0; i < count; i++)
                {
                    pBmpTextureInfo = pBmpFont->GetBitmapTextureInfo(i);

                    EA_ASSERT(pBmpTextureInfo);
                    if(pBmpTextureInfo)
                    {
                        pBmpTextureInfo->mTextureFilePath.insert(0, sDirectory);

                        EA::IO::EATextFileStream* const pTextureStream = CORE_NEW(mpCoreAllocator, EATEXT_ALLOC_PREFIX "BmpFont", 0) EA::IO::EATextFileStream(pBmpTextureInfo->mTextureFilePath.c_str());

                        if(pTextureStream)
                        {
                            pTextureStream->AddRef(); // AddRef it for this function.
                            pTextureStream->mpCoreAllocator = mpCoreAllocator;

                            if(pTextureStream->Open(IO::kAccessFlagRead))
                                pBmpFont->ReadBmpTexture(pTextureStream, i);

                            pTextureStream->Release(); // Release it for this function.
                        }
                    }
                }
            }

            pFont = pBmpFont;
        }
    }
    else if(pFaceSource->mFontType == kFontTypePolygon)
    {
        PolygonFont* const pPolygonFont = (PolygonFont*)CreateNewFont(kFontTypePolygon);

        if(pPolygonFont)
        {
            bResult = pPolygonFont->Open(pFaceSource->mpStream);

            if(bResult)
                pFont = pPolygonFont; 
        }
    }

    if(bResult)
    {
        pFont->AddRef(); // AddRef it for the caller.

        if(bManaged)
        {
            pFont->AddRef(); // AddRef it for our usage of it. We will Release it when it is removed from pFaceSource->mFontList.
            pFaceSource->mFontList.push_back(pFont);
        }
    }

    if(pFont)
        pFont->Release(); // Matches the AddRef above for this function.

    return pFont;
}

///////////////////////////////////////////////////////////////////////////////
// AddEffect
//
int FontServer::GetFontDescriptionScore(const FontDescription& fd, const TextStyle& ssCSS)
{
    int nScore = 1000; // We start with a perfect score and subtract as we find mismatches.

    // We subtract a lot of points if there is no matching family name.
    // We subtract a few points if the name matches but it isn't the first in user-requested list.
    bool bFamilyNameMatch = false;
    int  nFamilyNameMatch = 0;

    for(int i = 0; !bFamilyNameMatch && (i < (int)kFamilyNameCapacity) && ssCSS.mFamilyNameArray[i][0]; i++)
    {
        if(Stricmp(fd.mFamily, ssCSS.mFamilyNameArray[i]) == 0)
        {
            bFamilyNameMatch = true;
            nFamilyNameMatch = i;
            break;
        }
    }

    if(bFamilyNameMatch)
        nScore -= (2 * nFamilyNameMatch);
    else
        nScore -= 100;

    // A FontDescription whose mfSize matches the ssCSS mfSize loses no points.
    // A FontDescription whose mfSize mismatches the ssCSS mfSize loses a lot of points.
    // A zero value for mfSize in the fontDescription means the font source can 
    // supply any sized font. Such fonts lose only a few points. 
    if(fd.mfSize == 0)
        nScore -= 10;
    else
    {
        const float fDifference = fabsf(ssCSS.mfSize - fd.mfSize);
        nScore -= (int)(20 * fDifference);
    }

    // Compare style.
    if(fd.mStyle != ssCSS.mStyle)
    {
        if((fd.mStyle == kStyleItalic    || fd.mStyle == kStyleOblique) && 
           (ssCSS.mStyle == kStyleItalic || ssCSS.mStyle == kStyleOblique))
            nScore -= 20; // Oblique and italic appear similar to most people.
        else
            nScore -= 100;
    }

    // Compare weight
    nScore -= (int)(fabs(fd.mfWeight - ssCSS.mfWeight) / 4);

    // Compare stretch
    if(fd.mfStretch != ssCSS.mfStretch)
        nScore -= (int)((fabs(fd.mfStretch - ssCSS.mfStretch) + 1) * 20); // Not being a perfect match subtracts a fixed amount. Then extra is added depending on the distance.

    // Compare pitch
    if(!bFamilyNameMatch && (fd.mPitch != ssCSS.mPitch))
        nScore -= 150;

    // Compare variant
    if(fd.mVariant != ssCSS.mVariant)
        nScore -= 50;

    // Compare smoothing
    if(fd.mSmooth != ssCSS.mSmooth)
    {
        nScore -= 5;
    }

    // Other aspects of the ssCSS are not part of a FontDescription but rather are 
    // about layout, decoration, or rendering characteristics.

    return nScore;
}

void FontServer::AddEffect(uint32_t effectId, const EIWord* pInstructionList, uint32_t instructionCount)
{
    EA_ASSERT(instructionCount <= kEffectInstructionListCapacity);

    RemoveEffect(effectId);

    mEffectDataList.push_back();
    EffectData& effectData = mEffectDataList.back();
    effectData.mEffectId = effectId;
    memcpy(effectData.mEffectInstructions, pInstructionList, instructionCount * sizeof(uint32_t));
    effectData.mEffectInstructionCount = instructionCount;
}

///////////////////////////////////////////////////////////////////////////////
// RemoveEffect
//
void FontServer::RemoveEffect(uint32_t effectId)
{
    for(EffectDataList::iterator it = mEffectDataList.begin(); it != mEffectDataList.end(); ++it)
    {
        const uint32_t id = it->mEffectId;

        if(effectId == id)
        {
            mEffectDataList.erase(it);
            break;
        }
    }
}

///////////////////////////////////////////////////////////////////////////////
// GetEffect
//
bool FontServer::GetEffect(uint32_t effectId, const EIWord*& pInstructionList, uint32_t& instructionCount) const
{
    for(EffectDataList::const_iterator it = mEffectDataList.begin(), itEnd = mEffectDataList.end(); it != itEnd; ++it)
    {
        const EffectData& effectData = *it;

        if(effectData.mEffectId == effectId)
        {
            pInstructionList = effectData.mEffectInstructions;
            instructionCount = effectData.mEffectInstructionCount;
            return true;
        }
    }

    pInstructionList = NULL;
    instructionCount = 0;
    return false;
}

///////////////////////////////////////////////////////////////////////////////
// AddSubstitution
//
#if EATEXT_FAMILY_SUBSTITUTION_ENABLED

#endif // EATEXT_FAMILY_SUBSTITUTION_ENABLED

#endif // EATEXT_FONT_SERVER_ENABLED

} // namespace Text

} // namespace EA

///////////////////////////////////////////////////////////////////////////////
// EATextLayout.cpp
//
// By Paul Pedriana - 2004
//
///////////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
// *** This file deprecated and no longer supported. ***
//
// It is completely superceded by EATextTypesetter.
///////////////////////////////////////////////////////////////////////////////

#include <EAText/EATextLayout.h>
#include <EAText/EATextFont.h>
#include <EAText/EATextBreak.h>
#include <EAText/EATextUnicode.h>
#include EA_ASSERT_HEADER
#include <math.h>

#if EATEXT_LAYOUT_ENABLED

namespace EA
{

namespace Text
{

/// LayoutScratchpad
///
/// This is a temporary scratchpad for use by layout functions or the user.
//
/// To do: Allow for dynamic resizing of the contents, at least for development.
///
/// To consider: Allow for per-thread scratchpads. This would obviate the need
/// for mutex locking.
///
/// To do: Allow the user to pass in their own scratchpad to the Layout functions.
///
struct LayoutScratchpad
{
    static const uint32_t kBufferSize = 1024;

    uint32_t          mGlyphIndexArray[kBufferSize];
    uint32_t          mTextIndexArray[kBufferSize];
    GlyphAttributes   mGlyphAttributesArray[kBufferSize];
    GlyphDisplayEntry mGlyphDisplayEntryArray[kBufferSize];

    EA::Thread::Futex mMutex;

    LayoutScratchpad() : mMutex() { }

protected:
    LayoutScratchpad(const LayoutScratchpad&);
    LayoutScratchpad& operator=(const LayoutScratchpad&);
};

LayoutScratchpad gLayoutScratchpad;

///////////////////////////////////////////////////////////////////////////////
// (misc)
///////////////////////////////////////////////////////////////////////////////

/// GetBaselineAndDescent
///
/// Calculates the max baseline and descent values for an array of glyphs which
/// possible use differening fonts, each of which would likely have differening
/// font metrics.
///
/// To consider: Expose this function for external use.
///
void GetBaselineAndDescent(GlyphAttributes* pGA, uint32_t nGASize, LayoutMetrics* pLayoutMetrics)
{
    Font*       pFontCurrent = NULL;
    FontMetrics fontMetrics;

    pLayoutMetrics->mfBaseline = 0;
    pLayoutMetrics->mfDescent  = 0;

    for(const GlyphAttributes* const pGAEnd = pGA + nGASize; pGA < pGAEnd; ++pGA)
    {
        if(!pFontCurrent || (pFontCurrent != pGA->mpFont)) // If we need to re-evaluate the FontMetrics.
        {
            pFontCurrent = pGA->mpFont;

            if(pFontCurrent)
                pFontCurrent->GetFontMetrics(fontMetrics);
            else
                memset(&fontMetrics, 0, sizeof(FontMetrics));
        }

        if(pLayoutMetrics->mfBaseline < fontMetrics.mfBaseline)
           pLayoutMetrics->mfBaseline = fontMetrics.mfBaseline;

        if(pLayoutMetrics->mfDescent > fontMetrics.mfDescent)
           pLayoutMetrics->mfDescent = fontMetrics.mfDescent;
    }
}

///////////////////////////////////////////////////////////////////////////////
// Layout
///////////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
// Layout
//
Layout::Layout()
  : mLayoutSettings()
{
    // Empty
}

///////////////////////////////////////////////////////////////////////////////
// ~Layout
//
Layout::~Layout()
{
    // Empty
}

///////////////////////////////////////////////////////////////////////////////
// SetLayoutSettings
//
void Layout::SetLayoutSettings(const LayoutSettings* pLayoutSettings)
{
    if(pLayoutSettings)
        mLayoutSettings = *pLayoutSettings;
    else
        mLayoutSettings = LayoutSettings(); // Construct a default layout settings and assign it to mLayoutSettings.

    // To do: Set mLayoutSettings.mScript if mScript < kScriptBegin
    // To do: Set mLayoutSettings.mDirection if mDirection != LTR or RTL.
}

///////////////////////////////////////////////////////////////////////////////
// SetLayoutFonts
//
void Layout::SetLayoutFonts(const TextStyle* pTextStyle, LayoutSettings* pLayoutSettings, FontServer* pFontServer)
{
    if(!pLayoutSettings)
        pLayoutSettings = &mLayoutSettings;

    if(!pTextStyle)
        pTextStyle = &pLayoutSettings->mTextStyleDefault;

    if(!pFontServer)
    {
        EA_ASSERT(GetFontServer(false)); // Assert that there is a font server.
        pFontServer = GetFontServer(true); // Get the font server, creating it if necessary.
    }

    // Free existing fonts.
    pLayoutSettings->mFontSelection.clear();
    pFontServer->GetFont(pTextStyle, pLayoutSettings->mFontSelection, kScriptLatin, true);
}

AnalysisArray& GetLayoutLineAnalysisArray();

            #ifdef EATEXT_VERTICAL_ENABLED
            #else
            #endif

AnalysisArray& GetParagraphAnalysisArray();

///////////////////////////////////////////////////////////////////////////////
// GetNominalBaseline
//
float Layout::GetTextLayoutMetrics(const Char* pText, uint32_t nTextSize, 
                                    const TextStyle* pTextStyle, 
                                    LayoutMetrics* pLayoutMetrics)
{
    EA::Thread::AutoFutex autoMutex(gLayoutScratchpad.mMutex);

    LayoutTextLine(pText, nTextSize, 0, 0, pTextStyle, gLayoutScratchpad.mGlyphDisplayEntryArray, LayoutScratchpad::kBufferSize, pLayoutMetrics);

    return pLayoutMetrics->mfSpace;
}

float Layout::GetNominalBaseline(const TextStyle* pTextStyle) const
{
    float                 fResult = 0;
    LayoutSettings        layoutSettings;
    const LayoutSettings* pSettings;

    if(pTextStyle)
    {
        pSettings = &layoutSettings;

        // Since we're passing in the layout settings to use, we're not really
        // modifying any instance vars.
        const_cast<Layout*>(this)->SetLayoutFonts(pTextStyle, &layoutSettings);
    }
    else
        pSettings = &mLayoutSettings;

    for(FontSelection::iterator it = pSettings->mFontSelection.begin(), itEnd = pSettings->mFontSelection.end(); it != itEnd; ++it)
    {
        Font* const pFont = *it;

        if(pFont)
        {
            FontMetrics fontMetrics;

            pFont->GetFontMetrics(fontMetrics);
            fResult = eastl::max_alt(fResult, fontMetrics.mfBaseline);
        }
    }

    return fResult;
}

///////////////////////////////////////////////////////////////////////////////
// GetNominalDescent
//
float Layout::GetNominalDescent(const TextStyle* pTextStyle) const
{
    float                 fResult = 0;
    LayoutSettings        layoutSettings;
    const LayoutSettings* pSettings;

    if(pTextStyle)
    {
        pSettings = &layoutSettings;

        // Since we're passing in the layout settings to use, we're not really
        // modifying any instance vars.
        const_cast<Layout*>(this)->SetLayoutFonts(pTextStyle, &layoutSettings);
    }
    else
        pSettings = &mLayoutSettings;

    for(FontSelection::iterator it = pSettings->mFontSelection.begin(), itEnd = pSettings->mFontSelection.end(); it != itEnd; ++it)
    {
        Font* const pFont = *it;

        if(pFont)
        {
            FontMetrics fontMetrics;
            pFont->GetFontMetrics(fontMetrics);
            fResult = eastl::min_alt(fResult, static_cast<float>(floor(fontMetrics.mfDescent)));
        }
    }

    return fResult;
}

AnalysisArray& GetLineBreakAnalysysArray();

///////////////////////////////////////////////////////////////////////////////
// CalculateLineBreak
//
uint32_t Layout::CalculateLineBreak(const Char* pText, uint32_t nTextSize, float fSpace, 
                                  const TextStyle* pTextStyle, 
                                  LayoutMetrics* pLayoutMetrics)
{
    EA::Thread::AutoFutex autoMutex(gLayoutScratchpad.mMutex);

    TextRun         textRun(pText, (uint32_t)nTextSize);
    AnalysisArray&  analysisArray = GetLineBreakAnalysysArray();
    analysisArray.clear();
    uint32_t        nLineSize;
    float           fLineSpace;

    // EA_ASSERT(!mLayoutSettings.mFontSelection.empty()); Possibly enable this assert.
    if(mLayoutSettings.mFontSelection.empty())
        SetLayoutFonts(pTextStyle);

    EA_ASSERT_MESSAGE(!mLayoutSettings.mFontSelection.empty(), "Layout::CalculateLineBreak: No fonts to work with.");

    const uint32_t nAnalysisCount =    AnalyzeText(&textRun, 1, analysisArray, NULL);
  /*const uint32_t nGlyphCount    = */ ShapeGlyphs(&textRun, 1, gLayoutScratchpad.mGlyphIndexArray, &analysisArray.front(), nAnalysisCount, gLayoutScratchpad.mGlyphAttributesArray, LayoutScratchpad::kBufferSize, gLayoutScratchpad.mTextIndexArray);
  /*const uint32_t nLineCount     = */ LineBreakText(&textRun, 1, 0, nTextSize, gLayoutScratchpad.mGlyphIndexArray, &analysisArray, gLayoutScratchpad.mGlyphAttributesArray, gLayoutScratchpad.mTextIndexArray, fSpace, &nLineSize, 1, &fLineSpace);

    if(pLayoutMetrics)
    {
        pLayoutMetrics->mnSize      = nLineSize;
        pLayoutMetrics->mfSpace     = fLineSpace;
        pLayoutMetrics->mnLineCount = 1;

        // We make an assumption that the glyph generation above is consistent with our space identification here.
        // We want to convert a glyph count to a text count.
        uint32_t nVisibleSize = nLineSize;

        // Walk from the end of the text towards the beginning, looking for the first non-space char. 
        // Most of the time, this loop runs only one or two times.
        while(nVisibleSize > 0)
        {
            if(!IsSpace(pText[nVisibleSize - 1], kSTAll, false))
                break;
            --nVisibleSize;
        }

        pLayoutMetrics->mnVisibleSize  = nVisibleSize;
        pLayoutMetrics->mfVisibleSpace = fLineSpace;

        if(nVisibleSize)
        {
            const uint32_t nVisibleGlyphCount = gLayoutScratchpad.mGlyphIndexArray[nVisibleSize - 1] + 1;
            const uint32_t nLineGlyphCount    = gLayoutScratchpad.mGlyphIndexArray[nLineSize    - 1] + 1;

            for(const GlyphAttributes *pGlyphAttributes    = gLayoutScratchpad.mGlyphAttributesArray + nVisibleGlyphCount, 
                                      *pGlyphAttributesEnd = gLayoutScratchpad.mGlyphAttributesArray + nLineGlyphCount; 
                pGlyphAttributes < pGlyphAttributesEnd; ++pGlyphAttributes)
            {
                pLayoutMetrics->mfVisibleSpace -= pGlyphAttributes->mfAdvance;
            }
        }
    }

    return nLineSize;
}


///////////////////////////////////////////////////////////////////////////////
// GetParagraphBoundary
//
uint32_t Layout::GetParagraphBoundary(const TextRun* pTextRunArray, uint32_t nTextRunArraySize, 
                                    uint32_t* pParagraphDelimiterIndex, uint32_t* pParagraphEndIndex)
{
    TextRunIterator it(pTextRunArray, (uint32_t)nTextRunArraySize);
    uint32_t          d(0), e(0);

    if(!it.Empty())
    {
        do{
            ++e;
            const Char c = *it;         // We look for any of the following sequences:
                                        //    \r
            if(c == '\r')               //    \r\n
            {                           //    \n
                ++it;                   //    \x2029 (Unicode paragraph separator)
                if(*it == '\n')
                    ++e;
                break;
            }
            else if(c == '\n' || c == 0x2029)
                break;

            ++d;
            ++it;
        } while(*it != kCharInvalid);
    }

    if(pParagraphDelimiterIndex)
        *pParagraphDelimiterIndex = d;

    if(pParagraphEndIndex)
        *pParagraphEndIndex = e;

    return e;
}

///////////////////////////////////////////////////////////////////////////////
// GetTextProperties
//
void Layout::GetTextProperties(const TextRun* pTextRunArray, uint32_t nTextRunArraySize, TextProperties& textProperties)
{
    memset(&textProperties, 0, sizeof(textProperties)); // An optimizing compiler with intrinsics enabled will optimize this.

    TextRunIterator  it(pTextRunArray, (uint32_t)nTextRunArraySize);
    ScriptProperties sp;

    if(!it.Empty())
    {
        do{
            // This is not an ideal mechanism. To properly implement this function, we need 
            // to look at individual character properties and not the properties of the scripts
            // each character belongs to. The code below is thus merely guessing what the 
            // properties are, though the guesses aren't likely to be terrible. 
            // To do: Improve this function when our EATextUnicode functionality is capable.
            const Char   c = *it;
            const Script s = GetScriptFromChar(c);

            GetScriptProperties(s, &sp, true);

            if(sp.mbNumericChars)
                textProperties.mbNumericChars = true;
            if(sp.mbControlChars)
                textProperties.mbControlChars = true;
            if(sp.mbAmbiguousChars)
                textProperties.mbAmbiguousChars = true;
            if(sp.mbPrivateChars)
                textProperties.mbPrivateChars = true;
            if(sp.mbComplex)
                textProperties.mbComplex = true;
            if(sp.mbRTL)
                textProperties.mbRTLChars = true;
            else
            {
                //textProperties.mbNeutralChars = true;
                textProperties.mbLTRChars = true;
            }

            if(sp.mbComplex)
                textProperties.mbClusters = true;

            ++it;
        } while(*it != kCharInvalid);
    }
}

///////////////////////////////////////////////////////////////////////////////
// AnalyzeText
//
uint32_t Layout::AnalyzeText(const TextRun* pTextRunArray, uint32_t nTextRunArraySize, 
                            AnalysisArray& analysisArray, const TextState* /*pTextState*/)
{
    // For the time being, we support only Latin script and assume all text is Latin or equivalent.
    // Once we get up and running we will fill out this function to be proper.
    // To do: Provide support for a config option called EATEXT_LATIN_ONLY or similar which
    //        always does simple analysis.
    analysisArray.resize(analysisArray.size() + 1);
    Analysis& analysis = analysisArray.back();

    for(const TextRun *pTextRunCurrent = pTextRunArray, *pTextRunEnd = pTextRunArray + nTextRunArraySize; pTextRunCurrent < pTextRunEnd; ++pTextRunCurrent)
        analysis.mnLength += pTextRunArray->mnTextSize;

    analysis.mnPosition = 0;
    analysis.mTextState.mnLevel = 0;
    analysis.mTextState.mbForcedDirection = 0;
    analysis.mTextState.mbSwapInhibited = 0;
    analysis.mTextState.mbDisableNationalDigits = 0;
    analysis.mScript = kScriptLatin;
    analysis.mnParity = 0;
    analysis.mnParentParity = 0;
    analysis.mbJoinBefore = 0;
    analysis.mbJoinAfter = 0;

    return 1;
}

                #if EATEXT_VERTICAL_ENABLED
                #else
                #endif
        #if (EATEXT_KERNING_SUPPORT > 0)
        #endif

uint32_t GetWord(TextRunIterator& it, Char& cWordEnd)
{
    if(!it.AtEnd()) // If there is anything to process...
    {
        LineBreakIterator lbi(it);
        const uint32_t    startPosition(it.GetPosition());
        const uint32_t    breakPosition(lbi.GetNextLineBreak());

        cWordEnd = it[breakPosition - 1];
        it.SetPosition(breakPosition);

        return (breakPosition - startPosition);
    }

    cWordEnd = 0;
    return 0;
}

inline bool IsCharNewline(Char c)
{
    return (c == '\n') || (c == 0x2029); // We ignore '\r' because it always precedes '\n' in conventional text.
}

///////////////////////////////////////////////////////////////////////////////
// OrderText
//
void Layout::OrderText(const Analysis* /*pAnalysisArrayInput*/, uint32_t /*nAnalysisArrayInputSize*/, Analysis* /*pAnalysisArrayOutput*/)
{
    // We don't yet support reordering of text (which means we don't yet support bidirectional text).
    // But we will support it eventually. In the meantime, this function is a no-op.
}

///////////////////////////////////////////////////////////////////////////////
// PlaceGlyphs
//
uint32_t Layout::PlaceGlyphs(const Analysis* pAnalysisArray, uint32_t nAnalysisArraySize, const uint32_t* pGlyphIndexArray,
                            const GlyphAttributes* pGlyphAttributesArray, uint32_t /*nGlyphAttributesArraySize*/, 
                            float x, float y, GlyphDisplayEntry* pGlyphDisplayEntryArray)
{
    GlyphDisplayEntry* pGlyphDisplayEntryCurrent = pGlyphDisplayEntryArray;

    float xCurrent = x;

    // Right now we assume that all text is left to right. So we just place glyphs sequentially.
    // To do this properly, we need to place the RTL analyses backwards. Also, we support horizontal
    // output only for the time being. We will rectify this once the system is up and running.
    for(uint32_t i = 0; i < nAnalysisArraySize; i++)
    {
        const Analysis& analysis = pAnalysisArray[i];

        const uint32_t nGlyphIndexBegin = pGlyphIndexArray[analysis.mnPosition];
        const uint32_t nGlyphIndexEnd   = pGlyphIndexArray[analysis.mnPosition + analysis.mnLength];

        const GlyphAttributes* pGlyphAttributesBegin   = pGlyphAttributesArray + nGlyphIndexBegin;
        const GlyphAttributes* pGlyphAttributesCurrent = pGlyphAttributesBegin;
        const GlyphAttributes* pGlyphAttributesEnd     = pGlyphAttributesArray + nGlyphIndexEnd;

        while(pGlyphAttributesCurrent < pGlyphAttributesEnd)
        {
            pGlyphDisplayEntryCurrent->mpFont    = pGlyphAttributesCurrent->mpFont;
            pGlyphDisplayEntryCurrent->mfPenX    = xCurrent;
            pGlyphDisplayEntryCurrent->mfPenY    = y;
            pGlyphDisplayEntryCurrent->mfX1      = xCurrent + pGlyphAttributesCurrent->mfX1;
            pGlyphDisplayEntryCurrent->mfY1      = y        + pGlyphAttributesCurrent->mfY1; // Don't need to adjust for yscale because glyph attributes already have that built in.
            pGlyphDisplayEntryCurrent->mfX2      = xCurrent + pGlyphAttributesCurrent->mfX2;
            pGlyphDisplayEntryCurrent->mfY2      = y        + pGlyphAttributesCurrent->mfY2;
            pGlyphDisplayEntryCurrent->mfAdvance = pGlyphAttributesCurrent->mfAdvance;
            pGlyphDisplayEntryCurrent->mGLA      = pGlyphAttributesCurrent->mGLA;
            pGlyphDisplayEntryCurrent->mGlyphId  = pGlyphAttributesCurrent->mGlyphId;

            xCurrent += pGlyphAttributesCurrent->mfAdvance;
            pGlyphAttributesCurrent++;
            pGlyphDisplayEntryCurrent++;
        }
    }

    return (uint32_t)(pGlyphDisplayEntryCurrent - pGlyphDisplayEntryArray);
}

        #ifdef EATEXT_VERTICAL_ENABLED
        #endif
        #ifdef EATEXT_VERTICAL_ENABLED
        #endif

///////////////////////////////////////////////////////////////////////////////
// ShutdownLayout
//
EATEXT_API void ShutdownLayout()
{
    AnalysisArray& lineAnalysisArray = GetLayoutLineAnalysisArray();
    lineAnalysisArray.set_capacity(0);

    AnalysisArray& breakAnalysisArray = GetLineBreakAnalysysArray();
    breakAnalysisArray.set_capacity(0);

    AnalysisArray& paragraphAnalysisArray = GetParagraphAnalysisArray();
    paragraphAnalysisArray.set_capacity(0);
}

} // namespace Text

} // namespace EA

#endif // EATEXT_LAYOUT_ENABLED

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

} // namespace Text

} // namespace EA

///////////////////////////////////////////////////////////////////////////////
// EATextPolygonFont.cpp
//
// By Paul Pedriana - 2004
//
///////////////////////////////////////////////////////////////////////////////

#include <EAText/EATextPolygonFont.h>
#include <EAText/EATextFont.h>
#include <EAIO/EAStreamMemory.h>
#include <EAIO/EAStreamAdapter.h>
#include <EAStdC/EAString.h>
using namespace EA::StdC;
#include <EASTL/string.h>
#include <EASTL/fixed_string.h>
#include <stdio.h>
#include EA_ASSERT_HEADER

namespace EA
{

namespace Text
{

namespace PolygonFontInternal
{
    inline uint16_t ReadFromBigEndianUint16(const void* pData)
    {
        return (uint16_t)((uint32_t)(((const uint8_t*)pData)[0] << 8) | 
                          (uint32_t)(((const uint8_t*)pData)[1] << 0));
    }

    inline uint32_t ReadFromBigEndianUint32(const void* pData)
    {
        return (uint32_t)((uint32_t)(((const uint8_t*)pData)[0] << 24) | 
                          (uint32_t)(((const uint8_t*)pData)[1] << 16) | 
                          (uint32_t)(((const uint8_t*)pData)[2] <<  8) | 
                          (uint32_t)(((const uint8_t*)pData)[3] <<  0));
    }

    inline float ReadFromBigEndianFloat(const void* pData)
    {
        union FloatUint32 { uint32_t i; float f; } u;

        // Working with floating point values is safe here because 
        // at no time does the FPU see an invalid swizzled float.
        u.i = ReadFromBigEndianUint32(pData);
        return u.f;
    }
}

// FontFileLineReader
//
// Reads lines from a font file/stream consectively.
// This reader always reads linearly in the file unless a pathological situation occurs.
//
struct FontFileLineReader
{
    // This space may be too large for some stacks. 
    // To consider: Hook this up to the user-supplied allocator.
    static const uint32_t kBufferSize = 4095;
    eastl::fixed_string<char8_t,  kBufferSize + 1, true> mBuffer8;

    EA::IO::size_type ReadLine(EA::IO::IStream* pIS);
};

// ReadLine
//
// This is a variation of the IO::ReadLine function. It's purpose is to deal with 
// the possibility of binary data on a line. We could encode the binary data in some 
// kind of encoding format, but that would increase the size of the file, but file
// size is very important to us, as it affects application load times from DVD.
// 
// We just read lines as per the IO::ReadLine function. The only difference is that 
// there is an additional provision to have the line begin with the line size instead
// of the text of the line. If the line begins with a \t char, then the folowing eight 
// digits are presumed to the 0-terminated integral length of the remaining characters
// on the line, including the terminating \n.
// Example file with the third line using an explicit line size:
//    blah: abcd\n
//    blah: abcd\n
//    \t      11\0blah: abcd\n
//    blah: abcd\n
//    blah: abcd\n
EA::IO::size_type FontFileLineReader::ReadLine(EA::IO::IStream* pIS)
{
    using namespace EA::IO;

    char8_t   cCurrent;
    size_type nCount(0); // Number of chars in the line, not including the line end characters(s).
    size_type nRead(0);  // Number of chars successfully read from stream. Will be >= nCount (due to presence of newlines).
    size_type nResult;

    mBuffer8.resize(0);

    for(;;)
    {
        nResult = pIS->Read(&cCurrent, sizeof(cCurrent));

        if(nResult == sizeof(cCurrent))
        {
            ++nRead;

            if((nRead == 1) && (cCurrent == '\t')) // If this is the first character and it is a tab...
            {
                // We read the entire rest of the line in one shot
                char lineSize[8];

                pIS->Read(&lineSize, 8);
                nCount = atoi(lineSize);
                mBuffer8.resize((eastl_size_t)nCount);

                pIS->Read((char*)mBuffer8.data(), nCount);

                return nCount;
            }

            if((cCurrent == '\r') || (cCurrent == '\n'))
            {
                if(cCurrent == '\r') // If we have a "\r", then we read again, expecting a "\n".
                {
                    char8_t cNext;
                    nResult = (size_type)pIS->Read(&cNext, sizeof(cNext));
                }

                break;
            }
            else
            {
                mBuffer8.push_back(cCurrent);
                ++nCount;
            }
        }
        else // Else we are done.
        {
            if(nRead == 0)
                nCount = kSizeTypeDone;

            break;
        }
    }

    return nCount;
}

PolygonGlyph::PolygonGlyph()
  : mnBackFaceVertexStart(0),
    mnBackFaceIndexStart(0),
    mVertexArray(EATEXT_ALLOC_PREFIX "PolygonGlyph"),
    mIndexArray(EATEXT_ALLOC_PREFIX "PolygonGlyph")
{
    // Empty
}

bool PolygonFont::Open(IO::IStream* pStream)
{
	#if EATEXT_THREAD_SAFETY_ENABLED
		EA::Thread::AutoFutex autoMutex(mMutex);
	#endif

    //using namespace EA::StdC;
    using namespace EA::Text::PolygonFontInternal;

    bool                bResult = false;
    IO::size_type       size;
    eastl_size_t        pos;
    const IO::size_type posSaved = (IO::size_type)pStream->GetPosition();
    FontFileLineReader  reader;

    // Long lines wrap to the next line, so we shouldn't run out of space during the read.
    while((size = reader.ReadLine(pStream)) < EA::IO::kSizeTypeDone)    
    {
        pos = reader.mBuffer8.find(':');

        if(pos < reader.mBuffer8.length())
        {
            // Move past any whitespace after the ':' char.
            reader.mBuffer8[pos] = 0;
            pos = reader.mBuffer8.find_first_not_of(" \t", pos + 1);
            const char8_t* pData8 = reader.mBuffer8.c_str() + (pos < reader.mBuffer8.length() ? pos : reader.mBuffer8.length());
            
            if(Stricmp(reader.mBuffer8.c_str(), "Family") == 0)
                Strlcpy(mFontDescription.mFamily, pData8, kFamilyNameCapacity);
            else if(Stricmp(reader.mBuffer8.c_str(), "Size") == 0)
                mFontDescription.mfSize = (float)Atof(pData8);
            else if(Stricmp(reader.mBuffer8.c_str(), "Style") == 0)
            {
                if(Stristr(pData8, "italic"))
                    mFontDescription.mStyle = kStyleItalic;
                else if(Stristr(pData8, "oblique"))
                    mFontDescription.mStyle = kStyleOblique;
                else
                    mFontDescription.mStyle = kStyleNormal;
            }
            else if(Stricmp(reader.mBuffer8.c_str(), "Weight") == 0)
                mFontDescription.mfWeight = (float)Atof(pData8);
            else if(Stricmp(reader.mBuffer8.c_str(), "Stretch") == 0)
                mFontDescription.mfStretch = (float)Atof(pData8);
            else if(Stricmp(reader.mBuffer8.c_str(), "Smooth") == 0)
            {
                if(Stristr(pData8, "Yes"))
                    mFontDescription.mSmooth = kSmoothEnabled;
                else
                    mFontDescription.mSmooth = kSmoothNone;
            }
            else if(Stricmp(reader.mBuffer8.c_str(), "Variant") == 0)
            {
                if(Stristr(pData8, "SmallCaps"))
                    mFontDescription.mVariant = kVariantSmallCaps;
                else
                    mFontDescription.mVariant = kVariantNormal;
            }
            else if(Stricmp(reader.mBuffer8.c_str(), "FixedPitch") == 0)
            {
                if(Stristr(pData8, "Enabled") == 0)
                {
                    mFontMetrics.mPitch     = kPitchFixed; 
                    mFontDescription.mPitch = kPitchFixed;
                }
                else
                {
                    mFontMetrics.mPitch     = kPitchVariable; 
                    mFontDescription.mPitch = kPitchVariable;
                }
            }
            else if(Stricmp(reader.mBuffer8.c_str(), "HAdvanceXMax") == 0)
                mFontMetrics.mfHAdvanceXMax = (float)Atof(pData8);
            else if(Stricmp(reader.mBuffer8.c_str(), "VAdvanceYMax") == 0)
                mFontMetrics.mfVAdvanceYMax = (float)Atof(pData8);
            else if(Stricmp(reader.mBuffer8.c_str(), "Ascent") == 0)
                mFontMetrics.mfAscent = (float)Atof(pData8);
            else if(Stricmp(reader.mBuffer8.c_str(), "Descent") == 0)
                mFontMetrics.mfDescent = (float)Atof(pData8);
            else if(Stricmp(reader.mBuffer8.c_str(), "Leading") == 0)
                mFontMetrics.mfLeading = (float)Atof(pData8);
            else if(Stricmp(reader.mBuffer8.c_str(), "Baseline") == 0)
                mFontMetrics.mfBaseline = (float)Atof(pData8);
            else if(Stricmp(reader.mBuffer8.c_str(), "LineHeight") == 0)
                mFontMetrics.mfLineHeight = (float)Atof(pData8);
            else if(Stricmp(reader.mBuffer8.c_str(), "XHeight") == 0)
                mFontMetrics.mfXHeight = (float)Atof(pData8);
            else if(Stricmp(reader.mBuffer8.c_str(), "CapsHeight") == 0)
                mFontMetrics.mfCapsHeight = (float)Atof(pData8);
            else if(Stricmp(reader.mBuffer8.c_str(), "UnderlinePosition") == 0)
                mFontMetrics.mfUnderlinePosition = (float)Atof(pData8);
            else if(Stricmp(reader.mBuffer8.c_str(), "UnderlineThickness") == 0) // bmpFont files previously misspelled this as "UnderlingThickness".
                mFontMetrics.mfUnderlineThickness = (float)Atof(pData8);
            else if(Stricmp(reader.mBuffer8.c_str(), "StrikethroughPosition") == 0)
                mFontMetrics.mfLinethroughPosition = (float)Atof(pData8);
            else if(Stricmp(reader.mBuffer8.c_str(), "StrikethroughThickness") == 0)
                mFontMetrics.mfLinethroughThickness = (float)Atof(pData8);
            else if(Stricmp(reader.mBuffer8.c_str(), "GlyphMetricsMap") == 0)
            {
                bool    bShouldReadAnotherLine;
                //int32_t nEntryCount = AtoI328(pData8); // We don't need this.

                while(*pData8 != ' ') // Skip past the entry count digits.
                    pData8++;

                do{ // Read each line
                    bShouldReadAnotherLine = false;

                    do{ // Read the entries within each line.
                        unsigned        glyphId;
                        GlyphMetrics    gm;
                        const int       nFieldCount = EA::StdC::Sscanf(pData8, "%u %f %f %f %f %f", 
                                                                        &glyphId, &gm.mfSizeX, &gm.mfSizeY, 
                                                                        &gm.mfHBearingX, &gm.mfHBearingY, &gm.mfHAdvanceX);
                        (void)nFieldCount;
                        EA_ASSERT(nFieldCount == 6);
                        mGlyphMetricsMap.insert(GlyphMetricsMap::value_type((GlyphId)glyphId, gm));

                        pData8 = Strchr(pData8, ',');
                    } while(pData8++ && (pData8 < (reader.mBuffer8.data() + reader.mBuffer8.length())));

                    // To read multi-line glyph metric map.
                    if(reader.mBuffer8[(eastl_size_t)size - 1] == ',')
                    {
                        bShouldReadAnotherLine = true;

                        size = reader.ReadLine(pStream);
                        pData8 = reader.mBuffer8.c_str();
                    }
                } while(bShouldReadAnotherLine);
            }
            else if(Stricmp(reader.mBuffer8.c_str(), "CharMapSet") == 0)
            {
                bool bShouldReadAnotherLine;

                while(*pData8 != ' ') // Skip past the entry count digits.
                    pData8++;

                do{ // Read each line
                    bShouldReadAnotherLine = false;

                    do{ // Read the entries within each line.
                        unsigned character;
                        unsigned glyphId; 

                        const int nFieldCount = EA::StdC::Sscanf(pData8, "%u %u", &character, &glyphId);
                        (void)nFieldCount;
                        EA_ASSERT(nFieldCount == 2);
                        mCharGlyphMap.insert(CharGlyphMap::value_type((Char)character, (GlyphId)glyphId));

                        pData8 = Strchr(pData8, ',');
                    } while(pData8++ && (pData8 < (reader.mBuffer8.data() + reader.mBuffer8.length())));

                    // To read multi-line glyph metric map.
                    if(reader.mBuffer8[(eastl_size_t)size - 1] == ',')
                    {
                        bShouldReadAnotherLine = true;

                        size = reader.ReadLine(pStream);
                        pData8 = reader.mBuffer8.c_str();
                    }
                } while(bShouldReadAnotherLine);
            }
            else if(Stristr(reader.mBuffer8.c_str(), "Glyph") == reader.mBuffer8.c_str())
            {
                if(!mbUserGlyphInfo)
                {
                    Allocator::ICoreAllocator* const pAllocator = mPolygonGlyphMap.get_allocator().get_allocator();

                    const uint32_t glyphId = AtoU32(reader.mBuffer8.c_str() + 5); // reader.mBuffer8 looks something like "Glyph37: # # # #, array array"

                    unsigned vertexArraySize;
                    unsigned indexArraySize;
                    unsigned backFaceVertexStart;
                    unsigned backFaceIndexStart;

                    const int nFieldCount = EA::StdC::Sscanf(pData8, "%u %u %u %u", &vertexArraySize, &indexArraySize, &backFaceVertexStart, &backFaceIndexStart);
                    EA_ASSERT(nFieldCount == 4); (void)nFieldCount;

                    // Set up the PolygonGlyph
                    PolygonGlyphPtr& glyphPtr = mPolygonGlyphMap[(uint16_t)glyphId];
                    glyphPtr.mpPolygonGlyph = (PolygonGlyph*)pAllocator->Alloc(sizeof(PolygonGlyph), "PolygonGlyph", 0);

                    if(glyphPtr.mpPolygonGlyph)
                    {
                        // Use placement new to construct the PolygonGlyph.
                        glyphPtr.mpPolygonGlyph = new(glyphPtr.mpPolygonGlyph) PolygonGlyph;

                        if(vertexArraySize) // Some glyphs have no geometry (e.g. the space char)
                        {
                            PolygonGlyph& glyph = *glyphPtr.mpPolygonGlyph;

                            glyph.mVertexArray.resize(vertexArraySize);
                            glyph.mIndexArray.resize(indexArraySize);

                            // Skip past the above-read values.
                            pData8 = Strchr(pData8, ',') + 1;

                            // Copy the vertex data.
                            const float* pVertexData = (const float*)pData8;

                            for(uint32_t v = 0; v < vertexArraySize; v++)
                            {
                                glyph.mVertexArray[v].mX  = ReadFromBigEndianFloat(pVertexData++);
                                glyph.mVertexArray[v].mY  = ReadFromBigEndianFloat(pVertexData++);
                                glyph.mVertexArray[v].mZ  = ReadFromBigEndianFloat(pVertexData++);
                                glyph.mVertexArray[v].mNX = ReadFromBigEndianFloat(pVertexData++);
                                glyph.mVertexArray[v].mNY = ReadFromBigEndianFloat(pVertexData++);
                                glyph.mVertexArray[v].mNZ = ReadFromBigEndianFloat(pVertexData++);
                            }

                            // Copy the index data.
                            const uint16_t* const pIndexData = (const uint16_t*)(const char*)pVertexData;

                            for(eastl_size_t i = 0; i < indexArraySize; i++)
                                glyph.mIndexArray[i] = ReadFromBigEndianUint16(pIndexData + i);
                        }
                    }
                }
            }
        }
    }

    bResult = (!mCharGlyphMap.empty() && !mGlyphMetricsMap.empty());

    if(bResult)
    {
        // Set up mSupportedScriptSet.
        SetupSupportedScriptSet();

        // Set up mReplacementGlyphId.
        mReplacementGlyphId = mGlyphMetricsMap.begin()->first;
        Char c = '_';
        GetGlyphIds(&c, 1, &mReplacementGlyphId, false);

        // Add a kGlyphIdZeroWidth glyph.
        GlyphMetrics gmZeroWidth;
        memset(&gmZeroWidth, 0, sizeof(gmZeroWidth));
        mGlyphMetricsMap.insert(GlyphMetricsMap::value_type(kGlyphIdZeroWidth, gmZeroWidth));

        // We don't create a mPolygonGlyphMap entry for kGlyphIdZeroWidth, as we simply use the glyph for the space char.
    }

    // Restore the original stream position.
    pStream->SetPosition((EA::IO::off_type)posSaved);

    return bResult;
}

PolygonFont::PolygonFont(Allocator::ICoreAllocator* pCoreAllocator)
  : Font(pCoreAllocator),
    mbUserGlyphInfo(false),
    mFontDescription(),
    mFontMetrics(),
    mGlyphBitmap(),
    mGlyphMetricsMap(EA::Allocator::EASTLICoreAllocator(EATEXT_ALLOC_PREFIX "PolygonFont/GlyphMetricsMap", mpCoreAllocator)),
    mPolygonGlyphMap(EA::Allocator::EASTLICoreAllocator(EATEXT_ALLOC_PREFIX "PolygonFont/GlyphMetricsMap", mpCoreAllocator)),
    mCharGlyphMap   (EA::Allocator::EASTLICoreAllocator(EATEXT_ALLOC_PREFIX "PolygonFont/GlyphMetricsMap", mpCoreAllocator))
{
    // Empty
}

PolygonFont::~PolygonFont()
{
    PolygonFont::Close(); 
}

void PolygonFont::SetAllocator(Allocator::ICoreAllocator* pCoreAllocator)
{
    Font::SetAllocator(pCoreAllocator);

    mGlyphMetricsMap.get_allocator().set_allocator(pCoreAllocator);
    mPolygonGlyphMap.get_allocator().set_allocator(pCoreAllocator);
    mCharGlyphMap   .get_allocator().set_allocator(pCoreAllocator);
}

void PolygonFont::SetOption(int32_t option, int32_t value)
{
    if(option == kOptionUserGlyphInfo)
        mbUserGlyphInfo = (value != 0);
}

bool PolygonFont::Open(const void* pSourceData, uint32_t nSourceSize)
{
    Allocator::ICoreAllocator* const pAllocator = mPolygonGlyphMap.get_allocator().get_allocator();

    IO::MemoryStream memoryStream((void*)pSourceData, nSourceSize, true, false, pAllocator);

    return Open(&memoryStream);
}

Font::BitmapFormat PolygonFont::GetBitmapFormat() const
{
    return kBFNone;
}

FontType PolygonFont::GetFontType()
{
    return kFontTypePolygon;
}

OTF* PolygonFont::GetOTF()
{
    return NULL; // Currently we have no means to access the originating .ttf OpenType information.
}

bool PolygonFont::GetFontDescription(FontDescription& fontDescription)
{
    fontDescription = mFontDescription;
    return true;
}

bool PolygonFont::GetFontMetrics(FontMetrics& fontMetrics)
{
    fontMetrics = mFontMetrics;
    return true;
}

uint32_t PolygonFont::GetGlyphIds(const Char* pCharArray, uint32_t nCharArrayCount, GlyphId* pGlyphIdArray, 
                                    bool bUseReplacementGlyph, const uint32_t nGlyphIdStride, bool bWriteInvalidGlyphs)
{
    GlyphId     glyphId;    // Scratch memory in case pGlyphIdArray is NULL.
    const Char* pChar       = pCharArray;
    const Char* pCharEnd    = pCharArray + nCharArrayCount;
    GlyphId*    pGlyphId    = pGlyphIdArray ? pGlyphIdArray : &glyphId;
    uint32_t    glyphCount  = 0;

    while(pChar < pCharEnd)
    {
        CharGlyphMap::const_iterator it = mCharGlyphMap.find(*pChar);

        bool bGlyphOK = it != mCharGlyphMap.end();

        if(bGlyphOK) // The large majority of the time this will be true.
            *pGlyphId = it->second;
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

uint32_t PolygonFont::GetGlyphIds(const char8_t* pCharArray, uint32_t nCharArrayCount, GlyphId* pGlyphIdArray, 
                                    bool bUseReplacementGlyph, const uint32_t nGlyphIdStride, bool bWriteInvalidGlyphs)
{
    GlyphId        glyphId;    // Scratch memory in case pGlyphIdArray is NULL.
    const char8_t* pChar       = pCharArray;
    const char8_t* pCharEnd    = pCharArray + nCharArrayCount;
    GlyphId*       pGlyphId    = pGlyphIdArray ? pGlyphIdArray : &glyphId;
    uint32_t       glyphCount  = 0;

    while(pChar < pCharEnd)
    {
        CharGlyphMap::const_iterator it = mCharGlyphMap.find((uint8_t)*pChar);

        bool bGlyphOK = it != mCharGlyphMap.end();

        if(bGlyphOK) // The large majority of the time this will be true.
            *pGlyphId = it->second;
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

float PolygonFont::GetSize() const
{
    return mFontDescription.mfSize;
}

bool PolygonFont::SetTransform(float /*f00*/, float /*f01*/, float /*f10*/, float /*f11*/)
{
    // We currently don't support runtime transformation modifications.
    // We can implement this by simply transforming the points of all glyphs.
    return false;
}

bool PolygonFont::SetTransform(float /*fSize*/, float /*fAngle*/, float /*fSkew*/)
{
    // We currently don't support runtime transformation modifications.
    // We can implement this by simply transforming the points of all glyphs.
    return false;
}

void PolygonFont::DoneGlyphBitmap(const GlyphBitmap* /*pGlyphBitmap*/)
{
    // Nothing to do.
}

bool PolygonFont::IsCharSupported(Char c, Script script)
{
    // We make the assumption here that all fonts support all ASCII characters.
    // This is an assumption that we can likely make for a font engine like this
    // which is used in conditions controlled by us and doesn't need to be 
    // fully arbitrary.
    if(c < 0x0080)
        return true;

    // Some scripts are directly tied to a specific language, and if a font
    // supports that script then it almost certainly supports all characters
    // of interest for both that script and the language associated with that
    // script. Examples of such scripts are Hebrew, Thai, Greek.
    // Some scripts work for multiple languages and thus if a font supports
    // such a script, it may not support all the languages for that script.
    // Examples of such scripts are Latin (English, French, Spanish, etc.) and 
    // Han (Japanese, Traditional Chinese, Simplified Chinese).
    switch (script)
    {
        default:
            return mSupportedScriptSet.test((size_t)script);

        case kScriptUnknown:
            if(c == kCharInvalid)
                return true; // In this case the user doesn't care if the char or script is supported.
            break;

        case kScriptHan:
        case kScriptLatin:
        case kScriptCommon:
            // With these scripts, we cannot possibly tell if a given 
            // character is supported based on the script alone.
            break;
    }

    return mCharGlyphMap.find(c) != mCharGlyphMap.end();
}

bool PolygonFont::GetKerning(GlyphId /*g1*/, GlyphId /*g2*/, Kerning& kerning, 
                                int /*direction*/, bool /*bHorizontalLayout*/)
{
    // We don't currently implement custom kerning at the font level. 
    // The only way we support kerning is via OpenType GPOS information 
    // applied to complex scripts. There's nothing preventing us from 
    // implementing such functionality here, though. We simply need to 
    // update the PolygonFont file format to provide font-level kerning info.

    kerning.mfKernX = 0.f;
    kerning.mfKernY = 0.f;

    return false;
}

} // namespace Text

} // namespace EA

///////////////////////////////////////////////////////////////////////////////
// EATextScript.cpp
//
// By Paul Pedriana - 2004
//
///////////////////////////////////////////////////////////////////////////////

#include <EAText/EATextScript.h>
#include <stddef.h>
#include <string.h>

namespace EA
{

namespace Text
{

#if (EATEXT_SCRIPT_PROPERTY_SUPPORT > 1)

    // Todo: Complete this table. It is not accurate for all entries.
    ScriptProperties gScriptProperties[] = 
    {
        // mScript                   mbNumericChars               mbComplex                  mbClusterCaret              mbRejectInvalid
        //                                  mbControlChars              mbRTL                       mbCharacterJustify
        //                                         mbAmbiguousChars            mbVertical                  mbUsesInvalidGlyph  
        //                                                mbPrivateChars              mbWordBreak                 mbGrowableClusters
        // -----------------------------------------------------------------------------------------------------------------
        { kScriptCommon,             false, false, false, false, false, false, false, false, true,  false, true,  false, false }, // * (* here means this entry is correct to our knowledge)
        { kScriptInherited,          false, false, false, false, true , false, false, false, true,  false, true,  false, false }, // *
        { kScriptArabic,             false, false, false, false, false, true,  false, false, false, true,  true,  true , false }, // *
        { kScriptArmenian,           false, false, false, false, false, false, false, false, true,  false, true,  false, false }, // 
        { kScriptBengali,            false, false, false, false, false, false, false, false, true,  false, true,  false, false }, // 
        { kScriptBraille,            false, false, false, false, false, false, false, false, true,  false, true,  false, false }, // 
        { kScriptBopomofo,           false, false, false, false, false, false, false, false, true,  false, true,  false, false }, // 
        { kScriptBuhid,              false, false, false, false, false, false, false, false, true,  false, true,  false, false }, // 
        { kScriptCanadianAboriginal, false, false, false, false, false, false, false, false, true,  false, true,  false, false }, // 
        { kScriptCherokee,           false, false, false, false, false, false, false, false, true,  false, true,  false, false }, // 
        { kScriptCoptic,             false, false, false, false, false, false, false, false, true,  false, true,  false, false }, // 
        { kScriptCypriot,            false, false, false, false, false, false, false, false, true,  false, true,  false, false }, // 
        { kScriptCyrillic,           false, false, false, false, false, false, false, false, true,  false, true,  false, false }, // *
        { kScriptDeseret,            false, false, false, false, false, false, false, false, true,  false, true,  false, false }, // 
        { kScriptDevanagari,         false, false, false, false, false, false, false, false, true,  false, true,  false, false }, // 
        { kScriptEthiopic,           false, false, false, false, false, false, false, false, true,  false, true,  false, false }, // 
        { kScriptGeorgian,           false, false, false, false, false, false, false, false, true,  false, true,  false, false }, // 
        { kScriptGothic,             false, false, false, false, false, false, false, false, true,  false, true,  false, false }, // 
        { kScriptGreek,              false, false, false, false, false, false, false, false, true,  false, true,  false, false }, // *
        { kScriptGujarati,           false, false, false, false, false, false, false, false, true,  false, true,  false, false }, // 
        { kScriptGurmukhi,           false, false, false, false, false, false, false, false, true,  false, true,  false, false }, // 
        { kScriptHan,                false, false, false, false, false, false, true,  false, true,  false, true,  false, false }, // *
        { kScriptHangul,             false, false, false, false, false, false, true,  false, true,  false, true,  false, false }, // *
        { kScriptHanunoo,            false, false, false, false, false, false, false, false, true,  false, true,  false, false }, // 
        { kScriptHebrew,             false, false, false, false, true,  true,  false, false, false, false, true,  false, false }, // *
        { kScriptHiragana,           false, false, false, false, false, false, true,  false, true,  false, true,  false, false }, // *
        { kScriptKannada,            false, false, false, false, false, false, false, false, true,  false, true,  false, false }, // 
        { kScriptKatakana,           false, false, false, false, false, false, true,  false, true,  false, true,  false, false }, // *
        { kScriptKhmer,              false, false, false, false, false, false, false, false, true,  false, true,  false, false }, // 
        { kScriptLao,                false, false, false, false, true,  false, false, true,  true,  false, true,  false, true  }, // *
        { kScriptLatin,              false, false, false, false, false, false, false, false, true,  false, true,  false, false }, // *
        { kScriptLimbu,              false, false, false, false, false, false, false, false, true,  false, true,  false, false }, // 
        { kScriptLinearB,            false, false, false, false, false, false, false, false, true,  false, true,  false, false }, // 
        { kScriptMalayalam,          false, false, false, false, false, false, false, false, true,  false, true,  false, false }, // 
        { kScriptMongolian,          false, false, false, false, false, false, false, false, true,  false, true,  false, false }, // 
        { kScriptMyanmar,            false, false, false, false, false, false, false, false, true,  false, true,  false, false }, // 
        { kScriptOgham,              false, false, false, false, false, false, false, false, true,  false, true,  false, false }, // 
        { kScriptOldItalic,          false, false, false, false, false, false, false, false, true,  false, true,  false, false }, // 
        { kScriptOriya,              false, false, false, false, false, false, false, false, true,  false, true,  false, false }, // 
        { kScriptOsmanya,            false, false, false, false, false, false, false, false, true,  false, true,  false, false }, // 
        { kScriptRunic,              false, false, false, false, false, false, false, false, true,  false, true,  false, false }, // 
        { kScriptShavian,            false, false, false, false, false, false, false, false, true,  false, true,  false, false }, // 
        { kScriptSinhala,            false, false, false, false, false, false, false, false, true,  false, true,  false, false }, // 
        { kScriptSyriac,             false, false, false, false, true,  true,  false, false, true,  false, true,  false, false }, // 
        { kScriptTagalog,            false, false, false, false, false, false, false, false, true,  false, true,  false, false }, // 
        { kScriptTagbanwa,           false, false, false, false, false, false, false, false, true,  false, true,  false, false }, // 
        { kScriptTaiLe,              false, false, false, false, false, false, false, false, true,  false, true,  false, false }, // 
        { kScriptTamil,              false, false, false, false, false, false, false, false, true,  false, true,  false, false }, // 
        { kScriptTelugu,             false, false, false, false, false, false, false, false, true,  false, true,  false, false }, // 
        { kScriptThaana,             false, false, false, false, false, true,  false, false, true,  false, true,  false, false }, // 
        { kScriptThai,               false, false, false, false, true,  false, false, true,  true,  false, true,  false, true  }, // *
        { kScriptTibetan,            false, false, false, false, false, false, false, false, true,  false, true,  false, false }, // 
        { kScriptUgaritic,           false, false, false, false, false, false, false, false, true,  false, true,  false, false }, // 
        { kScriptYi,                 false, false, false, false, false, false, false, false, true,  false, true,  false, false }
    };

#endif // EATEXT_SCRIPT_PROPERTY_SUPPORT

EATEXT_API bool GetScriptProperties(Script script, ScriptProperties* pScriptProperties, bool bForceValid)
{
    #if (EATEXT_SCRIPT_PROPERTY_SUPPORT > 1)
        if((script >= kScriptStart) && (script <= kScriptEnd))
        {
            if(pScriptProperties)
                *pScriptProperties = gScriptProperties[script];
            return true;
        }

        if(bForceValid)
        {
            if(pScriptProperties)
                *pScriptProperties = gScriptProperties[kScriptLatin];
            return true;
        }

        return NULL;

    #else

        bool bReturnValue = true;

        // We start with basic Latin script properties.
        ScriptProperties scriptProperties;
        memset(&scriptProperties, 0, sizeof(scriptProperties));
        scriptProperties.mScript            = script;
        scriptProperties.mbNumericChars     = false;
        scriptProperties.mbControlChars     = false;
        scriptProperties.mbAmbiguousChars   = true;
        scriptProperties.mbPrivateChars     = false;
        scriptProperties.mbComplex          = false;
        scriptProperties.mbRTL              = false;
        scriptProperties.mbVertical         = false;
        scriptProperties.mbWordBreak        = false;
        scriptProperties.mbClusterCaret     = true;     // For Latin we assume that a cluster consisting of a character and its diacritical must put the caret before the character or after the caret.
        scriptProperties.mbCharacterJustify = false;
        scriptProperties.mbUsesInvalidGlyph = true;
        scriptProperties.mbGrowableClusters = false;
        scriptProperties.mbRejectInvalid    = false;

        switch (script)
        {
            case kScriptArabic:{
                scriptProperties.mbComplex = true;
                scriptProperties.mbRTL = true;
                scriptProperties.mbClusterCaret = false;
                scriptProperties.mbCharacterJustify = true;
                scriptProperties.mbGrowableClusters = true;
                break;
            }

            case kScriptDevanagari:{
                scriptProperties.mbComplex = true;
                break;
            }

            case kScriptHebrew:{
                scriptProperties.mbComplex = true;
                scriptProperties.mbRTL = true;
                scriptProperties.mbClusterCaret = false;
                break;
            }

            case kScriptHan:
            case kScriptHangul:
            case kScriptHiragana:
            case kScriptKatakana:
                scriptProperties.mbVertical = true;
                break;

            case kScriptCyrillic:
            case kScriptGreek:
            case kScriptLatin:
            case kScriptTagalog:
                break; // These all use the same default values.

            case kScriptThai:{
                scriptProperties.mbComplex   = true;
                scriptProperties.mbWordBreak = true;
                scriptProperties.mbRejectInvalid = true;
                break;
            }

            case kScriptInherited:
            case kScriptCommon:
            case kScriptUnknown:
            case kScriptYi:
            case kScriptUgaritic:
            case kScriptTibetan:
            case kScriptThaana:
            case kScriptTelugu:
            case kScriptTamil:
            case kScriptTaiLe:
            case kScriptTagbanwa:
            case kScriptSyriac:
            case kScriptSinhala:
            case kScriptShavian:
            case kScriptRunic:
            case kScriptOsmanya:
            case kScriptOriya:
            case kScriptOldItalic:
            case kScriptOgham:
            case kScriptMyanmar:
            case kScriptMongolian:
            case kScriptMalayalam:
            case kScriptLinearB:
            case kScriptLimbu:
            case kScriptLao:
            case kScriptKhmer:
            case kScriptKannada:
            case kScriptHanunoo:
            case kScriptGurmukhi:
            case kScriptGujarati:
            case kScriptGothic:
            case kScriptGeorgian:
            case kScriptEthiopic:
            case kScriptDeseret:
            case kScriptCypriot:
            case kScriptCoptic:
            case kScriptCherokee:
            case kScriptCanadianAboriginal:
            case kScriptBuhid:
            case kScriptBopomofo:
            case kScriptBraille:
            case kScriptBengali:
            case kScriptArmenian:
            default:
                scriptProperties.mScript = kScriptLatin;
                bReturnValue = bForceValid;
                break;
        }

        if(pScriptProperties)
            *pScriptProperties = scriptProperties;
        return bReturnValue;

    #endif // EATEXT_SCRIPT_PROPERTY_SUPPORT
}

///////////////////////////////////////////////////////////////////////////////
// ScriptLocaleEntry
///////////////////////////////////////////////////////////////////////////////

struct ScriptLocaleEntry
{
    char   mLocale[5];  /// The longest this could ever need is 6 (5 chars + trailing zero).
    int8_t mScripts[3];
};

#if (EATEXT_SCRIPT_LOCALE_SUPPORT > 1)

    /// gScriptLocaleEntryArray
    ///
    /// Locales are represented as strings and are of the form: <language>[-<location>], 
    /// where the language is a lower case two or three letter ISO-639 code and the 
    /// location is a two or three character lower case ISO-3166 code which usually 
    /// refers to a country. 
    ///
    /// This table is derived from the Unicode standard. http://www.unicode.org/ucd/
    ///
    /// To consider: This table doesn't need to be very fast, but it could be made faster.
    //  To do:       The table could be compressed somewhat.
    ///
    ScriptLocaleEntry gScriptLocaleEntryArray[] =
    {
        { "aa",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "ab",     { kScriptCyrillic,            kScriptUnknown,   kScriptUnknown  } },
        { "af",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "am",     { kScriptEthiopic,            kScriptUnknown,   kScriptUnknown  } },
        { "ar",     { kScriptArabic,              kScriptUnknown,   kScriptUnknown  } },
        { "ast",    { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "ava",    { kScriptCyrillic,            kScriptUnknown,   kScriptUnknown  } },
        { "ay",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "az",     { kScriptLatin,               kScriptCyrillic,  kScriptArabic   } }, // Azeri can be written in any of these scripts.
        { "ba",     { kScriptCyrillic,            kScriptUnknown,   kScriptUnknown  } },
        { "bam",    { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "be",     { kScriptCyrillic,            kScriptUnknown,   kScriptUnknown  } },
        { "bg",     { kScriptCyrillic,            kScriptUnknown,   kScriptUnknown  } },
        { "bh",     { kScriptDevanagari,          kScriptUnknown,   kScriptUnknown  } },
        { "bho",    { kScriptDevanagari,          kScriptUnknown,   kScriptUnknown  } },
        { "bi",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "bin",    { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "bn",     { kScriptBengali,             kScriptUnknown,   kScriptUnknown  } },
        { "bo",     { kScriptTibetan,             kScriptUnknown,   kScriptUnknown  } },
        { "br",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "bs",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "bua",    { kScriptCyrillic,            kScriptUnknown,   kScriptUnknown  } },
        { "ca",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "ce",     { kScriptCyrillic,            kScriptUnknown,   kScriptUnknown  } },
        { "ch",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "chm",    { kScriptCyrillic,            kScriptUnknown,   kScriptUnknown  } },
        { "chr",    { kScriptCherokee,            kScriptUnknown,   kScriptUnknown  } },
        { "co",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "cs",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "cu",     { kScriptCyrillic,            kScriptUnknown,   kScriptUnknown  } },
        { "cv",     { kScriptCyrillic,            kScriptLatin,     kScriptUnknown  } },
        { "cy",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "da",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "de",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "dz",     { kScriptTibetan,             kScriptUnknown,   kScriptUnknown  } },
        { "el",     { kScriptGreek,               kScriptUnknown,   kScriptUnknown  } },
        { "en",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "eo",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "es",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "et",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "eu",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "fa",     { kScriptArabic,              kScriptUnknown,   kScriptUnknown  } },
        { "fi",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "fj",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "fo",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "fr",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "ful",    { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "fur",    { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "fy",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "ga",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "gd",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "gez",    { kScriptEthiopic,            kScriptUnknown,   kScriptUnknown  } },
        { "gl",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "gn",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "gu",     { kScriptGujarati,            kScriptUnknown,   kScriptUnknown  } },
        { "gv",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "ha",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "haw",    { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "he",     { kScriptHebrew,              kScriptUnknown,   kScriptUnknown  } },
        { "hi",     { kScriptDevanagari,          kScriptUnknown,   kScriptUnknown  } },
        { "ho",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "hr",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "hu",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "hy",     { kScriptArmenian,            kScriptUnknown,   kScriptUnknown  } },
        { "ia",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "ibo",    { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "id",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "ie",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "ik",     { kScriptCyrillic,            kScriptUnknown,   kScriptUnknown  } },
        { "io",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "is",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "it",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "iu",     { kScriptCanadianAboriginal,  kScriptUnknown,   kScriptUnknown  } },
        { "ja",     { kScriptHan,                 kScriptHiragana,  kScriptKatakana } },
        { "ka",     { kScriptGeorgian,            kScriptUnknown,   kScriptUnknown  } },
        { "kaa",    { kScriptCyrillic,            kScriptUnknown,   kScriptUnknown  } },
        { "ki",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "kk",     { kScriptCyrillic,            kScriptUnknown,   kScriptUnknown  } },
        { "kl",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "km",     { kScriptKhmer,               kScriptUnknown,   kScriptUnknown  } },
        { "kn",     { kScriptKannada,             kScriptUnknown,   kScriptUnknown  } },
        { "ko",     { kScriptHangul,              kScriptHan,       kScriptUnknown  } },
        { "kok",    { kScriptDevanagari,          kScriptUnknown,   kScriptUnknown  } },
        { "ks",     { kScriptDevanagari,          kScriptUnknown,   kScriptUnknown  } },
        { "ku",     { kScriptCyrillic,            kScriptLatin,     kScriptUnknown  } },
        { "kum",    { kScriptCyrillic,            kScriptUnknown,   kScriptUnknown  } },
        { "kv",     { kScriptCyrillic,            kScriptUnknown,   kScriptUnknown  } },
        { "kw",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "ky",     { kScriptCyrillic,            kScriptUnknown,   kScriptUnknown  } },
        { "la",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "lb",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "lez",    { kScriptCyrillic,            kScriptUnknown,   kScriptUnknown  } },
        { "lo",     { kScriptLao,                 kScriptUnknown,   kScriptUnknown  } },
        { "lt",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "lv",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "mg",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "mh",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "mi",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "mk",     { kScriptCyrillic,            kScriptUnknown,   kScriptUnknown  } },
        { "ml",     { kScriptMalayalam,           kScriptUnknown,   kScriptUnknown  } },
        { "mn",     { kScriptMongolian,           kScriptUnknown,   kScriptUnknown  } },
        { "mo",     { kScriptLatin,               kScriptCyrillic,  kScriptUnknown  } },
        { "mr",     { kScriptDevanagari,          kScriptUnknown,   kScriptUnknown  } },
        { "mt",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "my",     { kScriptMyanmar,             kScriptUnknown,   kScriptUnknown  } },
        { "nb",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "ne",     { kScriptDevanagari,          kScriptUnknown,   kScriptUnknown  } },
        { "nl",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "nn",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "no",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "ny",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "oc",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "om",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "or",     { kScriptOriya,               kScriptUnknown,   kScriptUnknown  } },
        { "os",     { kScriptCyrillic,            kScriptUnknown,   kScriptUnknown  } },
        { "pl",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "pt",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "rm",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "ro",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "ru",     { kScriptCyrillic,            kScriptUnknown,   kScriptUnknown  } },
        { "sa",     { kScriptDevanagari,          kScriptUnknown,   kScriptUnknown  } },
        { "sah",    { kScriptCyrillic,            kScriptUnknown,   kScriptUnknown  } },
        { "sco",    { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "se",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "sel",    { kScriptCyrillic,            kScriptUnknown,   kScriptUnknown  } },
        { "sh",     { kScriptCyrillic,            kScriptUnknown,   kScriptUnknown  } },
        { "si",     { kScriptSinhala,             kScriptUnknown,   kScriptUnknown  } },
        { "sk",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "sl",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "sm",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "sma",    { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "smj",    { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "smn",    { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "sms",    { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "so",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "sq",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "sr",     { kScriptCyrillic,            kScriptUnknown,   kScriptUnknown  } },
        { "sv",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "sw",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "syr",    { kScriptSyriac,              kScriptUnknown,   kScriptUnknown  } },
        { "ta",     { kScriptTamil,               kScriptUnknown,   kScriptUnknown  } },
        { "te",     { kScriptTelugu,              kScriptUnknown,   kScriptUnknown  } },
        { "tg",     { kScriptCyrillic,            kScriptUnknown,   kScriptUnknown  } },
        { "th",     { kScriptThai,                kScriptUnknown,   kScriptUnknown  } },
        { "ti",     { kScriptEthiopic,            kScriptUnknown,   kScriptUnknown  } },
        { "tig",    { kScriptEthiopic,            kScriptUnknown,   kScriptUnknown  } },
        { "tk",     { kScriptCyrillic,            kScriptUnknown,   kScriptUnknown  } },
        { "tl",     { kScriptTagalog,             kScriptUnknown,   kScriptUnknown  } },
        { "tn",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "to",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "tr",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "ts",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "tt",     { kScriptCyrillic,            kScriptUnknown,   kScriptUnknown  } },
        { "tw",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "tyv",    { kScriptCyrillic,            kScriptUnknown,   kScriptUnknown  } },
        { "ug",     { kScriptArabic,              kScriptUnknown,   kScriptUnknown  } },
        { "uk",     { kScriptCyrillic,            kScriptUnknown,   kScriptUnknown  } },
        { "ur",     { kScriptArabic,              kScriptUnknown,   kScriptUnknown  } },
        { "uz",     { kScriptCyrillic,            kScriptUnknown,   kScriptUnknown  } },
        { "ven",    { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "vi",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "vo",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "vot",    { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "wa",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "wen",    { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "wo",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "xh",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "yap",    { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "yi",     { kScriptHebrew,              kScriptUnknown,   kScriptUnknown  } },
        { "yo",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
        { "zh",     { kScriptHan,                 kScriptUnknown,   kScriptUnknown  } },
        { "zu",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } },
    };

#else // EATEXT_SCRIPT_LOCALE_SUPPORT

    // Here we have the most common languages supported by EA software.
    ScriptLocaleEntry gScriptLocaleEntryArray[] =
    {
        { "ar",     { kScriptArabic,              kScriptUnknown,   kScriptUnknown  } }, // kLanguageArabic
        { "cs",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } }, // kLanguageCzech
        { "da",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } }, // kLanguageDanish
        { "de",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } }, // kLanguageGerman
        { "el",     { kScriptGreek,               kScriptUnknown,   kScriptUnknown  } }, // kLanguageGreek
        { "en",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } }, // kLanguageEnglish
        { "es",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } }, // kLanguageSpanish
        { "fi",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } }, // kLanguageFinnish
        { "fr",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } }, // kLanguageFrench
        { "it",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } }, // kLanguageItalian
        { "iw",     { kScriptHebrew,              kScriptUnknown,   kScriptUnknown  } }, // kLanguageHebrew
        { "ja",     { kScriptHan,                 kScriptHiragana,  kScriptKatakana } }, // kLanguageJapanese
        { "ko",     { kScriptHangul,              kScriptHan,       kScriptUnknown  } }, // kLanguageKorean
        { "nl",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } }, // kLanguageDutch
        { "no",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } }, // kLanguageNorwegian
        { "pl",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } }, // kLanguagePolish
        { "pt",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } }, // kLanguagePortuguese
        { "ru",     { kScriptCyrillic,            kScriptUnknown,   kScriptUnknown  } }, // kLanguageRussian
        { "sv",     { kScriptLatin,               kScriptUnknown,   kScriptUnknown  } }, // kLanguageSwedish
        { "th",     { kScriptThai,                kScriptUnknown,   kScriptUnknown  } }, // kLanguageThai
        { "zh",     { kScriptHan,                 kScriptUnknown,   kScriptUnknown  } }, // kLanguageChinese
    };

#endif // EATEXT_SCRIPT_LOCALE_SUPPORT

// Possibly allow the user to overide this table.
const ScriptLocaleEntry* gpScriptLocaleEntryArray      = gScriptLocaleEntryArray;
uint32_t                   gnScriptLocaleEntryArrayCount = sizeof(gScriptLocaleEntryArray) / sizeof(gScriptLocaleEntryArray[0]);

EATEXT_API Script GetScriptFromLocale(const Char* pLocale, int index)
{
    if(index < 3)
    {
        // Do quick tests for some very common locales.
        if((pLocale[0] == 'e') && (pLocale[1] == 'n') && ((pLocale[2] == '-') || (pLocale[2] == 0)))
            return (index == 0) ? kScriptLatin : kScriptUnknown;

        // Convert Char to lower case char.
        char pLocaleTemp[3];
        int  i;

        for(i = 0; (i < 2) && pLocale[i]; i++) // Just use the first two letters of the locale.
        {
            pLocaleTemp[i] = (char)pLocale[i];
            if((pLocaleTemp[i] >= 'A') && (pLocaleTemp[i] <= 'Z'))
                pLocaleTemp[i] = (char)(pLocaleTemp[i] + ('a' - 'A'));
        }
        pLocaleTemp[i] = 0;

        // We do a classic binary search of the array.
        int nLower = 0; // This must be a signed type.
        int nUpper = (int)gnScriptLocaleEntryArrayCount;

        while(nLower <= nUpper)
        {
            const int nMid = (nLower + nUpper) / 2;
            const int cmp  = strcmp(gpScriptLocaleEntryArray[nMid].mLocale, pLocaleTemp);

            if(cmp == 0)
                return (Script)gpScriptLocaleEntryArray[nMid].mScripts[index];
            else if(cmp > 0)
                nUpper = nMid - 1;
            else // if(cmp < 0)
                nLower = nMid + 1;
        }
    }

    return kScriptUnknown;
}

EATEXT_API bool LocaleUsesScript(const Char* pLocale, Script script)
{
    // Current implementation is to use GetScriptFromLocale.
    int    i = 0;
    Script scriptTemp;

    while((scriptTemp = GetScriptFromLocale(pLocale, i++)) != kScriptUnknown)
    {
        if(scriptTemp == script)
            return true;
    }   
    return false;
}

///////////////////////////////////////////////////////////////////////////////
// ScriptTableEntry
///////////////////////////////////////////////////////////////////////////////

struct ScriptTableEntry
{
    uint16_t mnBegin;   /// We don't expect to support Chars with values > 65536, even if Char is a 32 bit type.
    uint16_t mnCount;   /// We don't expect to support Chars with values > 65536, even if Char is a 32 bit type.
    int8_t   mnScript;  /// One of enum Script
};

#if (EATEXT_SCRIPT_CHAR_SUPPORT > 1)

    /// gScriptTableEntryArray
    ///
    /// This table is derived from the Unicode standard. http://www.unicode.org/ucd/
    ///
    /// Todo: Convert this structure into one that can be searched faster.
    ///       Also consider making a version of the table that supports only 
    ///       a subset of the scripts (maybe ~5) and can be searched very fast.
    ///
    /// To consider: Have this table be based on EATEXT_XXX_SCRIPT_SUPPORTED.
    ///
    ScriptTableEntry gScriptTableEntryArray[] = 
    { 
        { 0x0041,    26, kScriptLatin },
        { 0x0061,    26, kScriptLatin },
        { 0x00aa,     1, kScriptLatin },
        { 0x00b5,     1, kScriptGreek },
        { 0x00ba,     1, kScriptLatin },
        { 0x00c0,    23, kScriptLatin },
        { 0x00d8,    31, kScriptLatin },
        { 0x00f8,   319, kScriptLatin },
        { 0x0250,   105, kScriptLatin },
        { 0x02e0,     5, kScriptLatin },
        { 0x0300,    80, kScriptInherited },
        { 0x0360,    16, kScriptInherited },
        { 0x037a,     1, kScriptGreek },
        { 0x0386,     1, kScriptGreek },
        { 0x0388,     3, kScriptGreek },
        { 0x038c,     1, kScriptGreek },
        { 0x038e,    20, kScriptGreek },
        { 0x03a3,    44, kScriptGreek },
        { 0x03d0,    38, kScriptGreek },
        { 0x03f7,     5, kScriptGreek },
        { 0x0400,   130, kScriptCyrillic },
        { 0x0483,     4, kScriptCyrillic },
        { 0x0488,     2, kScriptInherited },
        { 0x048a,    69, kScriptCyrillic },
        { 0x04d0,    38, kScriptCyrillic },
        { 0x04f8,     2, kScriptCyrillic },
        { 0x0500,    16, kScriptCyrillic },
        { 0x0531,    38, kScriptArmenian },
        { 0x0559,     1, kScriptArmenian },
        { 0x0561,    39, kScriptArmenian },
        { 0x0591,    17, kScriptInherited },
        { 0x05a3,    23, kScriptInherited },
        { 0x05bb,     3, kScriptInherited },
        { 0x05bf,     1, kScriptInherited },
        { 0x05c1,     2, kScriptInherited },
        { 0x05c4,     1, kScriptInherited },
        { 0x05d0,    27, kScriptHebrew },
        { 0x05f0,     3, kScriptHebrew },
        { 0x0621,    26, kScriptArabic },
        { 0x0641,    10, kScriptArabic },
        { 0x064b,    11, kScriptInherited },
        { 0x066e,     2, kScriptArabic },
        { 0x0670,     1, kScriptInherited },
        { 0x0671,    99, kScriptArabic },
        { 0x06d5,     1, kScriptArabic },
        { 0x06d6,    15, kScriptInherited },
        { 0x06e5,     2, kScriptArabic },
        { 0x06e7,     2, kScriptInherited },
        { 0x06ea,     4, kScriptInherited },
        { 0x06ee,     2, kScriptArabic },
        { 0x06fa,     3, kScriptArabic },
        { 0x06ff,     1, kScriptArabic },
        { 0x0710,    59, kScriptSyriac },
        { 0x074d,     3, kScriptSyriac },
        { 0x0780,    50, kScriptThaana },
        { 0x0901,    57, kScriptDevanagari },
        { 0x093c,    18, kScriptDevanagari },
        { 0x0950,     5, kScriptDevanagari },
        { 0x0958,    12, kScriptDevanagari },
        { 0x0966,    10, kScriptDevanagari },
        { 0x0981,     3, kScriptBengali },
        { 0x0985,     8, kScriptBengali },
        { 0x098f,     2, kScriptBengali },
        { 0x0993,    22, kScriptBengali },
        { 0x09aa,     7, kScriptBengali },
        { 0x09b2,     1, kScriptBengali },
        { 0x09b6,     4, kScriptBengali },
        { 0x09bc,     9, kScriptBengali },
        { 0x09c7,     2, kScriptBengali },
        { 0x09cb,     3, kScriptBengali },
        { 0x09d7,     1, kScriptBengali },
        { 0x09dc,     2, kScriptBengali },
        { 0x09df,     5, kScriptBengali },
        { 0x09e6,    12, kScriptBengali },
        { 0x0a02,     2, kScriptGurmukhi },
        { 0x0a05,     6, kScriptGurmukhi },
        { 0x0a0f,     2, kScriptGurmukhi },
        { 0x0a13,    22, kScriptGurmukhi },
        { 0x0a2a,     7, kScriptGurmukhi },
        { 0x0a32,     2, kScriptGurmukhi },
        { 0x0a35,     2, kScriptGurmukhi },
        { 0x0a38,     2, kScriptGurmukhi },
        { 0x0a3c,     1, kScriptGurmukhi },
        { 0x0a3e,     5, kScriptGurmukhi },
        { 0x0a47,     2, kScriptGurmukhi },
        { 0x0a4b,     3, kScriptGurmukhi },
        { 0x0a59,     4, kScriptGurmukhi },
        { 0x0a5e,     1, kScriptGurmukhi },
        { 0x0a66,    15, kScriptGurmukhi },
        { 0x0a81,     3, kScriptGujarati },
        { 0x0a85,     9, kScriptGujarati },
        { 0x0a8f,     3, kScriptGujarati },
        { 0x0a93,    22, kScriptGujarati },
        { 0x0aaa,     7, kScriptGujarati },
        { 0x0ab2,     2, kScriptGujarati },
        { 0x0ab5,     5, kScriptGujarati },
        { 0x0abc,    10, kScriptGujarati },
        { 0x0ac7,     3, kScriptGujarati },
        { 0x0acb,     3, kScriptGujarati },
        { 0x0ad0,     1, kScriptGujarati },
        { 0x0ae0,     4, kScriptGujarati },
        { 0x0ae6,    10, kScriptGujarati },
        { 0x0b01,     3, kScriptOriya },
        { 0x0b05,     8, kScriptOriya },
        { 0x0b0f,     2, kScriptOriya },
        { 0x0b13,    22, kScriptOriya },
        { 0x0b2a,     7, kScriptOriya },
        { 0x0b32,     2, kScriptOriya },
        { 0x0b35,     5, kScriptOriya },
        { 0x0b3c,     8, kScriptOriya },
        { 0x0b47,     2, kScriptOriya },
        { 0x0b4b,     3, kScriptOriya },
        { 0x0b56,     2, kScriptOriya },
        { 0x0b5c,     2, kScriptOriya },
        { 0x0b5f,     3, kScriptOriya },
        { 0x0b66,    10, kScriptOriya },
        { 0x0b71,     1, kScriptOriya },
        { 0x0b82,     2, kScriptTamil },
        { 0x0b85,     6, kScriptTamil },
        { 0x0b8e,     3, kScriptTamil },
        { 0x0b92,     4, kScriptTamil },
        { 0x0b99,     2, kScriptTamil },
        { 0x0b9c,     1, kScriptTamil },
        { 0x0b9e,     2, kScriptTamil },
        { 0x0ba3,     2, kScriptTamil },
        { 0x0ba8,     3, kScriptTamil },
        { 0x0bae,     8, kScriptTamil },
        { 0x0bb7,     3, kScriptTamil },
        { 0x0bbe,     5, kScriptTamil },
        { 0x0bc6,     3, kScriptTamil },
        { 0x0bca,     4, kScriptTamil },
        { 0x0bd7,     1, kScriptTamil },
        { 0x0be7,    12, kScriptTamil },
        { 0x0c01,     3, kScriptTelugu },
        { 0x0c05,     8, kScriptTelugu },
        { 0x0c0e,     3, kScriptTelugu },
        { 0x0c12,    23, kScriptTelugu },
        { 0x0c2a,    10, kScriptTelugu },
        { 0x0c35,     5, kScriptTelugu },
        { 0x0c3e,     7, kScriptTelugu },
        { 0x0c46,     3, kScriptTelugu },
        { 0x0c4a,     4, kScriptTelugu },
        { 0x0c55,     2, kScriptTelugu },
        { 0x0c60,     2, kScriptTelugu },
        { 0x0c66,    10, kScriptTelugu },
        { 0x0c82,     2, kScriptKannada },
        { 0x0c85,     8, kScriptKannada },
        { 0x0c8e,     3, kScriptKannada },
        { 0x0c92,    23, kScriptKannada },
        { 0x0caa,    10, kScriptKannada },
        { 0x0cb5,     5, kScriptKannada },
        { 0x0cbd,     8, kScriptKannada },
        { 0x0cc6,     3, kScriptKannada },
        { 0x0cca,     4, kScriptKannada },
        { 0x0cd5,     2, kScriptKannada },
        { 0x0cde,     1, kScriptKannada },
        { 0x0ce0,     2, kScriptKannada },
        { 0x0ce6,    10, kScriptKannada },
        { 0x0d02,     2, kScriptMalayalam },
        { 0x0d05,     8, kScriptMalayalam },
        { 0x0d0e,     3, kScriptMalayalam },
        { 0x0d12,    23, kScriptMalayalam },
        { 0x0d2a,    16, kScriptMalayalam },
        { 0x0d3e,     6, kScriptMalayalam },
        { 0x0d46,     3, kScriptMalayalam },
        { 0x0d4a,     4, kScriptMalayalam },
        { 0x0d57,     1, kScriptMalayalam },
        { 0x0d60,     2, kScriptMalayalam },
        { 0x0d66,    10, kScriptMalayalam },
        { 0x0d82,     2, kScriptSinhala },
        { 0x0d85,    18, kScriptSinhala },
        { 0x0d9a,    24, kScriptSinhala },
        { 0x0db3,     9, kScriptSinhala },
        { 0x0dbd,     1, kScriptSinhala },
        { 0x0dc0,     7, kScriptSinhala },
        { 0x0dca,     1, kScriptSinhala },
        { 0x0dcf,     6, kScriptSinhala },
        { 0x0dd6,     1, kScriptSinhala },
        { 0x0dd8,     8, kScriptSinhala },
        { 0x0df2,     2, kScriptSinhala },
      //{ 0x0e01,    58, kScriptThai },
      //{ 0x0e3f,    29, kScriptThai },
        { 0x0e00,   128, kScriptThai }, // This is a simpler version of the above academically precise version.
      //{ 0x0e81,     2, kScriptLao },
      //{ 0x0e84,     1, kScriptLao },
      //{ 0x0e87,     2, kScriptLao },
      //{ 0x0e8a,     1, kScriptLao },
      //{ 0x0e8d,     1, kScriptLao },
      //{ 0x0e94,     4, kScriptLao },
      //{ 0x0e99,     7, kScriptLao },
      //{ 0x0ea1,     3, kScriptLao },
      //{ 0x0ea5,     1, kScriptLao },
      //{ 0x0ea7,     1, kScriptLao },
      //{ 0x0eaa,     2, kScriptLao },
      //{ 0x0ead,    13, kScriptLao },
      //{ 0x0ebb,     3, kScriptLao },
      //{ 0x0ec0,     5, kScriptLao },
      //{ 0x0ec6,     1, kScriptLao },
      //{ 0x0ec8,     6, kScriptLao },
      //{ 0x0ed0,    10, kScriptLao },
      //{ 0x0edc,     2, kScriptLao },
        { 0x0e80,   128, kScriptLao }, // This is a simpler version of the above academically precise version.
        { 0x0f00,     1, kScriptTibetan },
        { 0x0f18,     2, kScriptTibetan },
        { 0x0f20,    20, kScriptTibetan },
        { 0x0f35,     1, kScriptTibetan },
        { 0x0f37,     1, kScriptTibetan },
        { 0x0f39,     1, kScriptTibetan },
        { 0x0f40,     8, kScriptTibetan },
        { 0x0f49,    34, kScriptTibetan },
        { 0x0f71,    20, kScriptTibetan },
        { 0x0f86,     6, kScriptTibetan },
        { 0x0f90,     8, kScriptTibetan },
        { 0x0f99,    36, kScriptTibetan },
        { 0x0fc6,     1, kScriptTibetan },
        { 0x1000,    34, kScriptMyanmar },
        { 0x1023,     5, kScriptMyanmar },
        { 0x1029,     2, kScriptMyanmar },
        { 0x102c,     7, kScriptMyanmar },
        { 0x1036,     4, kScriptMyanmar },
        { 0x1040,    10, kScriptMyanmar },
        { 0x1050,    10, kScriptMyanmar },
        { 0x10a0,    38, kScriptGeorgian },
        { 0x10d0,    41, kScriptGeorgian },
        { 0x1100,    90, kScriptHangul },
        { 0x115f,    68, kScriptHangul },
        { 0x11a8,    82, kScriptHangul },
        { 0x1200,     7, kScriptEthiopic },
        { 0x1208,    63, kScriptEthiopic },
        { 0x1248,     1, kScriptEthiopic },
        { 0x124a,     4, kScriptEthiopic },
        { 0x1250,     7, kScriptEthiopic },
        { 0x1258,     1, kScriptEthiopic },
        { 0x125a,     4, kScriptEthiopic },
        { 0x1260,    39, kScriptEthiopic },
        { 0x1288,     1, kScriptEthiopic },
        { 0x128a,     4, kScriptEthiopic },
        { 0x1290,    31, kScriptEthiopic },
        { 0x12b0,     1, kScriptEthiopic },
        { 0x12b2,     4, kScriptEthiopic },
        { 0x12b8,     7, kScriptEthiopic },
        { 0x12c0,     1, kScriptEthiopic },
        { 0x12c2,     4, kScriptEthiopic },
        { 0x12c8,     7, kScriptEthiopic },
        { 0x12d0,     7, kScriptEthiopic },
        { 0x12d8,    23, kScriptEthiopic },
        { 0x12f0,    31, kScriptEthiopic },
        { 0x1310,     1, kScriptEthiopic },
        { 0x1312,     4, kScriptEthiopic },
        { 0x1318,     7, kScriptEthiopic },
        { 0x1320,    39, kScriptEthiopic },
        { 0x1348,    19, kScriptEthiopic },
        { 0x1369,    20, kScriptEthiopic },
        { 0x13a0,    85, kScriptCherokee },
        { 0x1401,   620, kScriptCanadianAboriginal },
        { 0x166f,     8, kScriptCanadianAboriginal },
        { 0x1681,    26, kScriptOgham },
        { 0x16a0,    75, kScriptRunic },
        { 0x16ee,     3, kScriptRunic },
        { 0x1700,    13, kScriptTagalog },
        { 0x170e,     7, kScriptTagalog },
        { 0x1720,    21, kScriptHanunoo },
        { 0x1740,    20, kScriptBuhid },
        { 0x1760,    13, kScriptTagbanwa },
        { 0x176e,     3, kScriptTagbanwa },
        { 0x1772,     2, kScriptTagbanwa },
        { 0x1780,    84, kScriptKhmer },
        { 0x17e0,    10, kScriptKhmer },
        { 0x180b,     3, kScriptInherited },
        { 0x1810,    10, kScriptMongolian },
        { 0x1820,    88, kScriptMongolian },
        { 0x1880,    42, kScriptMongolian },
        { 0x1900,    29, kScriptLimbu },
        { 0x1920,    12, kScriptLimbu },
        { 0x1930,    12, kScriptLimbu },
        { 0x1946,    10, kScriptLimbu },
        { 0x1950,    30, kScriptTaiLe },
        { 0x1970,     5, kScriptTaiLe },
        { 0x1d00,    38, kScriptLatin },
        { 0x1d26,     5, kScriptGreek },
        { 0x1d2b,     1, kScriptCyrillic },
        { 0x1d2c,    49, kScriptLatin },
        { 0x1d5d,     5, kScriptGreek },
        { 0x1d62,     4, kScriptLatin },
        { 0x1d66,     5, kScriptGreek },
        { 0x1d6b,     1, kScriptLatin },
        { 0x1e00,   156, kScriptLatin },
        { 0x1ea0,    90, kScriptLatin },
        { 0x1f00,    22, kScriptGreek },
        { 0x1f18,     6, kScriptGreek },
        { 0x1f20,    38, kScriptGreek },
        { 0x1f48,     6, kScriptGreek },
        { 0x1f50,     8, kScriptGreek },
        { 0x1f59,     1, kScriptGreek },
        { 0x1f5b,     1, kScriptGreek },
        { 0x1f5d,     1, kScriptGreek },
        { 0x1f5f,    31, kScriptGreek },
        { 0x1f80,    53, kScriptGreek },
        { 0x1fb6,     7, kScriptGreek },
        { 0x1fbe,     1, kScriptGreek },
        { 0x1fc2,     3, kScriptGreek },
        { 0x1fc6,     7, kScriptGreek },
        { 0x1fd0,     4, kScriptGreek },
        { 0x1fd6,     6, kScriptGreek },
        { 0x1fe0,    13, kScriptGreek },
        { 0x1ff2,     3, kScriptGreek },
        { 0x1ff6,     7, kScriptGreek },
        { 0x2071,     1, kScriptLatin },
        { 0x207f,     1, kScriptLatin },
        { 0x20d0,    27, kScriptInherited },
        { 0x2126,     1, kScriptGreek },
        { 0x212a,     2, kScriptLatin },
        { 0x2800,   256, kScriptBraille },
        { 0x2e80,    26, kScriptHan },
        { 0x2e9b,    89, kScriptHan },
        { 0x2f00,   214, kScriptHan },
        { 0x3005,     1, kScriptHan },
        { 0x3007,     1, kScriptHan },
        { 0x3021,     9, kScriptHan },
        { 0x302a,     6, kScriptInherited },
        { 0x3038,     4, kScriptHan },
        { 0x3041,    86, kScriptHiragana },
        { 0x3099,     2, kScriptInherited },
        { 0x309d,     3, kScriptHiragana },
        { 0x30a1,    90, kScriptKatakana },
        { 0x30fd,     3, kScriptKatakana },
        { 0x3105,    40, kScriptBopomofo },
        { 0x3131,    94, kScriptHangul },
        { 0x31a0,    24, kScriptBopomofo },
        { 0x31f0,    16, kScriptKatakana },
        { 0x3400,  6582, kScriptHan },
        { 0x4e00, 20902, kScriptHan },
        { 0xa000,  1165, kScriptYi },
        { 0xa490,    55, kScriptYi },
        { 0xac00, 11172, kScriptHangul },
        { 0xf700,    29, kScriptThai },      // 0xf700 - 0xf71d Private use Thai. This is what Microsoft does with their fonts.
        // Other private use characters here.
        { 0xf900,   302, kScriptHan },
        { 0xfa30,    59, kScriptHan },
        { 0xfb00,     7, kScriptLatin },
        { 0xfb13,     5, kScriptArmenian },
        { 0xfb1d,     1, kScriptHebrew },
        { 0xfb1e,     1, kScriptInherited },
        { 0xfb1f,    10, kScriptHebrew },
        { 0xfb2a,    13, kScriptHebrew },
        { 0xfb38,     5, kScriptHebrew },
        { 0xfb3e,     1, kScriptHebrew },
        { 0xfb40,     2, kScriptHebrew },
        { 0xfb43,     2, kScriptHebrew },
        { 0xfb46,    10, kScriptHebrew },
        { 0xfb50,    98, kScriptArabic },
        { 0xfbd3,   363, kScriptArabic },
        { 0xfd50,    64, kScriptArabic },
        { 0xfd92,    54, kScriptArabic },
        { 0xfdf0,    12, kScriptArabic },
        { 0xfe00,    16, kScriptInherited },
        { 0xfe20,     4, kScriptInherited },
        { 0xfe70,     5, kScriptArabic },
        { 0xfe76,   135, kScriptArabic },
        { 0xff21,    26, kScriptLatin },
        { 0xff41,    26, kScriptLatin },
        { 0xff66,    10, kScriptKatakana },
        { 0xff71,    45, kScriptKatakana },
        { 0xffa0,    31, kScriptHangul },
        { 0xffc2,     6, kScriptHangul },
        { 0xffca,     6, kScriptHangul },
        { 0xffd2,     6, kScriptHangul },
        { 0xffda,     3, kScriptHangul }
    };

#else // EATEXT_SCRIPT_CHAR_SUPPORT

    /// gScriptTableEntryArray
    ///
    /// This is a smaller version of this table. It is missing most of the
    /// more esoteric entries, but should be good enough for basic text.
    ///
    /// Note that this table has been simplified not only by removing 
    /// entries but also changing some entries 
    ///
    ScriptTableEntry gScriptTableEntryArray[] = 
    { 
        { 0x0041,    26, kScriptLatin },        // The Latin alphabet.
        { 0x0061,    26, kScriptLatin },        // The Latin alphabet.
        { 0x00aa,     1, kScriptLatin },
        { 0x00ba,     1, kScriptLatin },
        { 0x00b5,     1, kScriptGreek },
        { 0x00c0,    23, kScriptLatin },
        { 0x00d8,    31, kScriptLatin },
        { 0x00f8,   319, kScriptLatin },
        { 0x0250,   105, kScriptLatin },
        { 0x02e0,     5, kScriptLatin },
        { 0x0300,    80, kScriptInherited },
        { 0x0360,    16, kScriptInherited },
        { 0x037a,     1, kScriptGreek },
        { 0x0386,     1, kScriptGreek },
        { 0x0388,     3, kScriptGreek },
        { 0x038c,     1, kScriptGreek },
        { 0x038e,    20, kScriptGreek },
        { 0x03a3,    44, kScriptGreek },
        { 0x03d0,    38, kScriptGreek },
        { 0x03f7,     5, kScriptGreek },
        { 0x0400,   130, kScriptCyrillic },
        { 0x0483,     4, kScriptCyrillic },
        { 0x0488,     2, kScriptInherited },
        { 0x048a,    69, kScriptCyrillic },
        { 0x04d0,    38, kScriptCyrillic },
        { 0x04f8,     2, kScriptCyrillic },
        { 0x0500,    16, kScriptCyrillic },
        { 0x0591,    17, kScriptInherited },
        { 0x05a3,    23, kScriptInherited },
        { 0x05bb,     3, kScriptInherited },
        { 0x05bf,     1, kScriptInherited },
        { 0x05c1,     2, kScriptInherited },
        { 0x05c4,     1, kScriptInherited },

        #if EATEXT_HEBREW_SCRIPT_SUPPORTED
        { 0x05d0,    27, kScriptHebrew },
        { 0x05f0,     3, kScriptHebrew },
        #endif

        #if EATEXT_ARABIC_SCRIPT_SUPPORTED
        { 0x0621,    26, kScriptArabic },
        { 0x0641,    10, kScriptArabic },
        { 0x064b,    11, kScriptInherited },
        { 0x066e,     2, kScriptArabic },
        { 0x0670,     1, kScriptInherited },
        { 0x0671,    99, kScriptArabic },
        { 0x06d5,     1, kScriptArabic },
        { 0x06d6,    15, kScriptInherited },
        { 0x06e5,     2, kScriptArabic },
        { 0x06e7,     2, kScriptInherited },
        { 0x06ea,     4, kScriptInherited },
        { 0x06ee,     2, kScriptArabic },
        { 0x06fa,     3, kScriptArabic },
        { 0x06ff,     1, kScriptArabic },
        #endif

        #if EATEXT_DEVANAGARI_SCRIPT_SUPPORTED
        { 0x0901,    57, kScriptDevanagari },
        { 0x093c,    18, kScriptDevanagari },
        { 0x0950,     5, kScriptDevanagari },
        { 0x0958,    12, kScriptDevanagari },
        { 0x0966,    10, kScriptDevanagari },
        #endif

        #if EATEXT_THAI_SCRIPT_SUPPORTED
        { 0x0e01,    58, kScriptThai },
        { 0x0e40,    15, kScriptThai },
        { 0x0e50,    10, kScriptThai },
        #endif

        { 0x1100,    90, kScriptHangul },
        { 0x115f,    68, kScriptHangul },
        { 0x11a8,    82, kScriptHangul },
        { 0x2e80,    26, kScriptHan },
        { 0x2e9b,    89, kScriptHan },
        { 0x2f00,   214, kScriptHan },
        { 0x3005,     1, kScriptHan },
        { 0x3007,     1, kScriptHan },
        { 0x3021,     9, kScriptHan },
        { 0x3038,     4, kScriptHan },
        { 0x3041,    86, kScriptHiragana },
        { 0x309d,     3, kScriptHiragana },
        { 0x30a1,    90, kScriptKatakana },
        { 0x30fd,     3, kScriptKatakana },
        { 0x3131,    94, kScriptHangul },
        { 0x31f0,    16, kScriptKatakana },
        { 0x3400,  6582, kScriptHan },
        { 0x4e00, 20902, kScriptHan },
        { 0xac00, 11172, kScriptHangul },
        { 0xf900,   302, kScriptHan },
        { 0xfa30,    59, kScriptHan },
        { 0xfb00,     7, kScriptLatin },        // Latin ligatures (ff, fi, etc.)

        #if EATEXT_HEBREW_SCRIPT_SUPPORTED
        { 0xfb1d,     1, kScriptHebrew },
        { 0xfb1f,    10, kScriptHebrew },
        { 0xfb2a,    13, kScriptHebrew },
        { 0xfb38,     5, kScriptHebrew },
        { 0xfb3e,     1, kScriptHebrew },
        { 0xfb40,     2, kScriptHebrew },
        { 0xfb43,     2, kScriptHebrew },
        { 0xfb46,    10, kScriptHebrew },
        #endif

        { 0xff21,    26, kScriptLatin },        // Full-width Latin alahpabet. Used by Asian scripts.
        { 0xff41,    26, kScriptLatin },        // Full-width Latin alahpabet. Used by Asian scripts.
        { 0xff66,    10, kScriptKatakana },     // Half-width Katakana.
        { 0xff71,    45, kScriptKatakana },     // Half-width Katakana.
        { 0xffa0,    31, kScriptHangul },       // Half-width Hangul.
        { 0xffc2,     6, kScriptHangul },       // Half-width Hangul.
        { 0xffca,     6, kScriptHangul },       // Half-width Hangul.
        { 0xffd2,     6, kScriptHangul },       // Half-width Hangul.
        { 0xffda,     3, kScriptHangul }        // Half-width Hangul.
    };

#endif // EATEXT_SCRIPT_CHAR_SUPPORT

const ScriptTableEntry* gpScriptTableEntryArray     = gScriptTableEntryArray;
const size_t            kScriptTableEntryArrayCount = sizeof(gScriptTableEntryArray) / sizeof(gScriptTableEntryArray[0]);

EATEXT_API Script GetScriptFromChar(Char c)
{
    // We do a classic binary search of the RLE array.
    // Todo: Convert this to a hash table or some other kind of fast structure.
    int nLower = 0; // This must be a signed type.
    int nUpper = (c < 255) ? 8 : (int)((unsigned)kScriptTableEntryArrayCount - 1);

    while(nLower <= nUpper)
    {
        const int nMid = (nLower + nUpper) / 2;

        if(c < gScriptTableEntryArray[nMid].mnBegin)
            nUpper = nMid - 1;
        else if(c >= (gScriptTableEntryArray[nMid].mnBegin + gScriptTableEntryArray[nMid].mnCount))
            nLower = nMid + 1;
        else
            return (Script)gScriptTableEntryArray[nMid].mnScript;
    }

    return kScriptCommon;
}

// GetLayoutScriptFromChar
//
// The purpose of this function is to adjust values returned from GetScriptFromChar 
// as needed for layout. GetScriptFromChar follows the Unicode Standard in characterizing 
// chars, but in practice we sometimes need chars to act differently during layout.
// Typically GetScriptFromChar will say that a char is kScriptCommon, but during layout
// it's not really a neutral common script character.
//
EATEXT_API Script GetLayoutScriptFromChar(Char c)
{
    // Process exception characters. 
    // If this list gets too long, convert it to a table lookup.
    if(c == 0x0640) // This is the Arabic tatweel character, which is a modifier char.
        return kScriptInherited; // Could possibly return kScriptArabic.

    return GetScriptFromChar(c);
}

///////////////////////////////////////////////////////////////////////////////
// LocaleScriptArray
///////////////////////////////////////////////////////////////////////////////

#if (EATEXT_LOCALE_SCRIPT_SUPPORT > 1)

    /// gLocaleScriptArray
    ///
    /// Locales are represented as strings and are of the form: <language>[-<location>], where the 
    /// language is a lower case two or three letter ISO-639 code and the location is a two or 
    /// three character lower case ISO-3166 code which usually refers to a country. 
    ///
    /// This list of languages is not a full set of ISO 639 languages, but is simply a set of 
    /// languages that are primary the set of scripts.
    ///
    const Char gLocaleScriptArray[][4] =
    {
        {   0,   0,   0,  0 },  // kScriptCommon          // Todo: fix this.
        {   0,   0,   0,  0 },  // kScriptInherited       // Todo: fix this.
        { 'a', 'r',   0,  0 },  // kScriptArabic
        { 'h', 'y',   0,  0 },  // kScriptArmenian
        { 'b', 'n',   0,  0 },  // kScriptBengali
        { 'e', 'n',   0,  0 },  // kScriptBraille
        { 'z', 'h',   0,  0 },  // kScriptBopomofo
        {   0,   0,   0,  0 },  // kScriptBuhid           // Todo: fix this.
        { 'i', 'u',   0,  0 },  // kScriptCanadianAboriginal
        { 'c', 'h', 'r',  0 },  // kScriptCherokee
        { 'c', 'o', 'p',  0 },  // kScriptCoptic
        {   0,   0,   0,  0 },  // kScriptCypriot         // Todo: fix this.
        { 'r', 'u',   0,  0 },  // kScriptCyrillic
        {   0,   0,   0,  0 },  // kScriptDeseret
        { 'h', 'i',   0,  0 },  // kScriptDevanagari
        { 'a', 'm',   0,  0 },  // kScriptEthiopic
        { 'k', 'a',   0,  0 },  // kScriptGeorgian
        {   0,   0,   0,  0 },  // kScriptGothic          // Todo: fix this.
        { 'e', 'l',   0,  0 },  // kScriptGreek
        { 'g', 'u',   0,  0 },  // kScriptGujarati
        { 'p', 'a',   0,  0 },  // kScriptGurmukhi
        { 'j', 'a',   0,  0 },  // kScriptHan
        { 'k', 'o',   0,  0 },  // kScriptHangul
        {   0,   0,   0,  0 },  // kScriptHanunoo         // Todo: fix this.
        { 'h', 'e',   0,  0 },  // kScriptHebrew
        { 'j', 'a',   0,  0 },  // kScriptHiragana
        { 'k', 'n',   0,  0 },  // kScriptKannada
        { 'j', 'a',   0,  0 },  // kScriptKatakana
        { 'k', 'm',   0,  0 },  // kScriptKhmer
        { 'l', 'o',   0,  0 },  // kScriptLao
        { 'e', 'n',   0,  0 },  // kScriptLatin
        {   0,   0,   0,  0 },  // kScriptLimbu           // Todo: fix this.
        {   0,   0,   0,  0 },  // kScriptLinearB         // Todo: fix this.
        { 'm', 'l',   0,  0 },  // kScriptMalayalam
        { 'm', 'n',   0,  0 },  // kScriptMongolian
        { 'm', 'y',   0,  0 },  // kScriptMyanmar
        {   0,   0,   0,  0 },  // kScriptOgham           // Todo: fix this.
        {   0,   0,   0,  0 },  // kScriptOldItalic       // Todo: fix this.
        { 'o', 'r',   0,  0 },  // kScriptOriya
        {   0,   0,   0,  0 },  // kScriptOsmanya         // Todo: fix this.
        {   0,   0,   0,  0 },  // kScriptRunic           // Todo: fix this.
        {   0,   0,   0,  0 },  // kScriptShavian         // Todo: fix this.
        { 's', 'i',   0,  0 },  // kScriptSinhala
        { 's', 'y', 'r',  0 },  // kScriptSyriac
        { 't', 'l',   0,  0 },  // kScriptTagalog
        {   0,   0,   0,  0 },  // kScriptTagbanwa        // Todo: fix this.
        {   0,   0,   0,  0 },  // kScriptTaiLe           // Todo: fix this.
        { 't', 'a',   0,  0 },  // kScriptTamil
        { 't', 'e',   0,  0 },  // kScriptTelugu
        { 'd', 'v',   0,  0 },  // kScriptThaana
        { 't', 'h',   0,  0 },  // kScriptThai
        { 'b', 'o',   0,  0 },  // kScriptTibetan
        { 'u', 'g', 'a',  0 },  // kScriptUgaritic
        {   0,   0,   0,  0 }   // kScriptYi              // Todo: fix this.
    };

#endif // EATEXT_LOCALE_SCRIPT_SUPPORT

EATEXT_API const Char* GetLocaleFromScript(Script script, bool bForceValid)
{
    #if EATEXT_LOCALE_SCRIPT_SUPPORT > 1

        if((script >= kScriptStart) && (script <= kScriptEnd))
        {
            if(*gLocaleScriptArray[script])
                return gLocaleScriptArray[script]; // Possibly consider returning a shareable pointer.
        }

        if(bForceValid)
            return gLocaleScriptArray[kScriptLatin];
        return NULL;

    #else

        static const Char kStrAR[] = { 'a', 'r', 0 };
        static const Char kStrRU[] = { 'r', 'u', 0 };
        static const Char kStrHI[] = { 'h', 'i', 0 };
        static const Char kStrEL[] = { 'e', 'l', 0 };
        static const Char kStrJA[] = { 'j', 'a', 0 };
        static const Char kStrKO[] = { 'k', 'o', 0 };
        static const Char kStrHE[] = { 'h', 'e', 0 };
        static const Char kStrEN[] = { 'e', 'n', 0 };
        static const Char kStrTL[] = { 't', 'l', 0 };
        static const Char kStrTH[] = { 't', 'h', 0 };

        switch (script)
        {
            case kScriptArabic:
                return kStrAR;
            case kScriptCyrillic:
                return kStrRU;
            case kScriptDevanagari:
                return kStrHI;
            case kScriptGreek:
                return kStrEL;
            case kScriptHan:
                return kStrJA;
            case kScriptHangul:
                return kStrKO;
            case kScriptHebrew:
                return kStrHE;
            case kScriptHiragana:
                return kStrJA;
            case kScriptKatakana:
                return kStrJA;
            case kScriptLatin:
                return kStrEN;
            case kScriptTagalog:
                return kStrTL;
            case kScriptThai:
                return kStrTH;

            case kScriptYi:
            case kScriptUgaritic:
            case kScriptTibetan:
            case kScriptThaana:
            case kScriptTelugu:
            case kScriptTamil:
            case kScriptTaiLe:
            case kScriptTagbanwa:
            case kScriptSyriac:
            case kScriptSinhala:
            case kScriptShavian:
            case kScriptRunic:
            case kScriptOsmanya:
            case kScriptOriya:
            case kScriptOldItalic:
            case kScriptOgham:
            case kScriptMyanmar:
            case kScriptMongolian:
            case kScriptMalayalam:
            case kScriptLinearB:
            case kScriptLimbu:
            case kScriptLao:
            case kScriptKhmer:
            case kScriptKannada:
            case kScriptHanunoo:
            case kScriptGurmukhi:
            case kScriptGujarati:
            case kScriptGothic:
            case kScriptGeorgian:
            case kScriptEthiopic:
            case kScriptDeseret:
            case kScriptCypriot:
            case kScriptCoptic:
            case kScriptCherokee:
            case kScriptCanadianAboriginal:
            case kScriptBuhid:
            case kScriptBopomofo:
            case kScriptBraille:
            case kScriptBengali:
            case kScriptArmenian:
            case kScriptInherited:
            case kScriptCommon:
            case kScriptUnknown:
            default:
                break;
        }

        if(bForceValid)
            return kStrEN;
        return NULL;

    #endif // EATEXT_LOCALE_SCRIPT_SUPPORT
}

} // namespace Text

} // namespace EA

///////////////////////////////////////////////////////////////////////////////
// EATextStyle.cpp
//
// By Paul Pedriana - 2004
//
///////////////////////////////////////////////////////////////////////////////

#include <EAText/EAText.h>
#include <EAText/EATextStyle.h>
#include <EAStdC/EAString.h>
#include <EAStdC/EAHashString.h>
using namespace EA::StdC;
#include <coreallocator/icoreallocator_interface.h>
#include <coreallocator/icoreallocatormacros.h>
#include EA_ASSERT_HEADER
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

namespace EA
{

namespace Text
{

    FontStyle::FontStyle()
      : mfSize(12.f), mStyle(kStyleDefault), mfWeight(kWeightDefault), 
        mVariant(kVariantDefault), mPitch(kPitchDefault), mSmooth(kSmoothDefault),
        mEffect(kEffectNone), mfEffectX(1.f), mfEffectY(1.f)
    {
        for(uint32_t i = 0; i < kFamilyNameArrayCapacity; i++)
            mFamilyNameArray[i][0] = 0; 
    }

    FontStyle::FontStyle(const FontStyle& fs)
    {
        operator=(fs);
    }

    FontStyle& FontStyle::operator=(const FontStyle& fs)
    {
        if(&fs != this)
        {
            mfSize      = fs.mfSize;
            mStyle      = fs.mStyle;
            mfWeight    = fs.mfWeight; 
            mVariant    = fs.mVariant;
            mPitch      = fs.mPitch;
            mSmooth     = fs.mSmooth;
            mEffect     = fs.mEffect;
            mfEffectX   = fs.mfEffectX;
            mfEffectY   = fs.mfEffectY;

            for(uint32_t i = 0; i < kFamilyNameArrayCapacity; i++)
                Strlcpy(mFamilyNameArray[i], fs.mFamilyNameArray[i], kFamilyNameCapacity); 
        }

        return *this;
    }

    EATEXT_API bool operator==(const FontStyle& a, const FontStyle& b)
    {
        // Compare built-in types.
        if((a.mfSize     == b.mfSize)    &&
           (a.mStyle     == b.mStyle)    &&
           (a.mfWeight   == b.mfWeight)  &&
           (a.mVariant   == b.mVariant)  &&
           (a.mPitch     == b.mPitch)    &&
           (a.mSmooth    == b.mSmooth)   &&
           (a.mEffect    == b.mEffect)   &&
           (a.mfEffectX  == b.mfEffectX) &&
           (a.mfEffectY  == b.mfEffectY))
        {
            // Compare family name.
            for(uint32_t i = 0; i < kFamilyNameArrayCapacity; i++)
            {
                if(Strcmp(a.mFamilyNameArray[i], b.mFamilyNameArray[i]) != 0)
                    return false;
            }

            return true;
        }

        return false;
    }

    ///////////////////////////////////////////////////////////////////////////
    // TextStyle
    ///////////////////////////////////////////////////////////////////////////

    TextStyle::TextStyle()
      : mParentId(0), mColor(0xffffffff), mColorBackground(0x00000000), mEffectBaseColor(0xffffffff), mEffectColor(0xffffffff), 
        mHighLightColor(0x00000000), mnDecorationFlags(kDFDefault), mDirection(kDirectionDefault), 
        mOrientation(kOrientationDefault), mHAlignment(kHADefault), mVAlignment(kVADefault), 
        mJustify(kJustifyDefault), mTextWrap(kTWDefault), mTextOverflow(kTODefault), 
        mEmphasisStyle(kESDefault), mEmphasisPosition(kEPDefault), mDigitSubstitution(kDSDefault), 
        mPasswordMode(kPMDefault), mfStretch(1.f), mfLetterSpacing(0.f), mfWordSpacing(0.f), 
        mfLineSpace(0.f)
    {
        mStyleName[0] = 0;
    }

    TextStyle::TextStyle(const TextStyle& ts)
      : FontStyle(NoInit())
    {
        operator=(ts);
    }

    TextStyle& TextStyle::operator=(const TextStyle& ts)
    {
        if(&ts != this)
            memcpy(this, &ts, sizeof(TextStyle));

        // Explicit member-by-member init, required if this class is not a POD.
        //FontStyle::operator=(ts);
        //
        //memcpy(mStyleName, b.mStyleName, sizeof(mStyleName));
        //mParentId          = b.mParentId;
        //mColor             = b.mColor;
        //mColorBackground   = b.mColorBackground;
        //mnDecorationFlags  = b.mnDecorationFlags;
        //mDirection         = b.mDirection;
        //mOrientation       = b.mOrientation;
        //mHAlignment        = b.mHAlignment;
        //mVAlignment        = b.mVAlignment;
        //mJustify           = b.mJustify;
        //mTextWrap          = b.mTextWrap;
        //mTextOverflow      = b.mTextOverflow;
        //mEmphasisStyle     = b.mEmphasisStyle;
        //mEmphasisPosition  = b.mEmphasisPosition;
        //mDigitSubstitution = b.mDigitSubstitution;
        //mPasswordMode      = b.mPasswordMode;
        //mfStretch          = b.mfStretch;
        //mfLetterSpacing    = b.mfLetterSpacing;
        //mfWordSpacing      = b.mfWordSpacing;
        //mfLineSpace        = b.mfLineSpace;

        return *this;
    }

    bool operator==(const TextStyle& a, const TextStyle& b)
    {
        if(operator==((FontStyle&)a, (const FontStyle&)b)) // If the base class compares as equal...
        {
            return ((Strcmp(a.mStyleName, b.mStyleName) == 0) &&
                    (a.mParentId          == b.mParentId) &&
                    (a.mColor             == b.mColor) &&
                    (a.mColorBackground   == b.mColorBackground) &&
                    (a.mnDecorationFlags  == b.mnDecorationFlags) &&
                    (a.mDirection         == b.mDirection) &&
                    (a.mOrientation       == b.mOrientation) &&
                    (a.mHAlignment        == b.mHAlignment) &&
                    (a.mVAlignment        == b.mVAlignment) &&
                    (a.mJustify           == b.mJustify) &&
                    (a.mTextWrap          == b.mTextWrap) &&
                    (a.mTextOverflow      == b.mTextOverflow) &&
                    (a.mEmphasisStyle     == b.mEmphasisStyle) &&
                    (a.mEmphasisPosition  == b.mEmphasisPosition) &&
                    (a.mDigitSubstitution == b.mDigitSubstitution) &&
                    (a.mPasswordMode      == b.mPasswordMode) &&
                    (a.mfStretch          == b.mfStretch) &&
                    (a.mfLetterSpacing    == b.mfLetterSpacing) &&
                    (a.mfWordSpacing      == b.mfWordSpacing) &&
                    (a.mfLineSpace        == b.mfLineSpace) &&
                    (a.mEffectColor       == b.mEffectColor) &&
                    (a.mHighLightColor    == b.mHighLightColor));
        }

        return false;
    }

    // Compute the hash of a text style. We do this by creating a temporary digest and then
    // hashing the digest. Floats a cast to uint8_t because we don't want to hash the
    // least-significant bits. Enums are also cast to uint8_t because most of them have
    // less than 256 unique values.
    size_t TextStyleHash::operator()(const TextStyle& style) const
    {
        const size_t kMaxDigestSize = 384;
        uint8_t  digest[kMaxDigestSize];
        uint8_t* pNext = digest;

        // Copy the family name as the first part of the digest
        for(const Char* pFamily = &style.mFamilyNameArray[0][0]; *pFamily; ++pFamily) 
            *pNext++ = (uint8_t)*pFamily; // This isn't perfect, as it loses high bits from the name. In practice the name is nearly always ASCII, though.

        // Copy the numerical values. Floats and enums get converted to uint8_t because
        // we don't care about the low / high bits.
        for(const Char* pName = style.mStyleName; *pName; ++pName) 
            *pNext++ = (uint8_t)*pName; // This isn't perfect, as it loses high bits from the name. In practice the name is nearly always ASCII, though.

        *pNext++ = (uint8_t)style.mfSize;
        *pNext++ = (uint8_t)style.mStyle;
        *pNext++ = (uint8_t)style.mfWeight;
        *pNext++ = (uint8_t)style.mVariant;
        *pNext++ = (uint8_t)style.mPitch;
        *pNext++ = (uint8_t)style.mSmooth;
        memcpy(pNext, &style.mParentId, sizeof(style.mParentId));
        pNext += sizeof(style.mParentId);
        memcpy(pNext, &style.mColor, sizeof(style.mColor));
        pNext += sizeof(style.mColor);
        memcpy(pNext, &style.mColorBackground, sizeof(style.mColorBackground));
        pNext += sizeof(style.mColorBackground);
        *pNext++ = (uint8_t)style.mnDecorationFlags;
        *pNext++ = (uint8_t)style.mDirection;
        *pNext++ = (uint8_t)style.mOrientation;
        *pNext++ = (uint8_t)style.mHAlignment;
        *pNext++ = (uint8_t)style.mVAlignment;
        *pNext++ = (uint8_t)style.mJustify;
        *pNext++ = (uint8_t)style.mTextWrap;
        *pNext++ = (uint8_t)style.mTextOverflow;
        *pNext++ = (uint8_t)style.mEmphasisStyle;
        *pNext++ = (uint8_t)style.mEmphasisPosition;
        *pNext++ = (uint8_t)style.mDigitSubstitution;
        *pNext++ = (uint8_t)style.mPasswordMode;
        *pNext++ = (uint8_t)style.mfStretch;
        *pNext++ = (uint8_t)style.mfLetterSpacing;
        *pNext++ = (uint8_t)style.mfWordSpacing;
        *pNext++ = (uint8_t)style.mfLineSpace;

        return FNV1(digest, pNext - digest);
    }

#if EATEXT_STYLE_MANAGER_ENABLED

    ///////////////////////////////////////////////////////////////////////////
    // StyleManager
    ///////////////////////////////////////////////////////////////////////////

	const TextStyle* StyleManager::GetStyle(uint32_t nStyleId, TextStyle* pTS) const
	{
		#if EATEXT_THREAD_SAFETY_ENABLED
			EA::Thread::AutoFutex autoMutex(mMutex);
		#endif

		const StyleMap::const_iterator it = mStyleMap.find(nStyleId);

		if(it == mStyleMap.end())
			pTS = NULL;
		else
		{
			TextStyle* const pTSTemp = (*it).second;

			if(pTS)
			   *pTS = *pTSTemp; // Copy the style
			else
				pTS =  pTSTemp; // Return pointer to the style.
		}

		return pTS;
	}

    StyleManager::StyleManager(Allocator::ICoreAllocator* pCoreAllocator)
      : mpCoreAllocator(pCoreAllocator ? pCoreAllocator : EA::Text::GetAllocator()),
        mStyleMap(),
        mnNextStyleId(1)
    {
        // Empty
    }

    StyleManager::~StyleManager()
    {
        // Empty
        for (StyleMap::iterator it = mStyleMap.begin(); it != mStyleMap.end(); ++it)
        {
            TextStyleEx* const pTS = it->second;

            if(--pTS->mnRefCount == 0)
                CORE_DELETE(mpCoreAllocator, pTS);

            it->second = NULL;
        }
    }


    uint32_t StyleManager::EnumerateStyles(uint32_t* pStyleIdArray, uint32_t nStyleIdArrayCapacity) const
    {
        EA::Thread::AutoFutex autoMutex(mMutex);

        const uint32_t nStyleCount = (uint32_t)mStyleMap.size();

        if(pStyleIdArray)
        {
            if(nStyleIdArrayCapacity > nStyleCount)
                nStyleIdArrayCapacity = nStyleCount;

            for(StyleMap::const_iterator it = mStyleMap.begin(); (it != mStyleMap.end()) && (nStyleIdArrayCapacity > 0); ++it, --nStyleIdArrayCapacity)
            {
                const uint32_t nStyleId = (*it).first;
                *pStyleIdArray++ = nStyleId;
            }
        }

        return nStyleCount;
    }

    void StyleManager::SetAllocator(Allocator::ICoreAllocator* pCoreAllocator)
    {
        mpCoreAllocator = pCoreAllocator;
    }

    void StyleManager::Shutdown()
    {
        #if EATEXT_THREAD_SAFETY_ENABLED
            EA_ASSERT(mMutex.GetLockCount() == 0);
        #endif
        //mpCoreAllocator; // Leave mpCoreAllocator as-is.
        RemoveStyle(kStyleIdAll);
        mnNextStyleId = 1;
        EA_ASSERT(mStyleMap.empty());
    }

    ///////////////////////////////////////////////////////////////////////////
    // GetStyleId
    ///////////////////////////////////////////////////////////////////////////

    EATEXT_API uint32_t GetStyleId(const char* pStyleName)
    {
        if(pStyleName && *pStyleName)
        {
            uint32_t c, nHash = UINT32_C(2166136261);
            while((c = (uint8_t)*pStyleName++) != 0)   // We implement an FNV1 hash here.
                nHash = (nHash * 16777619) ^ c;
            return nHash;
        }

        return 0;
    }

    ///////////////////////////////////////////////////////////////////////////////
    // Deprecated functions. Superceded by TextStyleReader.
    ///////////////////////////////////////////////////////////////////////////////

    namespace Parse
    {
        const uint32_t kBufferSize = 256;

        enum ParseState
        {
            kParseStateGetName,
            kParseStateGetProperties
        };

        /// GetTextLine
        /// Reads the next line of non-empty text. 
        bool GetTextLine(const char*& pText, char* pLine)
        {
            EA_ASSERT(pText && pLine);

            char*       pLineCur = pLine;
            char* const pLineEnd = pLine + kBufferSize;

            while(*pText)
            {
                if((*pText == '\n') || (*pText == '\r'))
                {
                    while((*pText == '\n') || (*pText == '\r'))
                        pText++;
                    break;
                }
                
                if(pLineCur < (pLineEnd - 1))
                    *pLineCur++ = *pText;

                pText++;
            }

            *pLineCur = 0;

            return (*pText != 0) || (*pLine != 0);
        }

        /// IsUsableLine
        /// Returns true if line is non-empty and isn't a comment line.
        bool IsUsableLine(const char* pText)
        {
            EA_ASSERT(pText);

            if(pText[0] == '\0')
                return false;
            if((pText[0] == '/') && (pText[1] == '/'))
                return false;
            return true;
        }

        /// StripSpace
        /// Removes leading and trailing space from a string.
        bool StripSpace(char* pText)
        {
            EA_ASSERT(pText);

            unsigned char* pTextBegin = (unsigned char*)pText;
            while(*pTextBegin && isspace(*pTextBegin))
                pTextBegin++;

            const size_t nStrlen = strlen((const char*)pTextBegin);
            if(pTextBegin > (unsigned char*)pText)
                memmove(pText, pTextBegin, nStrlen + 1);

            unsigned char* pTextEnd = (unsigned char*)pText + nStrlen - 1;
            while((pTextEnd >= pTextBegin) && isspace(*pTextEnd))
                *pTextEnd-- = 0;

            return (*pText != 0);
        }

        /// StripQuotes
        /// Removes leading and trailing quote marks from a string.
        bool StripQuotes(char* pText)
        {
            EA_ASSERT(pText);

            size_t nStrlen = strlen(pText);

            if(nStrlen && pText[nStrlen - 1] == '"')
                pText[--nStrlen] = 0;
            if(pText[0] == '"')
                memmove(pText, pText + 1, nStrlen * sizeof(char));

            return (*pText != 0);
        }

        /// GetProperty
        /// Expects a string like this: "font-size : 37".
        /// or this: "font-size : 37"; font-style : italic.
        /// and returns the property and value of "font-size" and "37".
        bool GetProperty(const char*& pText, char* pProperty, char* pValue)
        {
            EA_ASSERT(pText && pProperty && pValue);

            char* const pDivider = strchr((char *)pText, ':');

            if(pDivider)
            {
                size_t nLength = (size_t)(pDivider - pText);
                if(nLength >= kBufferSize)
                    nLength = kBufferSize - 1;
                Strncpy(pProperty, pText, nLength);
                pProperty[nLength] = 0;
                StripSpace(pProperty);

                char* const pSemicolon = strchr(pDivider, ';');

                if(pSemicolon)
                {
                    nLength = (size_t)(pSemicolon - pDivider);
                    if(nLength >= kBufferSize)
                        nLength = kBufferSize - 1;
                    Strncpy(pValue, pDivider + 1, nLength);
                    pValue[nLength - 1] = 0; // - 1 here because we want to get rid of the trailing ';' char.
                    pText = pSemicolon + 1;
                }
                else
                {
                    Strncpy(pValue, pDivider + 1, kBufferSize - 1);
                    pValue[kBufferSize - 1] = 0;
                    pText += strlen(pText);
                }

                StripSpace(pValue);

                return true;
            }

            return false;
        }

        /// GetNameAndId
        /// Expects a string line this: "Main Menu"
        /// or this: "Main Menu (0x12345678)"
        /// and returns the name and id from it (e.g. "Main Menu" and 0x12345678)
        bool GetNameAndId(const char* pText, char* pParentName, uint32_t& parentId)
        {
            EA_ASSERT(pText && pParentName);

            uint32_t    nId = 0;
            size_t      nLength;
            char* const pId = strchr((char *)pText, '(');

            if(pId)
            {
                nId = strtoul(pId + 1, NULL, 16);
                nLength = (size_t)(pId - pText);
            }
            else
                nLength = strlen(pText);

            if(nLength >= kBufferSize)
                nLength = kBufferSize - 1;
            Strncpy(pParentName, pText, nLength);
            pParentName[nLength] = 0;
            StripSpace(pParentName);

            if(*pParentName || nId)
            {
                if(!pParentName)
                    sprintf(pParentName, "0x%08x", (unsigned)nId);
                else if(nId == 0)
                    nId = GetStyleId(pParentName);
                parentId = nId;
                return true;
            }
            return false;
        }

        bool GetStyle(uint32_t nStyleId, const uint32_t pIdArray[], const TextStyle pTSCSSArray[], uint32_t nSize, const StyleManager* pStyleManager, TextStyle& ssCSS)
        {
            for(uint32_t i = 0; i < nSize; i++)
            {
                if(pIdArray[i] == nStyleId)
                {
                    ssCSS = pTSCSSArray[i];
                    return true;
                }
            }

            if(pStyleManager)
                return (pStyleManager->GetStyle(nStyleId, &ssCSS) != NULL);

            return false;
        }

        void Strncpy8ToChar(Char* pDestination, const char8_t* pSource, uint32_t n)
        {
            EA_ASSERT(pDestination && pSource);

            const char8_t* s = pSource - 1;
            Char*          d = pDestination - 1;

            n++;
            while(--n)
            {
                if((*++d = (uint8_t)*++s) == 0)
                {
                    while(--n)
                        *++d = 0;
                    break;
                }
            }
        }

    } // namespace Parse

    using namespace Parse;

    ///////////////////////////////////////////////////////////////////////////////
    // ParseStyleText
    //
    // We implement this in as modular and simple way as we can. If this 
    // implementation grows beyond some size then we may need to make it act like 
    // a more generic parsing engine.
    //
    EATEXT_API bool ParseStyleText(const char*& pCSSText, char* pStyleName, uint32_t& pId, TextStyle& pTSCSSStyle, 
                                   GetStyleFunc pFunc, void* pContext, AtCommandCallback pAtCallback, void* pAtContext)
    {
        //using namespace EA::StdC;

        char       currentLine[kBufferSize];
        char       currentPropertyName[kBufferSize];
        char       currentPropertyValue[kBufferSize];
        TextStyle  currentStyle;
        ParseState currentParseState = kParseStateGetName;

        while(GetTextLine(pCSSText, currentLine))
        {
            StripSpace(currentLine);

            // An @command. If a line begins with '@' then we call the user callback
            // and otherwise ignore the line. The primary use for this is so that the 
            // user can specify font files to load which happen to support the given
            // styles specified in the file.
            if(currentLine[0] == '@')
            {
                if(pAtCallback)
                    pAtCallback(currentLine + 1, pAtContext);
                continue;
            }

            if(IsUsableLine(currentLine)) // See if the line is empty or is a comment line.
            {
                switch (currentParseState)
                {
                    case kParseStateGetName:
                    {
                        // To do: Put some debug-time code in here to verify the format.
                        char* const pEnd = strchr(currentLine, '{');

                        if(pEnd)
                        {
                            *pEnd = 0;

                            char* pParent = strchr(currentLine, ':');

                            if(pParent)
                            {
                                uint32_t parentId;
                                char     parentName[256];

                                *pParent++ = 0;
                                if(GetNameAndId(pParent, parentName, parentId) && pFunc)
                                    (*pFunc)(parentId, currentStyle, pContext);
                            }

                            if(GetNameAndId(currentLine, pStyleName, pId))
                                currentParseState = kParseStateGetProperties;
                        }
                        break;
                    }

                    case kParseStateGetProperties:
                    {
                        if(currentLine[0] == '}') // If we have reached the end of the current style...
                        {
                            pTSCSSStyle = currentStyle;
                            return true;
                        }
                        else
                        {
                            const char* pText = currentLine;

                            while(GetProperty(pText, currentPropertyName, currentPropertyValue))
                            {
                                char* pValue = currentPropertyValue;

                                if(Strcmp(currentPropertyName, "font-family") == 0) // (font-family: "Helvetica Neue", arial)
                                {
                                    for(uint32_t i = 0; i < kFamilyNameArrayCapacity;)
                                    {
                                        char* const pComma = strchr(pValue, ',');
                                        if(pComma)
                                            *pComma = 0;
                                        if(StripSpace(pValue))
                                        {
                                            if(StripQuotes(pValue))
                                            {
                                                Strncpy8ToChar(currentStyle.mFamilyNameArray[i], pValue, kFamilyNameCapacity - 1);
                                                currentStyle.mFamilyNameArray[i][kFamilyNameCapacity - 1] = 0;
                                                i++;
                                            }
                                        }
                                        if(pComma)
                                            pValue = pComma + 1;
                                        else
                                            break;
                                    }
                                }
                                else if(Strcmp(currentPropertyName, "font-size") == 0) // Format = Npx or Npt. (font-size : 12px) (font-size : 12pt)
                                {
                                    // We aren't currently supporting named sizes.
                                    currentStyle.mfSize = (float)atof(pValue);
                                    EA_ASSERT(currentStyle.mfSize > 0.f);
                                }
                                else if(Strcmp(currentPropertyName, "font-style") == 0)
                                {
                                    if(Strcmp(pValue, "normal") == 0)
                                        currentStyle.mStyle = kStyleNormal;
                                    else if(Strcmp(pValue, "italic") == 0)
                                        currentStyle.mStyle = kStyleItalic;
                                    else if(Strcmp(pValue, "oblique") == 0)
                                        currentStyle.mStyle = kStyleOblique;
                                }
                                else if(Strcmp(currentPropertyName, "font-weight") == 0)
                                {
                                    if(Strcmp(pValue, "normal") == 0)
                                        currentStyle.mfWeight = 400;
                                    else if(Strcmp(pValue, "bold") == 0)
                                        currentStyle.mfWeight = 700;
                                    else // We aren't currently supporting other named weights.
                                        currentStyle.mfWeight = (float)atof(pValue);
                                }
                                else if(Strcmp(currentPropertyName, "font-variant") == 0)
                                {
                                    if(Strcmp(pValue, "normal") == 0)
                                        currentStyle.mVariant = kVariantNormal;
                                    else if(Strcmp(pValue, "small-caps") == 0)
                                        currentStyle.mVariant = kVariantSmallCaps;
                                }
                                else if(Strcmp(currentPropertyName, "font-pitch") == 0)
                                {
                                    if(Strcmp(pValue, "variable") == 0)
                                        currentStyle.mPitch = kPitchVariable;
                                    else if(Strcmp(pValue, "fixed") == 0)
                                        currentStyle.mPitch = kPitchFixed;
                                }
                                else if(Strcmp(currentPropertyName, "font-smooth") == 0)
                                {
                                    // currentStyle.mSmooth
                                    if(Strcmp(pValue, "auto") == 0)
                                        currentStyle.mSmooth = kSmoothDefault;
                                    else if(Strcmp(pValue, "never") == 0)
                                        currentStyle.mSmooth = kSmoothNone;
                                    else if(Strcmp(pValue, "always") == 0)
                                        currentStyle.mSmooth = kSmoothEnabled;
                                    //else
                                    //{   // CSS smoothing seems screwy to me. I think smoothing should occur below a given size, not above it.
                                    //    const float fSize = (float)atof(pValue);
                                    //    if(fSize > 0)
                                    //        currentStyle.mSmooth = (currentStyle.mfSize >= fSize) ? kSmoothEnabled : kSmoothNone;
                                    //}
                                }
                                else if(Strcmp(currentPropertyName, "color") == 0) // Format = #RGB or #RGBA. (color : #cc2255) (color : #cc2255ff)
                                {
                                    if(*pText == '#')
                                        pText++;

                                    currentStyle.mColor = 0xff000000 | StrtoU32(pText, NULL, 16);
                                }
                                else if(Strcmp(currentPropertyName, "background-color") == 0)
                                {
                                    if(*pText == '#')
                                        pText++;

                                    currentStyle.mColorBackground = 0xff000000 | StrtoU32(pText, NULL, 16);
                                }
                                else if(Strcmp(currentPropertyName, "text-decoration") == 0) //  (text-decoration: underline, line-through)
                                {
                                    currentStyle.mnDecorationFlags = kDFNone; // If there is a text-decoration property, then we erase any inherited properties.

                                    for(;;) // use a for loop to avoid compiler warnings that you'd get with while loop.
                                    {
                                        char* const pComma = strchr(pValue, ',');
                                        if(pComma)
                                            *pComma = 0;
                                        if(StripSpace(pValue))
                                        {
                                            if(Strcmp(pValue, "underline") == 0)
                                                currentStyle.mnDecorationFlags |= kDFUnderline;
                                            else if(Strcmp(pValue, "overline") == 0)
                                                currentStyle.mnDecorationFlags |= kDFOverline;
                                            else if(Strcmp(pValue, "line-through") == 0)
                                                currentStyle.mnDecorationFlags |= kDFLineThrough;
                                        }
                                        if(pComma)
                                            pValue = pComma + 1;
                                        else
                                            break;
                                    }
                                }
                                else if(Strcmp(currentPropertyName, "writing-mode") == 0) // lr-tb | rl-tb | tb-rl | tb-lr
                                {
                                    // To do.
                                    currentStyle.mDirection   = kDirectionDefault;
                                    currentStyle.mOrientation = kOrientationDefault;
                                }
                                else if(Strcmp(currentPropertyName, "text-align") == 0) // left | center | right | justify
                                {
                                    if(Strcmp(pValue, "left") == 0)
                                        currentStyle.mHAlignment = kHALeft;
                                    else if(Strcmp(pValue, "center") == 0)
                                        currentStyle.mHAlignment = kHACenter;
                                    else if(Strcmp(pValue, "right") == 0)
                                        currentStyle.mHAlignment = kHARight;
                                    else if(Strcmp(pValue, "justify") == 0)
                                        currentStyle.mHAlignment = kHAJustify;
                                }
                                else if(Strcmp(currentPropertyName, "text-valign") == 0) // top, middle, bottom
                                {
                                    // As of this writing (2/2005), this is not a standard CSS style.
                                    if(Strcmp(pValue, "top") == 0)
                                        currentStyle.mVAlignment = kVATop;
                                    else if(Strcmp(pValue, "middle") == 0) // HTML uses "middle" instead of center.
                                        currentStyle.mVAlignment = kVACenter;
                                    else if(Strcmp(pValue, "bottom") == 0)
                                        currentStyle.mVAlignment = kVABottom;
                                }
                                else if(Strcmp(currentPropertyName, "text-justify") == 0) // inter-word | inter-ideograph | distribute | newspaper | inter-cluster | kashida
                                {
                                    if(Strcmp(pValue, "inter-word") == 0)
                                        currentStyle.mJustify = kJustifyInterWord;
                                    else if(Strcmp(pValue, "inter-ideograph") == 0)
                                        currentStyle.mJustify = kJustifyInterIdeograph;
                                    else if(Strcmp(pValue, "distribute") == 0)
                                        currentStyle.mJustify = kJustifyDistribute;
                                    else if(Strcmp(pValue, "newspaper") == 0)
                                        currentStyle.mJustify = kJustifyNewspaper;
                                    else if(Strcmp(pValue, "inter-cluster") == 0)
                                        currentStyle.mJustify = kJustifyInterCluster;
                                    else if(Strcmp(pValue, "kashida") == 0)
                                        currentStyle.mJustify = kJustifyKashida;
                                }
                                else if(Strcmp(currentPropertyName, "wrap-option") == 0) // wrap | no-wrap | soft-wrap | hard-wrap | emergency
                                {
                                    if(Strcmp(pValue, "wrap") == 0)
                                        currentStyle.mTextWrap = kTWWrap;
                                    else if(Strcmp(pValue, "no-wrap") == 0)
                                        currentStyle.mTextWrap = kTWNone;
                                    else if(Strcmp(pValue, "soft-wrap") == 0)
                                        currentStyle.mTextWrap = kTWSoft;
                                    else if(Strcmp(pValue, "hard-wrap") == 0)
                                        currentStyle.mTextWrap = kTWHard;
                                    else if(Strcmp(pValue, "emergency") == 0)
                                        currentStyle.mTextWrap = kTWEmergency;
                                }
                                else if(Strcmp(currentPropertyName, "text-overflow-mode") == 0) // none | clip | ellipsis | ellipsis-word
                                {
                                    if(Strcmp(pValue, "none") == 0)
                                        currentStyle.mTextOverflow = kTONone;
                                    else if(Strcmp(pValue, "clip") == 0)
                                        currentStyle.mTextOverflow = kTOClip;
                                    else if(Strcmp(pValue, "ellipsis") == 0)
                                        currentStyle.mTextOverflow = kTOEllipsis;
                                }
                                else if(Strcmp(currentPropertyName, "font-emphasize-style") == 0)
                                {
                                    if(Strcmp(pValue, "none") == 0)
                                        currentStyle.mEmphasisStyle = kESNone;
                                    else if(Strcmp(pValue, "accent") == 0)
                                        currentStyle.mEmphasisStyle = kESAccent;
                                    else if(Strcmp(pValue, "dot") == 0)
                                        currentStyle.mEmphasisStyle = kESDot;
                                    else if(Strcmp(pValue, "circle") == 0)
                                        currentStyle.mEmphasisStyle = kESCircle;
                                    else if(Strcmp(pValue, "disc") == 0)
                                        currentStyle.mEmphasisStyle = kESDisc;
                                }
                                else if(Strcmp(currentPropertyName, "font-emphasize-position") == 0)
                                {
                                    if(Strcmp(pValue, "before") == 0)
                                        currentStyle.mEmphasisPosition = kEPBefore;
                                    else if(Strcmp(pValue, "after") == 0)
                                        currentStyle.mEmphasisPosition = kEPAfter;
                                }
                                else if(Strcmp(currentPropertyName, "digit-substitution") == 0) // none | context | western | national | traditional
                                {
                                    // As of this writing (2/2005), this is not a standard CSS style.
                                    if(Strcmp(pValue, "none") == 0)
                                        currentStyle.mDigitSubstitution = kDSNone;
                                    else if(Strcmp(pValue, "context") == 0)
                                        currentStyle.mDigitSubstitution = kDSContext;
                                    else if(Strcmp(pValue, "western") == 0)
                                        currentStyle.mDigitSubstitution = kDSWestern;
                                    else if(Strcmp(pValue, "national") == 0)
                                        currentStyle.mDigitSubstitution = kDSNational;
                                    else if(Strcmp(pValue, "traditional") == 0)
                                        currentStyle.mDigitSubstitution = kDSTraditional;
                                }
                                else if(Strcmp(currentPropertyName, "password-mode") == 0) // none | password
                                {
                                    // As of this writing (2/2005), this is not a standard CSS style.
                                    if(Strcmp(pValue, "none") == 0)
                                        currentStyle.mPasswordMode = kPMNone;
                                    else if(Strcmp(pValue, "password") == 0)
                                        currentStyle.mPasswordMode = kPMPassword;
                                }
                                else if(Strcmp(currentPropertyName, "font-stretch") == 0)
                                {
                                    // font-stretch is normally specified by "condensed", "semi-condensed", "normal", etc.
                                    // In practice it is often more useful for us to use floating point stretching.
                                    // We may want to establish a mapping between these names and stretch values.
                                    currentStyle.mfStretch = (float)atof(pValue);
                                }
                                else if(Strcmp(currentPropertyName, "letter-spacing") == 0) // (letter-spacing: 12px) (letter-spacing: -0.5px)
                                {
                                    currentStyle.mfLetterSpacing = (float)atof(pValue);
                                }
                                else if(Strcmp(currentPropertyName, "word-spacing") == 0)
                                {
                                    currentStyle.mfWordSpacing = (float)atof(pValue);
                                }
                                else if(Strcmp(currentPropertyName, "line-spacing") == 0)
                                {
                                    currentStyle.mfLineSpace = (float)atof(pValue);
                                    EA_ASSERT(currentStyle.mfLineSpace > 0);
                                }
                            }
                        }

                        break;
                    }
                }
            }
        }
        return false;

    } // ParseStyleText()

    struct StyleCallbackContext
    {
        const StyleManager* mStyleManager;
        const uint32_t*     mIdArray;
        const TextStyle*    mTSCSSArray;
        uint32_t            mCount;
    };
    
    static bool GetStyleCallback(uint32_t nStyleId, TextStyle& result, void* pContext)
    {
        StyleCallbackContext* pStContext = (StyleCallbackContext*)pContext;

        for(uint32_t i = 0; i < pStContext->mCount; i++)
        {
            if(pStContext->mIdArray[i] == nStyleId)
            {
                result = pStContext->mTSCSSArray[i];
                return true;
            }
        }

        if(pStContext->mStyleManager)
        {
            const TextStyle* pReturnTextStyle = pStContext->mStyleManager->GetStyle(nStyleId, &result);
            return (pReturnTextStyle != NULL);
        }

        return false;
    }

    ///////////////////////////////////////////////////////////////////////////////
    // ParseStyleText
    //
    // We implement this in as modular and simple way as we can. If this 
    // implementation grows beyond some size then we may need to make it act like 
    // a more generic parsing engine.
    //
    EATEXT_API uint32_t ParseStyleText(const char* pCSSText, char pStyleNameArray[][32], uint32_t pIdArray[], 
                                       TextStyle pTSCSSArray[], uint32_t nArrayCapacity, const StyleManager* pStyleManager)
    {
        bool bNotDone = false;
        StyleCallbackContext context = { pStyleManager, pIdArray, pTSCSSArray, 0 };

        while (context.mCount < nArrayCapacity)
        {
            bNotDone = ParseStyleText(pCSSText, &pStyleNameArray[context.mCount][0], pIdArray[context.mCount],
                                        pTSCSSArray[context.mCount], GetStyleCallback, &context);
            if (!bNotDone) 
                return context.mCount;
            context.mCount++;
        }

        do
        {
            char      dummyStyleName[32];
            uint32_t  dummyStyleId;
            TextStyle dummyStyle;

            bNotDone = ParseStyleText(pCSSText, &dummyStyleName[0], dummyStyleId, dummyStyle, GetStyleCallback, &context);

        } while (bNotDone);

        return context.mCount;

    } // ParseStyleText()

#endif // #endif // EATEXT_STYLE_MANAGER_ENABLED

} // namespace Text

} // namespace EA

/////////////////////////////////////////////////////////////////////////////
// EAText/EATextStyleReader.cpp
//
// Written by Talin. Maintained by Paul Pedriana
//
// Parser for CSS-like styles.
/////////////////////////////////////////////////////////////////////////////

#include <EAText/EATextStyleReader.h>

#if EATEXT_STYLE_MANAGER_ENABLED
#include <EAStdC/EAString.h>
using namespace EA::StdC;
#include <EASTL/fixed_vector.h>
#include EA_ASSERT_HEADER

namespace EA {
namespace Text {

static const float kDPI = 72.0f;                /// "Dots per inch"
static const float kCmToInches = 0.3937f;       /// Metric conversion factor
static const float kMmToInches = 0.03937f;      /// Metric conversion factor
static const float kMediumFontSize = 12.0f;     /// Default font size is 12
static const float kFontSizeStep = 1.15f;       /// Each larger size is 16% bigger

// Stylesheet Properties
enum TextStylePropertyID {
    Property_None,
    Property_BackgroundColor,
    Property_Color,
    Property_DigitSubstitution,
    Property_Font,
    Property_FontEffect,
    Property_FontEmphasisPosition,
    Property_FontEmphasisStyle,
    Property_FontFamily,
    Property_FontPitch,
    Property_FontSize,
    Property_FontSmooth,
    Property_FontStretch,
    Property_FontStyle,
    Property_FontVariant,
    Property_FontWeight,
    Property_LetterSpacing,
    Property_LineSpacing,
    Property_PasswordMode,
    Property_TextAlign,
    Property_TextDecoration,
    Property_TextJustify,
    Property_TextOverflowMode,
    Property_VerticalAlign,
    Property_WordSpacing,
    Property_WrapOption,
    Property_WritingMode
};

// Master property table (pre-sorted).
EA::Text::Lexer::IStaticDefinition<const char8_t, TextStylePropertyID> propertyTable[] = {
   // No entry for Property_None, because that's just a placeholder 
   { "background-color",        Property_BackgroundColor, },
   { "color",                   Property_Color, },
   { "digit-substitution",      Property_DigitSubstitution, },
   { "font",                    Property_Font, },
   { "font-effect",             Property_FontEffect, },
   { "font-emphasis-position",  Property_FontEmphasisPosition, },
   { "font-emphasis-style",     Property_FontEmphasisStyle, },
   { "font-family",             Property_FontFamily, },
   { "font-size",               Property_FontSize, },
   { "font-smooth",             Property_FontSmooth, },
   { "font-stretch",            Property_FontStretch, },
   { "font-style",              Property_FontStyle, },
   { "font-variant",            Property_FontVariant, },
   { "font-weight",             Property_FontWeight, },
   { "letter-spacing",          Property_LetterSpacing, },
   { "line-spacing",            Property_LineSpacing, },
   { "password-mode",           Property_PasswordMode, },
   { "text-align",              Property_TextAlign, },
   { "text-decoration",         Property_TextDecoration, },
   { "text-justify",            Property_TextJustify, },
   { "text-overflow-mode",      Property_TextOverflowMode, },
   { "text-valign",             Property_VerticalAlign, },
   { "vertical-align",          Property_VerticalAlign, },
   { "whitespace",              Property_WrapOption, },
   { "word-spacing",            Property_WordSpacing, },
   { "wrap-option",             Property_WrapOption, },
   { "writing-mode",            Property_WritingMode, }
};

// Units table (pre-sorted).
EA::Text::Lexer::IStaticDefinition<const char8_t, float> unitsTable[] = {
    { "cm",              kDPI * kCmToInches, },
    { "in",              kDPI, },
    { "mm",              kDPI * kMmToInches, },
    { "pc",              12.0f, },
    { "pt",              1.0f, },
    { "px",              1.0f, }
};

// Text style keyword table (pre-sorted).
static EA::Text::Lexer::IStaticDefinition<const char8_t, EA::Text::Style> fontStyleTable[] = {
    { "italic",          EA::Text::kStyleItalic, },
    { "normal",          EA::Text::kStyleNormal, },
    { "oblique",         EA::Text::kStyleOblique, }
};

// Font weight keyword table (pre-sorted).
static EA::Text::Lexer::IStaticDefinition<const char8_t, float> fontWeightTable[] = {
    { "bold",            (float)EA::Text::kWeightBold, },
    { "bolder",          (float)EA::Text::kWeightHeaviest, },
    { "lighter",         (float)EA::Text::kWeightLightest, },
    { "normal",          (float)EA::Text::kWeightNormal, }
};

// Font variant (pre-sorted).
static EA::Text::Lexer::IStaticDefinition<const char8_t, EA::Text::Variant> fontVariantTable[] = {
    { "normal",          EA::Text::kVariantNormal, },
    { "small-caps",      EA::Text::kVariantSmallCaps, }
};

// Font pitch (pre-sorted).
static EA::Text::Lexer::IStaticDefinition<const char8_t, EA::Text::Pitch> fontPitchTable[] = {
    { "fixed",           EA::Text::kPitchVariable, },
    { "variable",        EA::Text::kPitchFixed, }
};

// Font size keyword table (pre-sorted).
static EA::Text::Lexer::IStaticDefinition<const char8_t, float> fontSizeTable[] = {
    { "large",           kMediumFontSize * kFontSizeStep, },
    { "medium",          kMediumFontSize, },
    { "small",           kMediumFontSize / kFontSizeStep, },
    { "x-large",         kMediumFontSize * kFontSizeStep * kFontSizeStep, },    // Note that these * and / operations are in place
    { "x-small",         kMediumFontSize / kFontSizeStep / kFontSizeStep, },    // to make the numbers come out a certain way.
    { "xx-large",        kMediumFontSize * kFontSizeStep * kFontSizeStep * kFontSizeStep, },
    { "xx-small",        kMediumFontSize / kFontSizeStep / kFontSizeStep / kFontSizeStep, }
};

// Text decoration table (pre-sorted).
static EA::Text::Lexer::IStaticDefinition<const char8_t,uint16_t> textDecorationTable[] = {
    { "line-through",    EA::Text::kDFOverline, },
    { "none",            EA::Text::kDFNone, },
    { "overline",        EA::Text::kDFLineThrough, },
    { "underline",       EA::Text::kDFUnderline, }
};

// Vertical alignment table (pre-sorted).
static EA::Text::Lexer::IStaticDefinition<const char8_t,EA::Text::VAlignment> vAlignmentTable[] = {
    { "bottom",          EA::Text::kVABottom, },
    { "middle",          EA::Text::kVACenter, },
    { "top",             EA::Text::kVATop, }
};

// Horizontal alignment table (pre-sorted).
static EA::Text::Lexer::IStaticDefinition<const char8_t,EA::Text::HAlignment> hAlignmentTable[] = {
    { "center",          EA::Text::kHACenter, },
    { "justify",         EA::Text::kHAJustify, },
    { "left",            EA::Text::kHALeft, },
    { "right",           EA::Text::kHARight, }
};

// Text wrap table (pre-sorted).
static EA::Text::Lexer::IStaticDefinition<const char8_t, EA::Text::TextWrap> wrapOptionTable[] = {
    { "emergency",       EA::Text::kTWEmergency, },
    { "hard-wrap",       EA::Text::kTWHard, },
    { "no-wrap",         EA::Text::kTWNone, },
    { "normal",          EA::Text::kTWWrap, },
    { "nowrap",          EA::Text::kTWNone, },
    { "soft-wrap",       EA::Text::kTWSoft, },
    { "wrap",            EA::Text::kTWWrap, }
};

// Font smoothing table (pre-sorted).
static EA::Text::Lexer::IStaticDefinition<const char8_t, EA::Text::Smooth> fontSmoothTable[] = {
    { "always",          EA::Text::kSmoothEnabled, },
    { "auto",            EA::Text::kSmoothDefault, },
    { "never",           EA::Text::kSmoothNone, }
};

// Font effect table (pre-sorted).
static EA::Text::Lexer::IStaticDefinition<const char8_t, uint32_t> fontEffectTable[] = {
    { "depressed",      EA::Text::kEffectDepressed, },
    { "none",           EA::Text::kEffectNone, },
    { "outline",        EA::Text::kEffectOutline, },
    { "raised",         EA::Text::kEffectRaised, },
    { "shadow",         EA::Text::kEffectShadow, }
};

// Text justification table (pre-sorted).
static EA::Text::Lexer::IStaticDefinition<const char8_t, EA::Text::Justify> textJustifyTable[] = {
    { "distribute",      EA::Text::kJustifyDistribute, },
    { "inter-cluster",   EA::Text::kJustifyInterCluster, },
    { "inter-ideograph", EA::Text::kJustifyInterIdeograph, },
    { "inter-word",      EA::Text::kJustifyInterWord, },
    { "kashida",         EA::Text::kJustifyKashida, },
    { "newspaper",       EA::Text::kJustifyNewspaper, }
};

// text overflow table (pre-sorted).
static EA::Text::Lexer::IStaticDefinition<const char8_t ,EA::Text::TextOverflow> textOverflowTable[] = {
    { "clip",            EA::Text::kTOClip, },
    { "ellipsis",        EA::Text::kTOEllipsis, },
    { "none",            EA::Text::kTONone, }
};

// emphasis style table (pre-sorted).
static EA::Text::Lexer::IStaticDefinition<const char8_t, EA::Text::EmphasisStyle> emphasisStyleTable[] = {
    { "accent",          EA::Text::kESAccent, },
    { "circle",          EA::Text::kESCircle, },
    { "disc",            EA::Text::kESDisc, },
    { "dot",             EA::Text::kESDot, },
    { "none",            EA::Text::kESNone, }
};

// emphasis position table (pre-sorted).
static EA::Text::Lexer::IStaticDefinition<const char8_t, EA::Text::EmphasisPosition> emphasisPositionTable[] = {
    { "after",           EA::Text::kEPAfter, },
    { "before",          EA::Text::kEPBefore, }
};

// digit substitution table (pre-sorted).
static EA::Text::Lexer::IStaticDefinition<const char8_t, EA::Text::DigitSubstitution> digitSubstitutionTable[] = {
    { "context",         EA::Text::kDSContext, },
    { "national",        EA::Text::kDSNational, },
    { "none",            EA::Text::kDSNone, },
    { "traditional",     EA::Text::kDSTraditional, },
    { "western",         EA::Text::kDSWestern, }
};

// password mode table (pre-sorted).
static EA::Text::Lexer::IStaticDefinition<const char8_t, EA::Text::PasswordMode> passwordModeTable[] = {
    { "none",            EA::Text::kPMNone, },
    { "password",        EA::Text::kPMPassword, }
};

        #if defined(EA_DEBUG)
        #endif

} // namespace Text

} // namespace EA

#endif // EATEXT_STYLE_MANAGER_ENABLED

#include <EAText/EATextTypesetter.h>
#include <EAText/EATextFont.h>
#include <EAText/EATextBreak.h>
#include <EAText/internal/EATextBidi.h>
#include <EASTL/fixed_hash_set.h>
#include <EASTL/fixed_list.h>
#include <EAStdC/EAString.h>
using namespace EA::StdC;
#include EA_ASSERT_HEADER
#include <float.h>
#include <limits.h>
#include <math.h>

#ifndef EATEXT_DEBUG
    #undef  Validate
    #define Validate()
#endif

// Useful during unit testing:
// extern int EATextTest_CheckMemory_Imp(const char* pFile, int nLine);

namespace EA
{

namespace Text
{

EATEXT_API LayoutSettings& GetDefaultLayoutSettings();

namespace
{
    /// kMaxAnalysisSize
    ///
    /// For now we cap the max analysis size. Otherwise the user could kill us 
    /// with a giant block of data. What we want to do in the long run is try 
    /// to use this max analysis size but if the current line space is very 
    /// long then we can dynamically increase the analysis size as we need for
    /// a given line. We can alternatively declare that a given line of text
    /// has a maximum Unicode character length.
    ///
    const eastl_size_t kMaxAnalysisSize = 16384;

    /// SpanList
    ///
    /// Used to store the visual extents of a span of glyphs.
    ///
    typedef eastl::fixed_list<Span, 16, true> SpanList;

    inline bool SpansOverlap(const Span& a, const Span& b)
    {
        return ((a.mfEnd + 0.2f) > b.mfBegin) && // The 0.2f is floating point slop.
               ((b.mfEnd + 0.2f) > a.mfBegin);
    }

    inline void MakeSpanUnion(Span& a, const Span& b)
    {
        a.mfBegin = eastl::min_alt(a.mfBegin, b.mfBegin);
        a.mfEnd   = eastl::max_alt(a.mfEnd,   b.mfEnd);
    }

    void AddSpanToSpanList(const Span& span, SpanList& spanList)
    {
        // This implementation may appear to be algorithm of order (n^2) (i.e. slow),
        // but in practice it isn't slow because there are usually only no more than 
        // about 1 or 2 spans in the spanList. In pathological cases that don't appear
        // in this kind of typography, this kind of function might be less than optimal.

        for(SpanList::iterator it = spanList.begin(), itEnd = spanList.end(); it != itEnd; ++it)
        {
            Span spanCurrent = *it;

            if(SpansOverlap(spanCurrent, span))
            {
                MakeSpanUnion(spanCurrent, span);
                spanList.erase(it);
                return AddSpanToSpanList(spanCurrent, spanList);
            }
        }

        // There was no overlap, so add the span to the list.
        spanList.push_back(span);
    }

    void AddRectangleToRectangleSet(const Rectangle& rect, RectangleSet& rectangleSet)
    {
        // Similar to AddSpanToSpanList except spans aren't union-ed unless they 
        // have the same top/bottom values (not just vertically overlap).
        Rectangle unionRect(rect);

        // Search for and combine all spans that overlap with the new span
        for(RectangleSet::iterator it = rectangleSet.begin(); it != rectangleSet.end(); )
        {
            if((it->mTop == unionRect.mTop) && (it->mBottom == unionRect.mBottom))
            {
                if((it->mLeft <= unionRect.mRight) && (it->mRight >= unionRect.mLeft))
                {
                    if(it->mLeft < unionRect.mLeft)
                        unionRect.mLeft = it->mLeft;

                    if(it->mRight > unionRect.mRight)
                        unionRect.mRight = it->mRight;

                    it = rectangleSet.erase(it);
                    continue;
                }
            }

            ++it;
        }

        // Re-insert the merged span.
        rectangleSet.insert(unionRect);
    }

    const GlyphLayoutInfo* GetNearestTextGlyphLayoutInfo(const GlyphInfo* pGI, const GlyphLayoutInfo* pGLIBegin, 
                                                                const GlyphLayoutInfo* pGLI, const GlyphLayoutInfo* pGLIEnd)
    {
        const GlyphLayoutInfo* pGLICurrent;
        const GlyphInfo*       pGICurrent;

        // Check backwards
        for(pGLICurrent = pGLI, pGICurrent = pGI; pGLICurrent >= pGLIBegin; --pGLICurrent, --pGICurrent)
        {
            if(!pGICurrent->mbGlyphIsObject)
                return pGLICurrent;
        }

        // Check forwards
        for(pGLICurrent = pGLI, pGICurrent = pGI; pGLICurrent < pGLIEnd; ++pGLICurrent, ++pGICurrent)
        {
            if(!pGICurrent->mbGlyphIsObject)
                return pGLICurrent;
        }

        return NULL; // Either the text is empty or the text is all objects and no text.
    }

} // namespace

///////////////////////////////////////////////////////////////////////////////
// LayoutSettings
///////////////////////////////////////////////////////////////////////////////

LayoutSettings::LayoutSettings()
  : mScript(kScriptLatin),
    mDirection(kDirectionDefault),
    mbDynamicFontSelection(true),
    mTextStyleDefault(),
    mbEnableAutoHyphenation(false), 
    mbCellTopPosition(true),
    mfYScale(+1.f),
    mbEnableLigatures(false), 
    mbHideControlCharacters(false),
    mbDisplayZWG(false)
{
    memset(mLocale, 0, sizeof(mLocale));
}

LayoutSettings::LayoutSettings(const LayoutSettings& x)
{
    operator=(x);
}

LayoutSettings& LayoutSettings::operator=(const LayoutSettings& x)
{
    memcpy(mLocale, x.mLocale, sizeof(mLocale));

    mDirection              = x.mDirection;
    mScript                 = x.mScript;
    mFontSelection          = x.mFontSelection;
    mbDynamicFontSelection  = x.mbDynamicFontSelection;
    mTextStyleDefault       = x.mTextStyleDefault;
    mbEnableAutoHyphenation = x.mbEnableAutoHyphenation;
    mbCellTopPosition       = x.mbCellTopPosition;
    mfYScale                = x.mfYScale;
    mbEnableLigatures       = x.mbEnableLigatures;
    mbHideControlCharacters = x.mbHideControlCharacters;
    mbDisplayZWG            = x.mbDisplayZWG;

    return *this;
}

///////////////////////////////////////////////////////////////////////////////
// LineLayout
///////////////////////////////////////////////////////////////////////////////

LineLayout::LineLayout(Allocator::ICoreAllocator* pCoreAllocator)
  : mpCoreAllocator(pCoreAllocator ? pCoreAllocator : EA::Text::GetAllocator()),
    mCharArray(EA::Allocator::EASTLICoreAllocator(EATEXT_ALLOC_PREFIX "Typesetter/LineLayout", mpCoreAllocator)),
    mAnalysisInfoArray(EA::Allocator::EASTLICoreAllocator(EATEXT_ALLOC_PREFIX "Typesetter/AnalysisInfoArray", mpCoreAllocator)),
    mGlyphArray(EA::Allocator::EASTLICoreAllocator(EATEXT_ALLOC_PREFIX "Typesetter/GlyphArray", mpCoreAllocator)),
    mGlyphInfoArray(EA::Allocator::EASTLICoreAllocator(EATEXT_ALLOC_PREFIX "Typesetter/GlyphInfoArray", mpCoreAllocator)),
    mGlyphLayoutInfoArray(EA::Allocator::EASTLICoreAllocator(EATEXT_ALLOC_PREFIX "Typesetter/GlyphLayoutInfoArray", mpCoreAllocator)),
    mGlyphIndexArray(EA::Allocator::EASTLICoreAllocator(EATEXT_ALLOC_PREFIX "Typesetter/GlyphIndexArray", mpCoreAllocator)),
    mCharIndexArray(EA::Allocator::EASTLICoreAllocator(EATEXT_ALLOC_PREFIX "Typesetter/CharIndexArray", mpCoreAllocator)),
    mLineMetrics(),
    mLineCount(),
    mCharScheduleIndex(0),
    mbSimpleLayout(false)
{
    memset(&mLineMetrics, 0, sizeof(mLineMetrics));
}

LineLayout::LineLayout(const LineLayout& x)
{
    // We do not copy mpCoreAllocator; we copy only the contents.
    mCharArray              = x.mCharArray;
    mAnalysisInfoArray      = x.mAnalysisInfoArray;
    mGlyphArray             = x.mGlyphArray;
    mGlyphInfoArray         = x.mGlyphInfoArray;
    mGlyphLayoutInfoArray   = x.mGlyphLayoutInfoArray;
    mGlyphIndexArray        = x.mGlyphIndexArray;
    mCharIndexArray         = x.mCharIndexArray;
    mLineMetrics            = x.mLineMetrics;
    mLineCount              = x.mLineCount;
    mCharScheduleIndex      = x.mCharScheduleIndex;
    mbSimpleLayout          = x.mbSimpleLayout;
}

void LineLayout::SetAllocator(Allocator::ICoreAllocator* pCoreAllocator)
{
    mpCoreAllocator = pCoreAllocator;

    mCharArray           .get_allocator().set_allocator(pCoreAllocator);
    mAnalysisInfoArray   .get_allocator().set_allocator(pCoreAllocator);
    mGlyphArray          .get_allocator().set_allocator(pCoreAllocator);
    mGlyphInfoArray      .get_allocator().set_allocator(pCoreAllocator);
    mGlyphLayoutInfoArray.get_allocator().set_allocator(pCoreAllocator);
    mGlyphIndexArray     .get_allocator().set_allocator(pCoreAllocator);
    mCharIndexArray      .get_allocator().set_allocator(pCoreAllocator);
}

void LineLayout::Clear(bool /*bThisArgumentIsDeprecated*/)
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

///////////////////////////////////////////////////////////////////////////////
// Assign
//
void LineLayout::Assign(const LineLayout& lineLayout, int componentFlags)
{
    mpCoreAllocator = lineLayout.mpCoreAllocator;

    if(componentFlags & kComponentCharArray)
        mCharArray = lineLayout.mCharArray;
    else
        mCharArray.clear();

    if(componentFlags & kComponentCharAnalysis)
        mAnalysisInfoArray = lineLayout.mAnalysisInfoArray;
    else
        mAnalysisInfoArray.clear();

    if(componentFlags & kComponentGlyphArray)
        mGlyphArray = lineLayout.mGlyphArray;
    else
        mGlyphArray.clear();

    if(componentFlags & kComponentGlyphInfoArray)
        mGlyphInfoArray = lineLayout.mGlyphInfoArray;
    else
        mGlyphInfoArray.clear();

    if(componentFlags & kComponentGlyphLayoutInfoArray)
        mGlyphLayoutInfoArray = lineLayout.mGlyphLayoutInfoArray;
    else
        mGlyphLayoutInfoArray.clear();

    if(componentFlags & kComponentGlyphIndexArray)
        mGlyphIndexArray = lineLayout.mGlyphIndexArray;
    else
        mGlyphIndexArray.clear();

    if(componentFlags & kComponentCharIndexArray)
        mCharIndexArray = lineLayout.mCharIndexArray;
    else
        mCharIndexArray.clear();

    mLineMetrics       = lineLayout.mLineMetrics;
    mLineCount         = lineLayout.mLineCount;
    mCharScheduleIndex = lineLayout.mCharScheduleIndex;    
}

void LineLayout::Append(const LineLayout& lineLayout, int componentFlags)
{
    // This function does not increment the mLineCount member variable,
    // as it isn't necessarily so that the appended layout represents an 
    // independent line.

    // LineMetrics
    mLineMetrics.mnLineLength        += lineLayout.mLineMetrics.mnLineLength;
    mLineMetrics.mnVisibleLineLength  = 0; // This number is nearly meaningless across multiple lines.
    mLineMetrics.mfSpace              = eastl::max_alt(mLineMetrics.mfSpace,        lineLayout.mLineMetrics.mfSpace);
    mLineMetrics.mfVisibleSpace       = eastl::max_alt(mLineMetrics.mfVisibleSpace, lineLayout.mLineMetrics.mfVisibleSpace);
    mLineMetrics.mfBaseline           = eastl::max_alt(mLineMetrics.mfBaseline,     lineLayout.mLineMetrics.mfBaseline);
    mLineMetrics.mfDescent            = eastl::min_alt(mLineMetrics.mfDescent,      lineLayout.mLineMetrics.mfDescent);

    // Arrays
    // Do kComponentGlyphIndexArray and kComponentCharIndexArray before 
    // other flags, as we'll change the array size.

    if((componentFlags & kComponentGlyphIndexArray) &&
       (componentFlags & kComponentCharArray)       && 
       (componentFlags & kComponentGlyphArray))
    {
        // Append to mGlyphIndexArray.
        const eastl_size_t nGlyphArraySize      = mGlyphArray.size();
        const eastl_size_t nGlyphIndexArraySize = mGlyphIndexArray.size();

        mGlyphIndexArray.insert(mGlyphIndexArray.end(), lineLayout.mGlyphIndexArray.begin(), lineLayout.mGlyphIndexArray.end());

        for(index_t* pCurrent = mGlyphIndexArray.data() + nGlyphIndexArraySize, *pEnd = pCurrent + lineLayout.mGlyphIndexArray.size(); pCurrent < pEnd; pCurrent++)
            *pCurrent += nGlyphArraySize;
    }

    if((componentFlags & kComponentCharIndexArray) &&
       (componentFlags & kComponentCharArray)      && 
       (componentFlags & kComponentGlyphArray))
    {
        // Append to mCharIndexArray.
        const eastl_size_t nCharArraySize      = mCharArray.size();
        const eastl_size_t nCharIndexArraySize = mCharIndexArray.size();

        mCharIndexArray.insert(mCharIndexArray.end(), lineLayout.mCharIndexArray.begin(), lineLayout.mCharIndexArray.end());

        for(index_t* pCurrent = mCharIndexArray.data() + nCharIndexArraySize, *pEnd = pCurrent + lineLayout.mCharIndexArray.size(); pCurrent < pEnd; pCurrent++)
            *pCurrent += nCharArraySize;
    }

    if(componentFlags & kComponentCharArray)
        mCharArray += lineLayout.mCharArray;

    if(componentFlags & kComponentCharAnalysis)
        mAnalysisInfoArray.insert(mAnalysisInfoArray.end(), lineLayout.mAnalysisInfoArray.begin(), lineLayout.mAnalysisInfoArray.end());

    if(componentFlags & kComponentGlyphArray)
        mGlyphArray.insert(mGlyphArray.end(), lineLayout.mGlyphArray.begin(), lineLayout.mGlyphArray.end());

    if(componentFlags & kComponentGlyphInfoArray)
        mGlyphInfoArray.insert(mGlyphInfoArray.end(), lineLayout.mGlyphInfoArray.begin(), lineLayout.mGlyphInfoArray.end());

    if(componentFlags & kComponentGlyphLayoutInfoArray)
        mGlyphLayoutInfoArray.insert(mGlyphLayoutInfoArray.end(), lineLayout.mGlyphLayoutInfoArray.begin(), lineLayout.mGlyphLayoutInfoArray.end());
}

///////////////////////////////////////////////////////////////////////////////
// GetGlyphIndexFromCharIndex
//
index_t LineLayout::GetGlyphIndexFromCharIndex(index_t iChar) const
{
    if(iChar < mGlyphIndexArray.size())
    {
        EA_ASSERT(mGlyphIndexArray[iChar] < mGlyphArray.size());
        return mGlyphIndexArray[iChar];
    }

    // May want to assert that iChar <= mGlyphIndexArray.size().
    // Is it bad if the user references a char that is two indexes beyond the end?
    return mGlyphArray.size();
}

///////////////////////////////////////////////////////////////////////////////
// GetCharIndexFromGlyphIndex
//
index_t LineLayout::GetCharIndexFromGlyphIndex(index_t iGlyph) const
{
    if(iGlyph < mCharIndexArray.size())
    {
        EA_ASSERT(mCharIndexArray[iGlyph] < mCharArray.size());
        return mCharIndexArray[iGlyph];
    }

    // May want to assert that iGlyph <= mCharIndexArray.size().
    // Is it bad if the user references a glyph that is two indexes beyond the end?
    return mCharArray.size();
}

///////////////////////////////////////////////////////////////////////////////
// GetGlyphRangeFromCharRange
//
void LineLayout::GetGlyphRangeFromCharRange(index_t  iCharBegin,  index_t  iCharEnd, 
                                            index_t& iGlyphBegin, index_t& iGlyphEnd) const
{
    iGlyphBegin = GetGlyphIndexFromCharIndex(iCharBegin);
    iGlyphEnd   = GetGlyphIndexFromCharIndex(iCharEnd);
}

///////////////////////////////////////////////////////////////////////////////
// GetCharRangeFromGlyphRange
//
void LineLayout::GetCharRangeFromGlyphRange(index_t  iGlyphBegin, index_t  iGlyphEnd, 
                                            index_t& iCharBegin,  index_t& iCharEnd) const
{
    iCharBegin = GetCharIndexFromGlyphIndex(iGlyphBegin);
    iCharEnd   = GetCharIndexFromGlyphIndex(iGlyphEnd);
}

///////////////////////////////////////////////////////////////////////////////
// OffsetSegment
//
void LineLayout::OffsetSegment(float fDeltaX, float fDeltaY, index_t iGlyphBegin, index_t iGlyphEnd)
{
    if((fabs(fDeltaX) > 0.1f) || // We add some slop because a line can get moved around
       (fabs(fDeltaY) > 0.1f))   // and some precision could be lost in the process.
    {
        GlyphLayoutInfo* pGLI    = mGlyphLayoutInfoArray.begin() + iGlyphBegin;
        GlyphLayoutInfo* pGLIEnd = mGlyphLayoutInfoArray.begin() + iGlyphEnd;

        while(pGLI < pGLIEnd)
        {
            pGLI->mfPenX += fDeltaX;
            pGLI->mfPenY += fDeltaY;
            pGLI->mfX1   += fDeltaX;
            pGLI->mfY1   += fDeltaY;
            pGLI->mfX2   += fDeltaX;
            pGLI->mfY2   += fDeltaY;

            ++pGLI;
        }
    }
}

///////////////////////////////////////////////////////////////////////////////
// CalculateVisibleSpace
//
// This function calculates:
//     mLineMetrics.mnVisibleLineLength
//     mLineMetrics.mfVisibleSpace
//
void LineLayout::CalculateVisibleSpace()
{
    eastl_size_t iEnd; 

    // Calculate which character is the last space character (i.e. mnVisibleLineLength).
    // If this assertion fails, it's usually because mCharArray is empty. Were you using 
    // the LayoutSimple function and didn't specify kComponentCharArray?
    EA_ASSERT(mLineMetrics.mnLineLength <= mCharArray.size());

    for(iEnd = mLineMetrics.mnLineLength; iEnd > 0; --iEnd)
    {
        const Char c = mCharArray[iEnd - 1];

        if((c != 0x0020) && (c != 0x00A0) && (c != 0x3000)) // 0x00A0 -> kCharNBSP; 0x3000 -> kCharIDSP
            break;
    }

    mLineMetrics.mnVisibleLineLength = iEnd;

    // Calculate what the extent of the preceding glyph is (i.e. mfVisibleSpace).
    const eastl_size_t iGlyphBegin  = 0;
    const eastl_size_t iGlyphEnd    = GetGlyphIndexFromCharIndex(iEnd);

    if(iGlyphEnd)
    {
        // This isn't correct, though it will work most of the time. We need to go back and find the base char of clusters.
        GlyphLayoutInfo& gliFirst   = mGlyphLayoutInfoArray[iGlyphBegin];
        GlyphLayoutInfo& gliLast    = mGlyphLayoutInfoArray[iGlyphEnd - 1];
        mLineMetrics.mfVisibleSpace = ((gliLast.mfAdvance > 0) ? (gliLast.mfPenX + gliLast.mfAdvance) : gliLast.mfPenX) - gliFirst.mfPenX;
    }
    else
        mLineMetrics.mfVisibleSpace = 0;
}

///////////////////////////////////////////////////////////////////////////////
// GetDisplayPositionFromTextPosition
//
void LineLayout::GetDisplayPositionFromTextPosition(index_t nTextPosition, GlyphSide glyphSide,
                                                    Point& ptDisplayPosition, Direction /*layoutDirection*/) const
{
    ptDisplayPosition.mX = 0;
    ptDisplayPosition.mY = 0;

    const eastl_size_t charCount  = mCharArray.size();
    const eastl_size_t glyphCount = mGlyphLayoutInfoArray.size();

    if(glyphCount)
    {
        index_t iGlyph = GetGlyphIndexFromCharIndex(nTextPosition);

        // Do a clipping test.
        if(iGlyph >= glyphCount)
        {
            iGlyph        = (glyphCount - 1);
            nTextPosition = charCount;
            glyphSide     = kGlyphSideAfter;
        }

        const GlyphLayoutInfo* const pGlyphLayoutInfoInitial = &mGlyphLayoutInfoArray[iGlyph];
        const GlyphLayoutInfo*       pGlyphLayoutInfo        = pGlyphLayoutInfoInitial;

        const GlyphInfo* const       pGlyphInfoInitial       = &mGlyphInfoArray[iGlyph];
        const GlyphInfo*             pGlyphInfo              = pGlyphInfoInitial;

        if(glyphSide == kGlyphSideAfter)
        {
            // We need to move to the next insertion position. Often this position is at 
            // the next grapheme cluster, but in the case of ligatures, you need to split 
            // a glyph into two or three parts.

            const GlyphLayoutInfo* const pGlyphLayoutInfoEnd = mGlyphLayoutInfoArray.begin() + glyphCount;

            for(++pGlyphLayoutInfo, ++pGlyphInfo; pGlyphLayoutInfo < pGlyphLayoutInfoEnd; ++pGlyphLayoutInfo, ++pGlyphInfo)
            {
                if(pGlyphInfo->mClusterPosition == 0) // If this glyph is the beginning of a new cluster...
                    break;
            }

            --pGlyphLayoutInfo; // Move to the previous glyph, as we will be using its (mfPenX + mfAdvance).
            --pGlyphInfo;
        }

        ptDisplayPosition.mX = pGlyphLayoutInfo->mfPenX;
        ptDisplayPosition.mY = pGlyphLayoutInfo->mfPenY;

        if(glyphSide == kGlyphSideAfter)
        {
            float fAdvance = pGlyphLayoutInfoInitial->mfAdvance;

            if(pGlyphInfoInitial->mClusterSize && pGlyphInfoInitial->mClusterBreakable)
            {
                // We need to set the position to graphically be in the middle of the cluster.
                fAdvance /= pGlyphInfoInitial->mClusterSize; // To consider: Make this a multiply instead of a divide.
            }

            ptDisplayPosition.mX += fAdvance;
        }
    }
}

///////////////////////////////////////////////////////////////////////////////
// GetDisplayPositionFromTextPosition
//
float LineLayout::GetDisplayPositionFromTextPosition(index_t nTextPosition, GlyphSide glyphSide, Direction layoutDirection) const
{
    Point pos;
    GetDisplayPositionFromTextPosition(nTextPosition, glyphSide, pos, layoutDirection);

    return pos.mX;
}



///////////////////////////////////////////////////////////////////////////////
// GetGlyphSelection
//
eastl_size_t LineLayout::GetGlyphSelection(index_t iCharBegin, index_t iCharEnd, RectangleSet& rectangleSet, 
                                LayoutSettings* pLayoutSettings, float fVerticalOffset) const
{
    SpanList spanList;
    index_t  iGlyphBegin;
    index_t  iGlyphEnd;

    GetGlyphRangeFromCharRange(iCharBegin, iCharEnd, iGlyphBegin, iGlyphEnd);

    const GlyphLayoutInfo*       pGLI    = mGlyphLayoutInfoArray.begin() + iGlyphBegin;
    const GlyphLayoutInfo* const pGLIEnd = mGlyphLayoutInfoArray.begin() + iGlyphEnd;
    const GlyphInfo*             pGI     = mGlyphInfoArray.begin()       + iGlyphBegin;

    while(pGLI < pGLIEnd)
    {
        EA_ASSERT(pGI->mCharCount > 0);
        const float fAdvance = (pGLI->mfAdvance / pGI->mCharCount); // mCharCount will be > 1 when we have ligatures.

        const Span span = {
            eastl::min_alt(pGLI->mfPenX, pGLI->mfPenX + fAdvance),
            eastl::max_alt(pGLI->mfPenX, pGLI->mfPenX + fAdvance)
        };

        AddSpanToSpanList(span, spanList);

        ++pGLI;
        ++pGI;
    }

    // The span generation loop below uses a text-baseline-equals-y-coordinate-origin assumption.
    // If the user is using the top of the text line as the coordinate origin then we compensate.
    if(pLayoutSettings && pLayoutSettings->mbCellTopPosition)
        fVerticalOffset -= mLineMetrics.mfBaseline;

    for(SpanList::iterator it = spanList.begin(), itEnd = spanList.end(); it != itEnd; ++it)
    {
        const Span&     span(*it);  // Problem: We need to take into account LayoutSettings::mfYScale here.
        const Rectangle rectangle(span.mfBegin, mLineMetrics.mfBaseline + fVerticalOffset, span.mfEnd, mLineMetrics.mfDescent + fVerticalOffset);

        rectangleSet.insert(rectangle);
    }

    return rectangleSet.size();
}

///////////////////////////////////////////////////////////////////////////////
// GetGlyphDecoration
//
// For decoration selections (e.g. underline, strikethrough), we need to consider  
// that different fonts often result in different vertical positioning of underlining and linethrough. 
// As a result, we need to have different rectangles for each span and font combination.
eastl_size_t LineLayout::GetGlyphDecoration(DecorationFlags decoration, index_t iCharBegin, index_t iCharEnd, RectangleSet& rectangleSet, LayoutSettings* /*pLayoutSettings*/, float fVerticalOffset) const
{
    if(decoration != kDFNone)
    {
        index_t iGlyphBegin;
        index_t iGlyphEnd;

        GetGlyphRangeFromCharRange(iCharBegin, iCharEnd, iGlyphBegin, iGlyphEnd);

        const GlyphLayoutInfo*       pGLIFirst = mGlyphLayoutInfoArray.data();
        const GlyphLayoutInfo*       pGLI      = pGLIFirst + iGlyphBegin;
        const GlyphLayoutInfo* const pGLIEnd   = pGLIFirst + iGlyphEnd;
        const GlyphInfo*             pGI       = mGlyphInfoArray.data() + iGlyphBegin;

        FontMetrics fontMetrics;
        Rectangle   rect;
        
        // We need an independant adjustement that will not overwrite the fVerticalOffset 
        // to support both Baseline Y-Origin and Top-of-the-text Y-Origin coordinates systems.
        float fYCoordinateAdjustment = 0;
      
        // The span generation loop below uses a text-baseline-equals-y-coordinate-origin assumption.
        while(pGLI < pGLIEnd)
        {
            EA_ASSERT(pGI->mCharCount > 0);
            const float fAdvance = (pGLI->mfAdvance / pGI->mCharCount); // mCharCount will be > 1 when we have ligatures.

            rect.mLeft  = eastl::min_alt(pGLI->mfPenX, pGLI->mfPenX + fAdvance);
            rect.mRight = eastl::max_alt(pGLI->mfPenX, pGLI->mfPenX + fAdvance);

            const GlyphLayoutInfo* pGLIForMetrics = pGLI; 

            if(EA_UNLIKELY(pGI->mbGlyphIsObject)) // If the glyph refers to an object (which is rarely the case)...
            {
                // To make underlining of objects better, the object should use the underlining metrics of the text right before it. 
                // That way an object that is in the middle of a text string will have a smooth underline that is contiguous with the text string.
                pGLIForMetrics = GetNearestTextGlyphLayoutInfo(pGI, pGLIFirst, pGLI, mGlyphLayoutInfoArray.data() + mGlyphLayoutInfoArray.size());
            }

            if(pGLIForMetrics)
            {
                EA_ASSERT(pGLIForMetrics->mpFont);
                pGLIForMetrics->mpFont->GetFontMetrics(fontMetrics);

                switch (decoration) // TODO: We need to take into account LayoutSettings::mfYScale.
                {
                    case kDFNone: 
						break; // kDFNone is filtered above, but it is needed here to avoid compiler warnings.

                    case kDFOverline:
                        fYCoordinateAdjustment = ceilf(-fontMetrics.mfDescent);
                        rect.mTop       = floorf(-fontMetrics.mfOverlinePosition - (fontMetrics.mfOverlineThickness * 0.5f));
                        rect.mBottom    = floorf(-fontMetrics.mfOverlinePosition + (fontMetrics.mfOverlineThickness * 0.5f));
                        break;

                    case kDFLineThrough:
                        fYCoordinateAdjustment = ceilf(-fontMetrics.mfDescent);
                        rect.mTop       = floorf(-fontMetrics.mfLinethroughPosition - (fontMetrics.mfLinethroughThickness * 0.5f));
                        rect.mBottom    = floorf(-fontMetrics.mfLinethroughPosition + (fontMetrics.mfLinethroughThickness * 0.5f));
                        break;
                    
                    case kDFUnderline:
                        //Underline does not need any adjustment
                        rect.mTop    = ceilf(-fontMetrics.mfUnderlinePosition - (fontMetrics.mfUnderlineThickness * 0.5f));
                        rect.mBottom = ceilf(-fontMetrics.mfUnderlinePosition + (fontMetrics.mfUnderlineThickness * 0.5f));
                        break;
                }

                rect.mTop    += pGLIForMetrics->mfPenY + fVerticalOffset + fYCoordinateAdjustment;
                rect.mBottom += pGLIForMetrics->mfPenY + fVerticalOffset + fYCoordinateAdjustment;

                AddRectangleToRectangleSet(rect, rectangleSet);
            }

            ++pGLI;
            ++pGI;
        }
    }

    return rectangleSet.size();
}

///////////////////////////////////////////////////////////////////////////////
// GetFontSelection
//
void LineLayout::GetFontSelection(FontSelection& fontSelection) const
{
    for(GlyphLayoutInfoArray::const_iterator it(mGlyphLayoutInfoArray.begin()), itEnd(mGlyphLayoutInfoArray.end()); it != itEnd; ++it)
    {
        const GlyphLayoutInfo* const pGLI = &(*it);

        fontSelection.insert(pGLI->mpFont);
    }
}

///////////////////////////////////////////////////////////////////////////////
// GetLineHeight
//
void LineLayout::GetBoundingBox(float& w, float& h, bool bVisible)
{
    if(bVisible)
        w = mLineMetrics.mfSpace;
    else
    {
        if(mLineMetrics.mfVisibleSpace == 0) // If the visible space hasn't been calculated yet...
            CalculateVisibleSpace();
        w = mLineMetrics.mfVisibleSpace;
    }

    if(!mGlyphLayoutInfoArray.empty())
    {
        const GlyphLayoutInfo& gliFirst    = mGlyphLayoutInfoArray.front();
        const GlyphLayoutInfo& gliLast     = mGlyphLayoutInfoArray.back();

        h = GetLineHeight() + fabsf(gliFirst.mfPenY - gliLast.mfPenY);
    }
    else
        h = 0;
}

float LineLayout::GetLineHeight() const
{
    // Previous code which is incorrect for fractional metrics:
    // return floorf(mLineMetrics.mfBaseline) - ceilf(mLineMetrics.mfDescent);

    return ceilf(mLineMetrics.mfBaseline) - floorf(mLineMetrics.mfDescent);
}

///////////////////////////////////////////////////////////////////////////////
// Validate
//
// This function is linked away when not used, as would be the case in a release build.
//
bool LineLayout::Validate(bool bValidateSync)
{
    bool bReturnValue = true;

    if(mbSimpleLayout)
        bValidateSync = false;

    // We maintain mCharArray, mAnalysisInfoArray, and mGlyphIndexArray in parallel.
    EA_ASSERT(mCharArray.size() == mAnalysisInfoArray.size());
    if(mCharArray.size() != mAnalysisInfoArray.size())
        bReturnValue = false;

    EA_ASSERT(mCharArray.size() == mGlyphIndexArray.size());
    if(mCharArray.size() != mGlyphIndexArray.size())
        bReturnValue = false;
    if(bValidateSync)
    {
        // Verify that every entry in mGlyphIndexArray points refers to a valid mGlyphArray entry.
        for(eastl_size_t i = 0, iEnd = mGlyphIndexArray.size(), gSize = mGlyphArray.size(); i < iEnd; i++)
        {
            EA_ASSERT(mGlyphIndexArray[i] < gSize);
            if(mGlyphIndexArray[i] >= gSize)
                bReturnValue = false;
        }
    }

    // We maintain mGlyphArray, mGlyphInfoArray, mGlyphLayoutInfoArray, and mCharIndexArray in parallel.
    if(bValidateSync)
    {
        EA_ASSERT_MSG(mGlyphArray.size() == mGlyphInfoArray.size(), "LineLayout::Validate failure: Did you forget to call lineLayout.Clear before layout?");
        if(mGlyphArray.size() != mGlyphInfoArray.size())
            bReturnValue = false;
    }

    // These should always be of equal size; if they aren't synchronized then they should both be empty.
    EA_ASSERT(mGlyphArray.size() == mGlyphLayoutInfoArray.size());
    if(mGlyphArray.size() != mGlyphLayoutInfoArray.size())
        bReturnValue = false;

    if(bValidateSync)
    {
        EA_ASSERT(mGlyphArray.size() == mCharIndexArray.size());
        if(mGlyphArray.size() != mCharIndexArray.size())
            bReturnValue = false;

        // Verify that every entry in mCharIndexArray points refers to a valid mCharArray entry.
        for(eastl_size_t i = 0, iEnd = mCharIndexArray.size(), cSize = mCharArray.size(); i < iEnd; i++)
        {
            EA_ASSERT(mCharIndexArray[i] < cSize);
            if(mCharIndexArray[i] >= cSize)
                bReturnValue = false;
        }
    }

    // Verify that information in mGlyphLayoutInfoArray is sane.
    for(eastl_size_t i = 0, iEnd = mGlyphLayoutInfoArray.size(); i < iEnd; ++i)
    {
        const GlyphLayoutInfo& gli = mGlyphLayoutInfoArray[i];

        EA_ASSERT((gli.mpFont != NULL) || (mGlyphInfoArray[i].mbGlyphIsObject != 0)); // All text entries must have a Font.
        if((gli.mpFont == NULL) && (mGlyphInfoArray[i].mbGlyphIsObject == 0))
            bReturnValue = false;

        EA_ASSERT(fabs(gli.mfAdvance) < 10000);         // Sanity check.
        if(!(fabs(gli.mfAdvance) < 10000))
            bReturnValue = false;

        EA_ASSERT(fabs(gli.mfX2 - gli.mfX1) < 10000);   // Sanity check.
        if(!(fabs(gli.mfX2 - gli.mfX1) < 10000))
            bReturnValue = false;

        EA_ASSERT(fabs(gli.mfY2 - gli.mfY1) < 10000);   // Sanity check.
        if(!(fabs(gli.mfY2 - gli.mfY1) < 10000))
            bReturnValue = false;
    }

    return bReturnValue;
}

///////////////////////////////////////////////////////////////////////////////
// LineLayoutIterator
///////////////////////////////////////////////////////////////////////////////

LineLayoutIterator::LineLayoutIterator(const EA::Text::LineLayout* pLineLayout)
    : mpLineLayout(pLineLayout),
      mNextIndex(0)
{
}

void LineLayoutIterator::Reset(const EA::Text::LineLayout* pLineLayout)
{
    if(pLineLayout)
        mpLineLayout = pLineLayout;
    mNextIndex = 0;
}

bool LineLayoutIterator::GetNextTextStyleSegment(eastl_size_t& nSegmentBegin, eastl_size_t& nSegmentEnd)
{
    // We have to move past any objects that are in the layout at the current position.
    // Then we find a contiguous segment of a given TextStyle.
    // To do: This can be made faster by working with pointers instead of array indexes.

    eastl_size_t i    = mNextIndex;
    eastl_size_t iEnd = mpLineLayout->mGlyphInfoArray.size();

    for( ; i < iEnd; ++i)
    {
        if(!mpLineLayout->mGlyphInfoArray[i].mbGlyphIsObject)
            break;
    }

    nSegmentBegin = i;
    nSegmentEnd   = i;

    if(i < iEnd) // If we aren't at the end...
    {
        const index_t iChar = mpLineLayout->GetCharIndexFromGlyphIndex(nSegmentBegin);
        const EA::Text::TextStyle* const pTextStyle = mpLineLayout->mAnalysisInfoArray[iChar].mpTextStyle;

        while((i < iEnd)
            && (mpLineLayout->mAnalysisInfoArray[mpLineLayout->GetCharIndexFromGlyphIndex(i)].mpTextStyle == pTextStyle)
            && !mpLineLayout->mGlyphInfoArray[i].mbGlyphIsObject)
        {
            ++nSegmentEnd;
            ++i;
        }

        mNextIndex = i;
        return true;
    }

    mNextIndex = iEnd;
    return false;
}

bool LineLayoutIterator::GetNextObject(eastl_size_t& nObjectPosition)
{
    eastl_size_t i    = mNextIndex;
    eastl_size_t iEnd = mpLineLayout->mGlyphInfoArray.size();

    for( ; i < iEnd; i++)
    {
        if(mpLineLayout->mGlyphInfoArray[i].mbGlyphIsObject)
        {
            nObjectPosition = i;
            mNextIndex = i + 1;
            return true;
        }
    }

    mNextIndex = iEnd;
    return false;
}

///////////////////////////////////////////////////////////////////////////////
// ScheduleLocation
///////////////////////////////////////////////////////////////////////////////

bool Typesetter::ScheduleLocation::operator==(const EA::Text::Typesetter::ScheduleLocation& x)
{
    return ((mnScheduleIndex == x.mnScheduleIndex) && // The mScheduleIndex comparison here can probably be removed.
            (mnCharBase      == x.mnCharBase)      &&
            (mnCharOffset    == x.mnCharOffset));
}

index_t Typesetter::ScheduleLocation::GetCharIndex() const
{
    return mnCharBase + mnCharOffset;
}

///////////////////////////////////////////////////////////////////////////////
// Global functions
///////////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
// GetMaxFontMetrics
//
EATEXT_API void GetMaxFontMetrics(const FontSelection& fontSelection, float& fMaxBaseline, float& fMaxDescent)
{
    FontMetrics fontMetrics;

    for(FontSelection::const_iterator it = fontSelection.begin(), itEnd = fontSelection.end(); it != itEnd; ++it)
    {
        Font* const pFont = *it;

        EA_ASSERT(pFont);
        pFont->GetFontMetrics(fontMetrics);

        fMaxBaseline = eastl::max_alt(fMaxBaseline, fontMetrics.mfBaseline);
        fMaxDescent  = eastl::min_alt(fMaxDescent,  fontMetrics.mfDescent);
    }
}

EATEXT_API index_t LayoutSimple(const Char* pText, index_t nTextSize, float x, float y,
                                Font* pFont, GlyphId* pGlyphIdArray, GlyphLayoutInfo* pGlyphLayoutInfo,
                                LayoutSettings* pLayoutSettings, LineMetrics* pLineMetrics, index_t* pLineCount)
{
    index_t     nLineCount = 1;
    const float xBegin     = x;
    float       xMax       = x;

    if(!pLayoutSettings)
        pLayoutSettings = &GetDefaultLayoutSettings();

    if(!pFont && !pLayoutSettings->mFontSelection.empty())
        pFont = *pLayoutSettings->mFontSelection.begin();

    EA_ASSERT(pFont); // If this fails then the user didn't supply a font nor were there any specified in the LayoutSettings.
    if(pFont)
    {
        float fLineHeight = 0; // Zero until we need to calculate it.

        if(pLayoutSettings->mbCellTopPosition)
        {
            FontMetrics fontMetrics;

            pFont->GetFontMetrics(fontMetrics);
            y += floorf(fontMetrics.mfBaseline * pLayoutSettings->mfYScale);
        }

        GlyphMetrics glyphMetrics;

        pFont->GetGlyphIds(pText, (uint32_t)nTextSize, pGlyphIdArray, true);

        for(const Char* const pTextEnd(pText + nTextSize); pText < pTextEnd; pText++)
        {
            const Char c = *pText;

            if(x > xMax)
                xMax = x;

            pFont->GetGlyphMetrics(*pGlyphIdArray, glyphMetrics);

            pGlyphLayoutInfo->mpFont    = pFont;
            pGlyphLayoutInfo->mfPenX    = x;
            pGlyphLayoutInfo->mfPenY    = y;
            pGlyphLayoutInfo->mfX1      = x +  glyphMetrics.mfHBearingX;
            pGlyphLayoutInfo->mfY1      = y - (glyphMetrics.mfHBearingY * pLayoutSettings->mfYScale);
            pGlyphLayoutInfo->mfAdvance = glyphMetrics.mfHAdvanceX;

            if (c != L'\n')
            {
                pGlyphLayoutInfo->mfX2 = pGlyphLayoutInfo->mfX1 + glyphMetrics.mfSizeX;
                pGlyphLayoutInfo->mfY2 = pGlyphLayoutInfo->mfY1 + (glyphMetrics.mfSizeY * pLayoutSettings->mfYScale);

                x += glyphMetrics.mfHAdvanceX;
            }
            else
            {
                // We set this glyph to be empty. This is the fastest solution, as otherwise 
                // we would have to synchronize pGlyphIdArray and pGlyphLayoutInfoArray.
                pGlyphLayoutInfo->mfX2 = pGlyphLayoutInfo->mfX1;

                if(fLineHeight == 0)
                {
                    FontMetrics fontMetrics;
                    pFont->GetFontMetrics(fontMetrics);
                    fLineHeight = floorf(fontMetrics.mfLineHeight + 0.5f);
                }

                x  = xBegin;
                y += fLineHeight * pLayoutSettings->mfYScale;
                ++nLineCount;
            }

            ++pGlyphIdArray;
            ++pGlyphLayoutInfo;
        }
    }

    if(pLineMetrics)
    {
        FontMetrics fontMetrics;
        pFont->GetFontMetrics(fontMetrics);

        pLineMetrics->mfBaseline   = fontMetrics.mfBaseline;
        pLineMetrics->mfDescent    = fontMetrics.mfDescent;
        pLineMetrics->mnLineLength = nTextSize;                       // This is sensible only for the case of a single line.
        pLineMetrics->mfSpace      = nTextSize ? (xMax - xBegin) : 0;
    }

    if(pLineCount)
        *pLineCount = nLineCount;

    return nTextSize;
}

///////////////////////////////////////////////////////////////////////////////
// LayoutSimple
//
EATEXT_API index_t LayoutSimple(const Char* pText, index_t nTextSize, float x, float y, 
                                Font* pFont, LineLayout& lineLayout, 
                                LayoutSettings* pLayoutSettings, 
                                uint32_t componentFlags)
{
    lineLayout.mbSimpleLayout = true;
    lineLayout.mGlyphArray.resize(nTextSize);
    lineLayout.mGlyphLayoutInfoArray.resize(nTextSize);

    const index_t count = LayoutSimple(pText, nTextSize, x, y, pFont, 
                                        const_cast<GlyphId*>(lineLayout.mGlyphArray.data()), 
                                        const_cast<GlyphLayoutInfo*>(lineLayout.mGlyphLayoutInfoArray.data()), 
                                        pLayoutSettings, &lineLayout.mLineMetrics, &lineLayout.mLineCount);

    if(componentFlags & LineLayout::kComponentCharArray)
        lineLayout.mCharArray.assign(pText, nTextSize);

    // To consider: Support kComponentCharAnalysis, kComponentGlyphIndexArray, kComponentCharIndexArray

    // Not necessary, as currently count always == nTextSize.
    // lineLayout.mGlyphArray.resize(count);
    // lineLayout.mGlyphLayoutInfoArray.resize(count);

    return count;
}

EATEXT_API index_t LayoutSimple(const char8_t* pText, index_t nTextSize, float x, float y, 
                                Font* pFont, GlyphId* pGlyphIdArray, GlyphLayoutInfo* pGlyphLayoutInfo, 
                                LayoutSettings* pLayoutSettings, LineMetrics* pLineMetrics, index_t* pLineCount)
{
    index_t     nLineCount = 1;
    const float xBegin     = x;
    float       xMax       = x;

    if(!pLayoutSettings)
        pLayoutSettings = &GetDefaultLayoutSettings();

    if(!pFont && !pLayoutSettings->mFontSelection.empty())
        pFont = *pLayoutSettings->mFontSelection.begin();

    EA_ASSERT(pFont); // If this fails then the user didn't supply a font nor were there any specified in the LayoutSettings.
    if(pFont)
    {
        float fLineHeight = 0; // Zero until we need to calculate it.

        if(pLayoutSettings->mbCellTopPosition)
        {
            FontMetrics fontMetrics;

            pFont->GetFontMetrics(fontMetrics);
            y += floorf(fontMetrics.mfBaseline * pLayoutSettings->mfYScale);
        }

        GlyphMetrics glyphMetrics;

        pFont->GetGlyphIds(pText, (uint32_t)nTextSize, pGlyphIdArray, true);

        for(const char8_t* const pTextEnd(pText + nTextSize); pText < pTextEnd; pText++)
        {
            const char8_t c = (char8_t)(uint8_t)*pText;

            if (x > xMax)
                xMax = x;

            pFont->GetGlyphMetrics(*pGlyphIdArray, glyphMetrics);

            pGlyphLayoutInfo->mpFont    = pFont;
            pGlyphLayoutInfo->mfPenX    = x;
            pGlyphLayoutInfo->mfPenY    = y;
            pGlyphLayoutInfo->mfX1      = x +  glyphMetrics.mfHBearingX;
            pGlyphLayoutInfo->mfY1      = y - (glyphMetrics.mfHBearingY * pLayoutSettings->mfYScale);
            pGlyphLayoutInfo->mfAdvance = glyphMetrics.mfHAdvanceX;

            if (c != L'\n')
            {
                pGlyphLayoutInfo->mfX2 = pGlyphLayoutInfo->mfX1 + glyphMetrics.mfSizeX;
                pGlyphLayoutInfo->mfY2 = pGlyphLayoutInfo->mfY1 + (glyphMetrics.mfSizeY * pLayoutSettings->mfYScale);

                x += glyphMetrics.mfHAdvanceX;
            }
            else
            {
                // We set this glyph to be empty. This is the fastest solution, as otherwise 
                // we would have to synchronize pGlyphIdArray and pGlyphLayoutInfoArray.
                pGlyphLayoutInfo->mfX2 = pGlyphLayoutInfo->mfX1;

                if(fLineHeight == 0)
                {
                    FontMetrics fontMetrics;
                    pFont->GetFontMetrics(fontMetrics);
                    fLineHeight = floorf(fontMetrics.mfLineHeight + 0.5f);
                }

                x  = xBegin;
                y += fLineHeight * pLayoutSettings->mfYScale;
                ++nLineCount;
            }

            ++pGlyphIdArray;
            ++pGlyphLayoutInfo;
        }
    }

    if(pLineMetrics)
    {
        FontMetrics fontMetrics;
        pFont->GetFontMetrics(fontMetrics);

        pLineMetrics->mfBaseline   = fontMetrics.mfBaseline;
        pLineMetrics->mfDescent    = fontMetrics.mfDescent;
        pLineMetrics->mnLineLength = nTextSize;                       // This is sensible only for the case of a single line.
        pLineMetrics->mfSpace      = nTextSize ? (xMax - xBegin) : 0;
   }

    if(pLineCount)
        *pLineCount = nLineCount;

    return nTextSize;
}

///////////////////////////////////////////////////////////////////////////////
// LayoutSimple
//
EATEXT_API index_t LayoutSimple(const char8_t* pText, index_t nTextSize, float x, float y, 
                                Font* pFont, LineLayout& lineLayout, 
                                LayoutSettings* pLayoutSettings,
                                uint32_t componentFlags)
{
    lineLayout.mbSimpleLayout = true;
    lineLayout.mGlyphArray.resize(nTextSize);
    lineLayout.mGlyphLayoutInfoArray.resize(nTextSize);

    const index_t count = LayoutSimple(pText, nTextSize, x, y, pFont, 
                                        const_cast<GlyphId*>(lineLayout.mGlyphArray.data()), 
                                        const_cast<GlyphLayoutInfo*>(lineLayout.mGlyphLayoutInfoArray.data()), 
                                        pLayoutSettings, &lineLayout.mLineMetrics, &lineLayout.mLineCount);

    if(componentFlags & LineLayout::kComponentCharArray)
    {
        lineLayout.mCharArray.resize(nTextSize);
        for(index_t i = 0; i < nTextSize; i++)
            lineLayout.mCharArray[i] = (uint8_t)pText[i];
    }

    // To consider: Support kComponentCharAnalysis, kComponentGlyphIndexArray, kComponentCharIndexArray

    // Not necessary, as currently count always == nTextSize.
    // lineLayout.mGlyphArray.resize(count);
    // lineLayout.mGlyphLayoutInfoArray.resize(count);

    return count;
}

///////////////////////////////////////////////////////////////////////////////
// Typesetter
///////////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
// Typesetter
//
Typesetter::Typesetter(Allocator::ICoreAllocator* pCoreAllocator)
 :  mpCoreAllocator(pCoreAllocator ? pCoreAllocator : EA::Text::GetAllocator()),
    mLayoutSettings(GetDefaultLayoutSettings()),
    mpFontServer(NULL),

    mTextStyleArray(1), // Set to an initial size of 1, with the first item being the default style.
    mpCurrentTextStyle(NULL),
    mfLayoutSpace(0),
    mfLayoutPenX(0),
    mfLayoutPenY(0),
    mbEllipsize(false),
    mPasswordChar(0x25CF),

    mSchedule(),
    mLineBegin(),
    mLineEnd(),
    mAnalysisEnd(),
    mScheduleEnd(),

    mLineState(kLineStateComplete),
    mLineLayout(),
    mnLastLineEndIndex(0),
    mBidiRunInfoArray(),
    mbNonGeneralScriptPresent(false),
    mfPenX(0),
    mfPenXMax(0)
{
    SetDefaultTextStyle(&mLayoutSettings.mTextStyleDefault);
}

///////////////////////////////////////////////////////////////////////////////
// ~Typesetter
//
Typesetter::~Typesetter()
{
    // Empty 
}

void Typesetter::SetAllocator(Allocator::ICoreAllocator* pCoreAllocator)
{
    mpCoreAllocator = pCoreAllocator;
    
    // We pass on the allocator to our LineLayout. 
    // To consider: Allow the user to control this assignment.
    mLineLayout.SetAllocator(pCoreAllocator);

    mSchedule.get_allocator().set_allocator(pCoreAllocator);
}

///////////////////////////////////////////////////////////////////////////////
// GetLayoutSettings
//
LayoutSettings& Typesetter::GetLayoutSettings()
{
    return mLayoutSettings;
}

///////////////////////////////////////////////////////////////////////////////
// GetLayoutSettings
//
const LayoutSettings& Typesetter::GetLayoutSettings() const
{
    return mLayoutSettings;
}

///////////////////////////////////////////////////////////////////////////////
// SetLayoutSettings
//
void Typesetter::SetLayoutSettings(LayoutSettings& layoutSettings)
{
    Validate();

    mLayoutSettings = layoutSettings;

    // Make sure mLocale is valid.
    if(!mLayoutSettings.mLocale[0])
        Strcpy(mLayoutSettings.mLocale, EATEXT_DEFAULT_LOCALE);

    // Make sure mScript is valid.
    if(mLayoutSettings.mScript < kScriptStart) // If the script is not set...
        mLayoutSettings.mScript = GetScriptFromLocale(mLayoutSettings.mLocale); 

    // Make sure mDirection is valid.
    if((mLayoutSettings.mDirection != kDirectionLTR) &&  // If the direction is not specific...
       (mLayoutSettings.mDirection != kDirectionRTL))
    {
        ScriptProperties scriptProperties;

        GetScriptProperties(mLayoutSettings.mScript, &scriptProperties, true);
        mLayoutSettings.mDirection = (scriptProperties.mbRTL ? kDirectionRTL : kDirectionLTR);
    }

    // The user should supply a font selection or the user 
    // supply a FontServer so we can get our own fonts.
    // We don't assert that condition here, but will do so
    // when the user tries to do layout.

    Validate();
}

///////////////////////////////////////////////////////////////////////////////
// GetLayoutSpace
//
void Typesetter::GetLayoutSpace(float& fSpace, float& fPenX, float& fPenY) const
{
    fSpace = mfLayoutSpace;
    fPenX  = mfLayoutPenX;
    fPenY  = mfLayoutPenY;
}

///////////////////////////////////////////////////////////////////////////////
// SetLayoutSpace
//
void Typesetter::SetLayoutSpace(float fSpace, float fPenX, float fPenY)
{
    mfLayoutSpace = fSpace;
    mfLayoutPenX  = fPenX;
    mfLayoutPenY  = fPenY;
}

///////////////////////////////////////////////////////////////////////////////
// SetFontServer
//
void Typesetter::SetFontServer(FontServer* pFontServer)
{
    mpFontServer = pFontServer;
}

///////////////////////////////////////////////////////////////////////////////
// SetDefaultTextStyle
//
void Typesetter::SetDefaultTextStyle(const TextStyle* pDefaultTextStyle)
{
    if(pDefaultTextStyle)
    {
        mLayoutSettings.mTextStyleDefault = *pDefaultTextStyle;
        mTextStyleArray[0] = &mLayoutSettings.mTextStyleDefault;

        // Setting mpCurrentStyle is something we need to do but it should only 
        // be done between paragraph layouts. We assert so here.
        EA_ASSERT(mLineState == kLineStateComplete);
        mpCurrentTextStyle = mTextStyleArray[0];
    }
}

///////////////////////////////////////////////////////////////////////////////
// GetDefaultTextStyle
//
const TextStyle& Typesetter::GetDefaultTextStyle() const
{
    return mLayoutSettings.mTextStyleDefault;
}

///////////////////////////////////////////////////////////////////////////////
// Reset
//
void Typesetter::Reset(bool bClearSchedule)
{
    Validate();

    if(bClearSchedule)
    {
        // Clear the item list
        mSchedule.clear();
        mScheduleEnd.mnScheduleIndex = 0;
        mScheduleEnd.mnCharOffset = 0;
        mScheduleEnd.mnCharBase = 0;

        // We're starting from the beginning of the schedule.
        mLineBegin   = mScheduleEnd;
        mAnalysisEnd = mScheduleEnd;

        mnLastLineEndIndex = 0; // Go back to the the paragraph beginning.
    } 
    // Else reset the current item to the start of the current line,
    // as we're going to re-use the items that are already in the queue.

    mLineEnd     = mLineBegin;
    mAnalysisEnd = mLineBegin;

    // Reset our style information. Preserve the first entry.
    mTextStyleArray.resize(1);
    mpCurrentTextStyle = &mLayoutSettings.mTextStyleDefault;

    // This is currently a paragraph-level setting, so we reset it here 
    // as opposed to setting it in NextLine(). There would be optimization 
    // opportunities if it were line-based, but on the other hand text
    // of a paragraph tends to use all the same script.
    mbNonGeneralScriptPresent = false;

    // Force the line state to complete, regardless of what it might actually
    // be at this time. This way, NextLine won't think we're calling it while
    // in the middle of processing the previous line.
    mLineState = kLineStateComplete;
    NextLine(false); // This will clear the current LineLayout data.
    mLineLayout.mCharScheduleIndex = 0; // Reset the paragraph layout as well.

    Validate();
}

///////////////////////////////////////////////////////////////////////////////
// GetLineState
//
Typesetter::LineState Typesetter::GetLineState() const
{
    return mLineState;
}

///////////////////////////////////////////////////////////////////////////////
// ProcessLine
//
// ProcessLine determines if there is enough accumulated text to form a 
// complete wrapped line. The answer is either kLineFull (meaning 'definitely yes') 
// or kLinePartial (meaning 'definitely no or unsure').
//
Typesetter::LineState Typesetter::ProcessLine()
{
    Validate();

    if(mLineState != kLineStateFull) // If we haven't completed filling the line...
    {
        mfPenX = 0;
        mfPenXMax = 0;
        mBidiRunInfoArray.clear();

        // We need to have a check that tests if the analysis text is not 
        // long enough to find the end of a line and increase the amount
        // of analysis we do. Currently we unilaterally stop at kMaxAnalysisSize,
        // whereas there are pathological cases whereby this might not be
        // enough. 
        UpdateAnalysis();

        // What we do in the short run is always re-shape the line from the beginning. 
        // We don't yet attempt to do iterative shaping. Once we have some confidence 
        // in our system then we can attempt iterative shaping. Recall that shaping
        // is the conversion of Unicode characters to glyphs, including substitutions
        // and rearrangements of glyphs as needed.
        ShapeText();

        // Once the text is shaped (converted to glyphs), we can proceed to line breaking.
        // We do this by measuring the glyphs and finding the last line breakable point
        // that fits within our margins.
        UpdateLineState();
    }

    Validate();

    return mLineState;
}

///////////////////////////////////////////////////////////////////////////////
// IsScheduleEmpty
//
bool Typesetter::IsScheduleEmpty() const
{
    return (mAnalysisEnd.mnScheduleIndex == mScheduleEnd.mnScheduleIndex);
}

///////////////////////////////////////////////////////////////////////////////
// GetScheduleLocationFromCharIndex
//
void Typesetter::GetScheduleLocationFromCharIndex(index_t charIndex, ScheduleLocation& scheduleLocation, 
                                                    bool bCharIndexIsLineRelative) const
{
    // We have little choice but to iterate mSchedule. Since mSchedule is ordered,
    // it should be feasible to do a binary search of it instead of a linear search.
    // We'll implement a linear search for now and consider making it binary if it 
    // turns out we are working with large schedule sizes.

    if(bCharIndexIsLineRelative)
        charIndex += mLineLayout.mCharScheduleIndex;

    index_t charSum = 0;

    for(eastl_size_t i = 0, iEnd = mSchedule.size(); i < iEnd; ++i)
    {
        const Item& item = mSchedule[i];

        if(charIndex < (charSum + item.mCount)) // If the charIndex refers to this schedule Item...
        {
            scheduleLocation.mnScheduleIndex = i;
            scheduleLocation.mnCharBase      = charSum;
            scheduleLocation.mnCharOffset    = charIndex - charSum;
            return;
        }

        charSum += item.mCount;
    }

    EA_ASSERT((mScheduleEnd.mnScheduleIndex == mSchedule.size()) && 
              (mScheduleEnd.mnCharBase      == charSum)          && 
              (mScheduleEnd.mnCharOffset    == 0));

    scheduleLocation = mScheduleEnd;
}

///////////////////////////////////////////////////////////////////////////////
// GetScheduleItemFromCharIndex
//
Typesetter::Item* Typesetter::GetScheduleItemFromCharIndex(index_t charIndex, bool bCharIndexIsLineRelative)
{
    ScheduleLocation scheduleLocation;

    GetScheduleLocationFromCharIndex(charIndex, scheduleLocation, bCharIndexIsLineRelative);

    EA_ASSERT(scheduleLocation.mnScheduleIndex < mSchedule.size());
    return &mSchedule[scheduleLocation.mnScheduleIndex];
}

///////////////////////////////////////////////////////////////////////////////
// AddTextStyle
//
const TextStyle* Typesetter::AddTextStyle(const TextStyle * textStyle)
{
    // The mTextStyleArray member is an array of all unique styles that are
    // in effect for the current layout. The Reset function clears all but
    // the first mTextStyleArray entry. When the user calls this AddTextStyle
    // function, we see if there is an existing match and simply return it.
    // Otherwise we append the textStyle to mTextStyleArray. There is no need
    // for reference counting of the usage of these text styles, as the 
    // lifetime of these elements is clearly defined and controlled internally
    // to this class.

    for(eastl_size_t i = 0, iEnd = mTextStyleArray.size(); i < iEnd; ++i)
    {
        if(mTextStyleArray[i] && *textStyle == *mTextStyleArray[i])
            return mTextStyleArray[i];
    }

    mTextStyleArray.push_back(textStyle);
    return mTextStyleArray.back();
}

///////////////////////////////////////////////////////////////////////////////
// AddTextRun
//
void Typesetter::AddTextRun(const Char* pText, index_t nTextLength)
{
    Validate();
    EA_ASSERT(mpCurrentTextStyle);

    // Add the text run to the item list.
    mSchedule.push_back();
    Item& item = mSchedule.back();

    item.mType   = kItemTypeText;
    item.mIndex  = mScheduleEnd.mnCharBase;
    item.mCount  = nTextLength;
    item.mpStyle = mpCurrentTextStyle;

    EA_ASSERT(pText); // A nTextLength of zero should be OK.
    item.mText.mpCharData = pText;

    // Set the end location
    mScheduleEnd.mnScheduleIndex += 1;
    mScheduleEnd.mnCharBase      += item.mCount;

    if(mLineState == kLineStateComplete)
        mLineState = kLineStatePartial;

    Validate();
}

///////////////////////////////////////////////////////////////////////////////
// AddObject
//
void Typesetter::AddObject(void* pObject, GlyphMetrics& glyphMetrics, bool bBindPrev, bool bBindNext)
{
    Validate();
    EA_ASSERT(mpCurrentTextStyle && (glyphMetrics.mfSizeX < 100000) && (glyphMetrics.mfSizeY < 100000) && (glyphMetrics.mfHBearingY < 100000));

    // Add the object to the item list.
    mSchedule.push_back();
    Item& item = mSchedule.back();

    item.mType   = kItemTypeObject;
    item.mIndex  = mScheduleEnd.mnCharBase;
    item.mCount  = 1 + (bBindPrev ? 1 : 0) + (bBindNext ? 1 : 0);
    item.mpStyle = mpCurrentTextStyle;

    item.mObject.mpObjectPtr   = pObject;
    item.mObject.mGlyphMetrics = glyphMetrics;
    item.mObject.mbBindPrev    = bBindPrev;
    item.mObject.mbBindNext    = bBindNext;

    // Set the end location.
    mScheduleEnd.mnScheduleIndex += 1;
    mScheduleEnd.mnCharBase      += item.mCount;

    if(mLineState == kLineStateComplete)
        mLineState = kLineStatePartial;

    Validate();
}

///////////////////////////////////////////////////////////////////////////////
// AddLineBreak
//
void Typesetter::AddLineBreak()
{
    Validate();
    EA_ASSERT(mpCurrentTextStyle);

    // Add the line break to the item list.
    mSchedule.push_back();
    Item& item = mSchedule.back();

    item.mType   = kItemTypeLineBreak;
    item.mIndex  = mScheduleEnd.mnCharBase;
    item.mCount  = 1;
    item.mpStyle = mpCurrentTextStyle;

    // Set the end location. Line breaks have a size of 0.
    mScheduleEnd.mnScheduleIndex += 1;
    mScheduleEnd.mnCharBase      += 1;

    if(mLineState == kLineStateComplete)
        mLineState = kLineStatePartial;

    Validate();
}

///////////////////////////////////////////////////////////////////////////////
// AddParagraphBreak
//
void Typesetter::AddParagraphBreak()
{
    Validate();
    EA_ASSERT(mpCurrentTextStyle);

    // Add the style change callback to the end of the item list.
    mSchedule.push_back();
    Item& item = mSchedule.back();

    item.mType   = kItemTypeParagraphBreak;
    item.mIndex  = mScheduleEnd.mnCharBase;
    item.mCount  = 1;
    item.mpStyle = mpCurrentTextStyle;

    // Set the end location. Paragraph breaks have a size of 0.
    mScheduleEnd.mnScheduleIndex += 1;
    mScheduleEnd.mnCharBase      += item.mCount;

    if(mLineState == kLineStateComplete)
        mLineState = kLineStatePartial;

    Validate();
}

///////////////////////////////////////////////////////////////////////////////
// AddStyleChange
//
void Typesetter::AddStyleChange(const TextStyle* pStyle)
{
    mpCurrentTextStyle = AddTextStyle(pStyle);
}

///////////////////////////////////////////////////////////////////////////////
// EndCharIndex
//
index_t Typesetter::GetEndCharIndex() const
{
    return mScheduleEnd.mnCharBase;
}

///////////////////////////////////////////////////////////////////////////////
// FinalizeLine
//
void Typesetter::FinalizeLine()
{
    ////////////////////////////////
    // Cement the line definition //
    ////////////////////////////////

    Validate();

    if((mLineState == kLineStatePartial) && !IsScheduleEmpty()) // If we are not done processing and there is anything left to process...
    {
        // Trigger processing of remaining items.
        // ProcessLine will either set mLineState to kLineStateFull or it will 
        // have exhausted all characters that we have to lay out.
        ProcessLine();

        // If this assertion fails, contact Paul Pedriana, as it can in 
        // fact fail as of this writing in the pathological case of a 
        // layout box being able to hold a very large number of characters.
        EA_ASSERT((mLineState == kLineStateFull) || IsScheduleEmpty());

        // We'll set mLineState to kLineStateFull below.
    }

    // We leave most of the LineMetrics as they are. The last value for these as 
    // of that last ProcessLine should be accurate, even if the line wasn't full.
    //     - mnLineLength           : Already set
    //     - mnVisibleLineLength    : Need to calculate
    //     - mfSpace                : Already set
    //     - mfVisibleSpace         : Need to calculate
    //     - mfBaseline             : Already set
    //     - mfDescent              : Already set

    // Calculate the amount of visible space the line uses. This means ignoring trailing space.
    mLineLayout.CalculateVisibleSpace();

    // We chop off the analysis info that refers to chars past the end of this line.
    // We cannot preserve this analysis info because it can change upon re-analysis 
    // due to characters later in the text that affect previous text.
    const eastl_size_t lineLength = mLineLayout.mLineMetrics.mnLineLength;

    if(mLineLayout.mCharArray.size() != lineLength) // If we don't appear to already be of the correct size..
    {
        // Calculate iGlyphEnd before doing the char array resize below. 
        // Otherwise the GetGlyphIndexFromCharIndex would yield incorrect 
        // values, because it's dependent on those sizes.
        const eastl_size_t iGlyphEnd = mLineLayout.GetGlyphIndexFromCharIndex(mLineLayout.mLineMetrics.mnLineLength);

        // Chop off glyph info that refers to glyphs past the end of this line.
        mLineLayout.mGlyphArray.resize(iGlyphEnd);
        mLineLayout.mGlyphInfoArray.resize(iGlyphEnd);
        mLineLayout.mGlyphLayoutInfoArray.resize(iGlyphEnd);
        mLineLayout.mCharIndexArray.resize(iGlyphEnd);

        mLineLayout.mCharArray.resize(lineLength);
        mLineLayout.mAnalysisInfoArray.resize(lineLength);
        mLineLayout.mGlyphIndexArray.resize(lineLength);

        // Chop off mBidiRunInfoArray at hte end fo the line.
        for(eastl_size_t r = 0, rEnd = mBidiRunInfoArray.size(); r < rEnd; ++r)
        {
            RunInfo& runInfo = mBidiRunInfoArray[r];

            if(runInfo.mnCharEnd >= lineLength)
            {
                runInfo.mnCharEnd = lineLength;
                mBidiRunInfoArray.resize(r + 1);
                break;
            }
        }
    }

    mLineLayout.mLineCount = 1;

    // Set mLineEnd to be at mLineBegin + mnLineLength.
    const index_t charIndex = mLineBegin.GetCharIndex(); // charIndex is paragraph-relative.
    GetScheduleLocationFromCharIndex(charIndex + mLineLayout.mLineMetrics.mnLineLength, mLineEnd, false);
    mAnalysisEnd = mLineEnd;

    // Set our mnLastLineEndIndex
    mnLastLineEndIndex += mLineLayout.mLineMetrics.mnLineLength; 

    Validate();

    ///////////////////////
    // Final processing  //
    ///////////////////////

    // The code from here on could be broken out into a separate function, and doing so would
    // allow the user to more easily intervene in the layout process.

    // Here is where we would do ellipsis substitution. 
    // The line breaking algorithm would have set the last line to overflow the layout space,
    // and here we need to remove all glyphs off the back such that ellipsis (0x2026) can fit.
    if(mbEllipsize && (mLineLayout.mLineMetrics.mfSpace > mfLayoutSpace))
        SubstituteEllipsis();

    // Unicode Annex #9 (Bidi), section 3.4 L1 specifies that whitespace at the end of a line
    // or paragraph gets converted to the base paragraph embedding level, if it isn't 
    // so already.
    AdjustWhitespaceEmbedding();

    // Here we move the line to be at the user-specified coordinate origin and 
    // be of the user-specified alignment or justification.
    AdjustPositioning();

    // We implement Unicode Annex #9 (Bidi), section 3.4 L2, which describes how
    // bidirectional text must be re-ordered. 
    OrderGlyphs();

    // This function by its nature always sets the line state to full.
    mLineState = kLineStateFull;

    Validate();
}

///////////////////////////////////////////////////////////////////////////////
// EllipsizeLine
//
void Typesetter::EllipsizeLine(bool bEnable)
{
    mbEllipsize = bEnable;
}

///////////////////////////////////////////////////////////////////////////////
// GetLineLayout
//
LineLayout& Typesetter::GetLineLayout()
{
    return mLineLayout;
}

///////////////////////////////////////////////////////////////////////////////
// UpdateAnalysis
//
void Typesetter::UpdateAnalysis()
{
    const eastl_size_t charArraySizeOriginal = mLineLayout.mCharArray.size();
    eastl_size_t       analysisInfoArraySize;

    // We append additional characters to mLineLayout.mCharArray and mLineLayout.mAnalysisInfoArray.
    while(((analysisInfoArraySize = mLineLayout.mAnalysisInfoArray.size()) < kMaxAnalysisSize) && // While analysis size < max analysis size and
          (mAnalysisEnd.mnScheduleIndex < mScheduleEnd.mnScheduleIndex))                          // while there are any items left to analyze...
    {
        EA_ASSERT(mAnalysisEnd.mnScheduleIndex < mSchedule.size());

        Item& item = mSchedule[mAnalysisEnd.mnScheduleIndex];
        bool  bItemComplete = true;

        switch (item.mType)
        {
            case kItemTypeLineBreak:
            case kItemTypeParagraphBreak:
            {
                // Append 0x2028 (kCharLSEP) or 0x2029 (kCharPSEP) to the analysis text.
                // There is no need to append anything else to the analysis text, as line breaks always terminate lines.
                const Char c = ((item.mType == kItemTypeLineBreak) ? kCharLSEP : kCharPSEP);

                AddChar(c, item.mpStyle, false);
                break;
            }

            case kItemTypeObject:
            {
                // Possibly append ZWNBSP to the analysis text.
                // Append 0xFFFC (kCharOBJ) to the analysis text.
                // Possibly append ZWNBSP to the analysis text.

                if(item.mObject.mbBindPrev)
                    AddChar(kCharZWNBSP, item.mpStyle, false);

                AddChar(kCharOBJ, item.mpStyle, false); // Specially use 'false' here.

                // We have the following to still deal with. The shaping engine will need to 
                // know what the GlyphMetrics are for the object and the user will want to know
                // what the given object pointer is for the object.
                // One way to deal with this is to make a vector of mpObjectPtr/mGlyphMetrics
                // and have some extra bits/bytes in the AnalysisInfo for the character which 
                // refer to the mpObjectPtr/mGlyphMetrics. Or we can store a pointer to this 
                // schedule item in the AnalysisInfo.
                //     void*        mpObjectPtr;
                //     GlyphMetrics mGlyphMetrics;

                if(item.mObject.mbBindNext)
                    AddChar(kCharZWNBSP, item.mpStyle, false);

                break;
            }

            case kItemTypeText:
            {
                // Append some or all of the text to the analysis text.
                // Append only some of it if the text is overly long.
                EA_ASSERT(mAnalysisEnd.mnCharOffset <= item.mCount);
                EA_ASSERT(analysisInfoArraySize < kMaxAnalysisSize);

                const index_t nMaxCount = (kMaxAnalysisSize - analysisInfoArraySize);
                const Char*   pCurrent  = item.mText.mpCharData + mAnalysisEnd.mnCharOffset;
                const Char*   pEnd      = item.mText.mpCharData + item.mCount;      // Also: pEnd is equal to (pCurrent + nCount)
                const index_t nCount    = (item.mCount - mAnalysisEnd.mnCharOffset);

                EA_ASSERT(pCurrent <= pEnd);

                if(nCount > nMaxCount) // If this string is long and causes mLineLayout.mAnalysisInfoArray to go over kMaxAnalysisSize...
                {
                    // We have a problem here. We probably want to set pEnd to be 
                    // on a character cluster boundary, lest we leave trailing text
                    // that is an invalid cluster. We can use CharacterBreakIterator
                    // to walk the text on cluster boundaries. Let's try that.

                    const TextRun tr(pCurrent, (uint32_t)nCount);
                    CharacterBreakIterator cbi(&tr, 1);
                    uint32_t b = 0;

                    while(b < nMaxCount)
                        b = cbi.GetNextCharBreak();

                    pEnd = pCurrent + b;
                    EA_ASSERT((pCurrent <= pEnd) && (pEnd <= (item.mText.mpCharData + item.mCount)));
                }

                // OK, currently we apply all the text in this segment, even if it goes over kMaxAnalysisSize. 
                while(pCurrent < pEnd)
                {
                    AddChar(*pCurrent, item.mpStyle, true);

                    ++mAnalysisEnd.mnCharOffset;
                    ++pCurrent;
                }

                if(mAnalysisEnd.mnCharOffset != item.mCount) // If we still have text to process in this Item...
                    bItemComplete = false;

                break;
            } // switch
        } // while

        if(bItemComplete)
        {
            mAnalysisEnd.mnScheduleIndex++;
            mAnalysisEnd.mnCharBase   += mAnalysisEnd.mnCharOffset;
            mAnalysisEnd.mnCharOffset = 0;
        }
    }

    const eastl_size_t charArraySize = mLineLayout.mCharArray.size();
    if(charArraySize > charArraySizeOriginal) // If anything was added above...
    {
        // We apply Unicode Standard Annex #9 (a.k.a. TR9) Bidi algorithm.
        // If EATEXT_BIDI_SUPPORTED is disabled, then Bidi sets the analysis to LTR values.
        Bidi(mLayoutSettings.mDirection, &mLineLayout.mCharArray[0], &mLineLayout.mAnalysisInfoArray[0], charArraySize);
    }
}

///////////////////////////////////////////////////////////////////////////////
// AddChar
//
void Typesetter::AddChar(Char c, const TextStyle * pStyle, bool bTestForInvalidChars)
{

    // What we do here is add the Char to mCharArray and add a corresponding
    // entry to mAnalysisInfoArray. We fill out some of the mAnalysisInfoArray
    // data, but not all of it.

    EA_ASSERT(mLineLayout.mCharArray.size() == mLineLayout.mAnalysisInfoArray.size());

    // We reserve kCharObj for laying out of inline objects. If the incoming 
    // Unicode text happens to have one of these chars, then we don't want it
    // to be used, as it would be confused with our reserved usage of such chars.
    if(bTestForInvalidChars && (c == kCharOBJ))
        c = kCharREPL;

    const eastl_size_t initialSize = mLineLayout.mCharArray.size();

    mLineLayout.mCharArray.push_back(c);
    mLineLayout.mAnalysisInfoArray.push_back();

    AnalysisInfo& ai      = mLineLayout.mAnalysisInfoArray.back();
    AnalysisInfo* pAIPrev = (initialSize ? &mLineLayout.mAnalysisInfoArray[initialSize - 1] : NULL);

    EA_ASSERT(pStyle);
    ai.mpTextStyle = pStyle;

    // GetScriptFromChar returns the script associated with the Unicode character.
    // However, it returns kScriptCommon for characters that aren't associated 
    // with any script, such as symbol characters like '#' and '8'. The question
    // is: Do we do something about kScriptCommon values here or do we postpone
    // their consideration until the shaping phase?
    ai.mScript = GetScriptFromChar(c);

    // We check for any scripts that trigger non-general shaping. Doing so allows
    // us to do quicker processing by eliminating character processing pathways
    // that would have no effect due to all text being general. We include all 
    // scripts that we might conceivably support in the future, because if we 
    // didn't then when those were added then the new script programmer wouldn't
    // necessarily know to come edit this section.
    switch(ai.mScript)
    {
        case kScriptArabic:
        case kScriptBengali:
        case kScriptBopomofo:
        case kScriptDevanagari:
        case kScriptHangul:
        case kScriptHebrew:
        case kScriptLao:
        case kScriptThai:
            mbNonGeneralScriptPresent = true;
            break;

        // The following are known to work with the general shaper.
        // case kScriptCyrillic:
        // case kScriptGreek:
        // case kScriptHan:
        // case kScriptHiragana:
        // case kScriptKatakana:
        default:
            break;
    }

    if(pAIPrev)
    {
        ai.mbJoinBefore      = IsCharJoinControl(mLineLayout.mCharArray[initialSize - 1]) ? 1 : 0;
        pAIPrev->mbJoinAfter = IsCharJoinControl(c); 
    }
    else
        ai.mbJoinBefore = 0;

    ai.mbJoinAfter = 0; // We can't answer this until the next character.

    // UpdateAnalysis will update the rest of the AnalysisInfo.

}

///////////////////////////////////////////////////////////////////////////////
// UpdateFontSelection
//
void Typesetter::UpdateFontSelection(eastl_size_t iCharBegin, eastl_size_t iCharEnd)
{
    EA_ASSERT(iCharEnd > iCharBegin);

    if(mLayoutSettings.mbDynamicFontSelection)
    {
        if(!mpFontServer)
            mpFontServer = GetFontServer(true);
        EA_ASSERT(mpFontServer);

        if(mLayoutSettings.mTextStyleDefault.mPasswordMode == kPMPassword) // If the text is password text...
        {
            // Get a Font for password text. Password text ideally consists 
            // of Unicode 0x25CF (9679), but if that isn't present then we 
            // can fall back to using '*'. For now we just get the first 
            // font we can find for the given script and default TextStyle.

            Font* const pFont = mpFontServer->GetFont(mTextStyleArray[0], NULL, 0, mPasswordChar, kScriptUnknown, true);
            GlyphId     glyphId;

            if(!pFont->GetGlyphIds(&mPasswordChar, 1, &glyphId, false))
                mPasswordChar = '*'; // We make the assumption here that pFont at least has a '*' char. But really you want to just make sure a true password bullet char is in your font set.

            for(eastl_size_t i = iCharBegin; i < iCharEnd; i++)
                mLineLayout.mAnalysisInfoArray[i].mpFont = pFont;

            pFont->Release();
        }
        else
        {
            Font*            pSavedFont        = NULL;
            Font*            pCurrentFont      = NULL;
            const TextStyle* pCurrentTextStyle = NULL;

            for(eastl_size_t i = iCharBegin; i < iCharEnd; i++)
            {
                const Char   c      = mLineLayout.mCharArray[i];
                const Script script = mLineLayout.mAnalysisInfoArray[i].mScript;

                if(pCurrentTextStyle == mLineLayout.mAnalysisInfoArray[i].mpTextStyle)  // If using the same style as the last char...
                {
                    if(pCurrentFont) // In practice this should always be so due to the logic here, but we check anyway.
                    {
                        if(!pCurrentFont->IsCharSupported(c, script)) // If the font doesn't support this char, do a new lookup.
                        {
                            pSavedFont   = pCurrentFont; // Save the current font so that we can use a different font just for this char.
                            pCurrentFont = mpFontServer->GetFont(pCurrentTextStyle, NULL, 0, c, script, true);
                            pCurrentFont->Release();

                            // We are losing our refcount on this font here due to the Release and if 
                            // the user removes the font from the server then our reference will be stale. 
                            // An alternative would be to store the font in a member mFontSelection. 
                            // But that would add yet more overhead to layout font maintenance.
                        }
                    }
                }
                else // Else the style has changed.
                {
                    pCurrentTextStyle = mLineLayout.mAnalysisInfoArray[i].mpTextStyle;

                    pCurrentFont = mpFontServer->GetFont(pCurrentTextStyle, NULL, 0, c, script, true);
                    pCurrentFont->Release();
                }
 
                EA_ASSERT(pCurrentFont != NULL);
                mLineLayout.mAnalysisInfoArray[i].mpFont = pCurrentFont;

                if(pSavedFont)
                {
                    pCurrentFont = pSavedFont;
                    pSavedFont = NULL;
                }
            }
        }
    }
    else // Else the user has specifically chosen the font set for us to use.
    {
        EA_ASSERT(!mLayoutSettings.mFontSelection.empty());

        if(!mLayoutSettings.mFontSelection.empty())
        {
            // We need to go through the user-supplied Fonts and find which ones
            // are best for each character. This is a significant issue because the
            // text may have characters that aren't supported by any given font.

            for(eastl_size_t i = iCharBegin; i < iCharEnd; i++)
            {
                const Char c = mLineLayout.mCharArray[i];

                if((c < 0x0080) || (mLayoutSettings.mFontSelection.size() == 1)) // We assume all fonts support ASCII/English (c <= 0x0080).
                    mLineLayout.mAnalysisInfoArray[i].mpFont = *mLayoutSettings.mFontSelection.begin();
                else
                {
                    FontSelection::iterator it, itEnd;

                    for(it = mLayoutSettings.mFontSelection.begin(), itEnd = mLayoutSettings.mFontSelection.end(); it != itEnd; ++it)
                    {
                        Font* const pFont = *it;

                        if(pFont->IsCharSupported(c, mLineLayout.mAnalysisInfoArray[i].mScript))
                            break;
                    }

                    if(it != itEnd)
                        mLineLayout.mAnalysisInfoArray[i].mpFont = *it;
                    else
                        mLineLayout.mAnalysisInfoArray[i].mpFont = *mLayoutSettings.mFontSelection.begin();
                }
            }
        }
    }
}

///////////////////////////////////////////////////////////////////////////////
// ShapeText
//
void Typesetter::ShapeText()
{
    // We shape all the text that's currently in mCharArray / mAnalysisInfoArray.
    // We do this by shaping contiguous segments of the text that are of the
    // same script.

    // To consider: The following implementation is index-based, whereas we can 
    // make it a little more efficient if it was iterator-based, though it 
    // would be harder to read.

    if(!mLineLayout.mCharArray.empty()) // If there is anything to shape...
    {
        // Clear the glyph portion of the line layout.
        mLineLayout.NewGlyphs();

        // Update the font selections.
        eastl_size_t     nIndexCurrentStyleRun = 0;
        const TextStyle* pTextStyleCurrent     = mLineLayout.mAnalysisInfoArray[0].mpTextStyle;

        for(eastl_size_t i = 0, iEnd = mLineLayout.mCharArray.size(); i < iEnd; ++i)  // The code below relies on (i < iEnd) as opposed to (i != iEnd)
        {
            const TextStyle* const pTextStyle = mLineLayout.mAnalysisInfoArray[i].mpTextStyle;
            const bool             bTextEnd   = ((i + 1) == iEnd);

            if(bTextEnd)
                i++;

            EA_ASSERT(pTextStyle);
            if((pTextStyleCurrent != pTextStyle) || bTextEnd)
            {
                UpdateFontSelection(nIndexCurrentStyleRun, i);

                nIndexCurrentStyleRun = i;
                pTextStyleCurrent     = pTextStyle;
            }
        }

        EA_ASSERT(pTextStyleCurrent);

        if(!mbNonGeneralScriptPresent) // Shortcut: If all text is Latin or one of the other generally shaped scripts...
        {
            const eastl_size_t size = mLineLayout.mCharArray.size();

            // Question: Should we use kScriptLatin here or should we use mLayoutSettings.mScript?
            mBidiRunInfoArray.push_back(RunInfo(kScriptLatin, 0, 0, size));
            ShapeText(kScriptLatin, 0, size);
        }
        else
        {
            mBidiRunInfoArray.push_back();

            // Shape the text, run by run.
            eastl_size_t nIndexCurrentRun  = 0;
            Script       scriptCurrentRun  = mLineLayout.mAnalysisInfoArray[0].mScript;
            int          levelCurrentRun   = mLineLayout.mAnalysisInfoArray[0].mnBidiLevel;
            RunInfo*     pRunInfo          = &mBidiRunInfoArray[0];

            for(eastl_size_t i = 0, iEnd = mLineLayout.mCharArray.size(); i <= iEnd; ++i) // Note that we do the unusual thing of comparing (i <= iEnd) instead of (i < iEnd).
            {
                // kScriptCommon refers to characters (e.g. ' ' char) that don't belong to
                // any particular script, or put another way, they can be used with any script.

                const Script script            = (i < iEnd) ? mLineLayout.mAnalysisInfoArray[i].mScript     : kScriptUnknown;
                const int    bidiLevel         = (i < iEnd) ? mLineLayout.mAnalysisInfoArray[i].mnBidiLevel : -1;
                const bool   bScriptChanged    = (script != scriptCurrentRun) && (script != kScriptInherited);
                const bool   bBidiLevelChanged = (bidiLevel != levelCurrentRun);
                const bool   bChangeOccurred   = (i == iEnd) || bScriptChanged || bBidiLevelChanged;

                if(EASTL_UNLIKELY(bChangeOccurred)) // If we are at the final element, have a change in script, or have a change in bidi direction...
                {
                    pRunInfo->mScript     = scriptCurrentRun;
                    pRunInfo->mnBidiLevel = levelCurrentRun;
                    pRunInfo->mnCharEnd   = i; // mnCharBegin will be set already and we don't want to set it here. It is not necessarily equal to nIndexCurrentRun.

                    EA_ASSERT(i > nIndexCurrentRun); // Assert that there is something to shape. The math above should guarantee this.
                    ShapeText(scriptCurrentRun, nIndexCurrentRun, i);

                    scriptCurrentRun = script;
                    levelCurrentRun  = bidiLevel;
                    nIndexCurrentRun = i;

                    if(bBidiLevelChanged && (i != iEnd)) // If we are about to begin a new bidi level...
                    {
                        mBidiRunInfoArray.push_back(RunInfo(scriptCurrentRun, levelCurrentRun, nIndexCurrentRun, nIndexCurrentRun));
                        pRunInfo = &mBidiRunInfoArray.back();
                    }

                    EA_ASSERT(mLineLayout.mGlyphIndexArray.size() == i);
                }
            }
        }

        EA_ASSERT(mLineLayout.mGlyphIndexArray.size() == mLineLayout.mCharArray.size());
    }

    EA_ASSERT(mBidiRunInfoArray.empty() == mLineLayout.mCharArray.empty());
}

///////////////////////////////////////////////////////////////////////////////
// ShapeText
//
void Typesetter::ShapeText(Script script, eastl_size_t iBegin, eastl_size_t iCharEnd)
{

    switch (script)
    {
        case kScriptArabic:
            ShapeArabic(iBegin, iCharEnd);
            break;

        case kScriptDevanagari: // Hindi
        case kScriptBengali:
        case kScriptGujarati:
        case kScriptGurmukhi:
        case kScriptMalayalam:
        case kScriptKannada:
        case kScriptOriya:
        case kScriptTamil:
        case kScriptSinhala:
        case kScriptTibetan:
        case kScriptTelugu:
        case kScriptLimbu:
            ShapeIndic(iBegin, iCharEnd);
            break;

        case kScriptHangul:
            ShapeHangul(iBegin, iCharEnd);
            break;

        case kScriptHebrew:
            ShapeHebrew(iBegin, iCharEnd);
            break;

        case kScriptThai:
            ShapeThai(iBegin, iCharEnd);
            break;

        // The following scripts should be supported by ShapeGeneral to a usable 
        // degree. Some of these scripts are useless for the kind of software we
        // write, but it's useful to document that the general shaper can handle them.
        //    Armenian Bopomofo Cherokee Coptic Cyrillic Deseret Ethiopic Georgian 
        //    Gothic Greek Han Hiragana Katakana Latin Ogham OldItalic Runic Yi Braille
        //    Cypriot Limbu Osmanya Shavian LinearB Ugaritic

        default:
            ShapeGeneral(iBegin, iCharEnd);
            break;
    }

}

///////////////////////////////////////////////////////////////////////////////
// GetGlyphsForChar
//
// This is a basic function that converts chars to glyphs without respect to 
// shaping or script-specific knowledge. It can nevertheless be used by 
// shaping engines to convert characters to glyphs.
// Increments the glyphIdCount parameter by the number of generated glyphs,
// which will be equal to the 'count' input value.
// Returns the number of Chars eaten.
//
eastl_size_t Typesetter::GetGlyphsForChar(const Char* pChar, eastl_size_t count, 
                                          const AnalysisInfo* pAnalysisInfo, GlyphId* pGlyphIdArray, eastl_size_t& glyphIdCount,
                                          const Char* pFallbackOptions, eastl_size_t fallbackOptionCount)
{
    (void)count; // Prevent compiler warnings.
    EA_ASSERT(count > 0);

    if(EA_LIKELY(*pChar != kCharOBJ))
    {        
        uint32_t glyphCount = pAnalysisInfo->mpFont->GetGlyphIds(pChar, 1, pGlyphIdArray, fallbackOptionCount == 0);

        for(eastl_size_t i = 0; !glyphCount && (i < fallbackOptionCount); ++i)
            glyphCount = pAnalysisInfo->mpFont->GetGlyphIds(pFallbackOptions + i, 1, pGlyphIdArray, (i + 1) < fallbackOptionCount); // For the last try, set the last argument to true (always return valid glyph).
    }
    else
        pGlyphIdArray[0] = kGlyphIdInvalid;

    // As it stands now, we only get one glyph per Char.
    glyphIdCount++;

    return 1;
}

///////////////////////////////////////////////////////////////////////////////
// SetGlyphLayoutInfo
//
void Typesetter::SetGlyphLayoutInfo(GlyphLayoutInfo& glyphLayoutInfo, float fPenX, const GlyphMetrics& glyphMetrics)
{
    const float fYScale = mLayoutSettings.mfYScale;
    const float fHBearingX = glyphMetrics.mfHBearingX;
    glyphLayoutInfo.mfPenX    = fPenX;
    glyphLayoutInfo.mfPenY    = 0;
    glyphLayoutInfo.mfX1      = fPenX + fHBearingX;
    glyphLayoutInfo.mfY1      = glyphMetrics.mfHBearingY * -fYScale;
    glyphLayoutInfo.mfX2      = fPenX + (fHBearingX + glyphMetrics.mfSizeX);
    glyphLayoutInfo.mfY2      = (glyphMetrics.mfSizeY - glyphMetrics.mfHBearingY) * fYScale;
    glyphLayoutInfo.mfAdvance = glyphMetrics.mfHAdvanceX;
}

#if (EATEXT_LIGATURE_SUPPORT >= 1) // If we have basic ligature support...

    namespace
    {
        struct LigatureMapEntry
        {
            Char mChars[4];
            Char mChar;
        };

        const LigatureMapEntry lmeArray[9] =
        { 
            { EA_CHAR16("ffl"), 0xFB04 }, // Note that we place ffl before ff, so as to catch it first.
            { EA_CHAR16("ffi"), 0xFB03 }, 
            { EA_CHAR16("fl"),  0xFB02 }, 
            { EA_CHAR16("fi"),  0xFB01 }, 
            { EA_CHAR16("ff"),  0xFB00 }, 
            { EA_CHAR16("oe"),  0x0153 }, 
            { EA_CHAR16("OE"),  0x0152 }, 
            { EA_CHAR16("ij"),  0x0133 }, 
            { EA_CHAR16("IJ"),  0x0132 },
        };

        eastl_size_t LigatureMatch(const Char* pLigature, const Char* pSource, const Char* pSourceEnd)
        {
            // We could also use the EASTL 'identical' algorithm here, though what we do here
            // is a little more staightforward for the case that pLigature is 0-terminated.
            eastl_size_t i = 0;

            while((pSource < pSourceEnd) && (*pSource == *pLigature))
            {
                ++pSource;
                ++pLigature;
                ++i;
            }    

            return *pLigature ? 0 : i;
        }

    } // namespace

#endif

///////////////////////////////////////////////////////////////////////////////
// GetUnicodeLigatureGlyph
//
eastl_size_t Typesetter::GetUnicodeLigatureGlyph(const Char* pChar, eastl_size_t count, Font* pFont, GlyphId& glyphId)
{
    // We don't implement EATEXT_LIGATURE_SUPPORT >= 2) here because that level
    // of ligature support is at the glyph substitution level as opposed to the
    // Unicode character substitution level.

    #if (EATEXT_LIGATURE_SUPPORT >= 1) // If we have basic ligature support...
        const size_t kTableCount = sizeof(lmeArray) / sizeof(lmeArray[0]);

        for(size_t i = 0; i < kTableCount; i++)
        {
            EA_ASSERT(Strlen8(lmeArray[i].mChars) <= kMaxLigatureLength);

            const eastl_size_t charCount = LigatureMatch(lmeArray[i].mChars, pChar, pChar + count);

            if(charCount) // If we have a match...
            {
                const Char cLigature = lmeArray[i].mChar;

                if(pFont->GetGlyphIds(&cLigature, 1, &glyphId, true))
                    return charCount;
            }
        }
    #else
        (void)count; // Prevent compiler warnings.
    #endif

    pFont->GetGlyphIds(pChar, 1, &glyphId, true);
    return 1;
}

///////////////////////////////////////////////////////////////////////////////
// GetObjectMetrics
//
void Typesetter::GetObjectMetrics(index_t iGlyph, GlyphMetrics& glyphMetrics)
{
    const index_t     iChar = mLineLayout.GetCharIndexFromGlyphIndex(iGlyph); // iChar is line-relative.
    const Item* const pItem = GetScheduleItemFromCharIndex(iChar, true);

    EA_ASSERT(pItem && (pItem->mType == kItemTypeObject));
    glyphMetrics = pItem->mObject.mGlyphMetrics;
}

///////////////////////////////////////////////////////////////////////////////
// UpdateLineState
//
void Typesetter::UpdateLineState()
{
    // This function attempts to measure the currently shaped text against
    // the current layout space. If the text is more than enough to fill
    // the space, the line state is set to kLineStateFull. Otherwise it is
    // left as kStatePartial and the user needs to add more text in order
    // to achieve kLineStateFull.

    index_t       nCurrentBreakIndex(0);
    const index_t nTextLength(mLineLayout.mCharArray.size());

    if(nCurrentBreakIndex < nTextLength)
    {
        const int         kBreakFlags(kLineBreakTypePossible | kLineBreakTypeMandatory | kLineBreakTypeHyphen);
        LineBreakType     lineBreakType(kLineBreakTypePossible);
        const TextRun     textRun(mLineLayout.mCharArray.data(), (uint32_t)nTextLength);
        LineBreakIterator lineBreakIterator(&textRun, 1);
        index_t           nNextBreakIndex(0);
        const float       fLayoutWidth(mfLayoutSpace);
        float             fCurrentBreakWidth(0.f);
        float             fNextBreakWidth(0.f);
        TextWrap          textWrap;

        if(mbEllipsize)
            textWrap = kTWNone;
        else if(mLayoutSettings.mTextStyleDefault.mTextWrap == kTWWrap) // In practice kTWWrap seems to result in potential hangs with certain input. 
            textWrap = kTWEmergency;                                    // It's not really this function's fault that the hangs occur, but it's easiest
        else                                                            // if this function just disables kTWWrap anyway.
            textWrap = mLayoutSettings.mTextStyleDefault.mTextWrap;

        if(mLayoutSettings.mTextStyleDefault.mHAlignment == kHAJustify) // The Unicode Standard Annex #14, section 3.1, states: "Korean makes use of both styles of line break."
            lineBreakIterator.SetUseWesternBreaksWithKorean(false);     //    "When Korean text is justified, the second style is commonly used, even for interspersed Latin letters. But when ragged margins are used, the Western style (relying on spaces) is commonly used instead, even for ideographs."

        while(nCurrentBreakIndex < nTextLength) // While we still have more text to examine...
        {
            nNextBreakIndex = (index_t)lineBreakIterator.GetNextLineBreak(kBreakFlags);
            fNextBreakWidth = GetTextWidth(nNextBreakIndex);
            lineBreakType   = lineBreakIterator.GetLineBreakType();

            if((fNextBreakWidth > fLayoutWidth) && (textWrap != kTWNone)) // If this last break goes over the alotted space...
            {
                if(textWrap == kTWHard) // If we are to allow words to overhang over the right side of the margin...
                {
                    mLineLayout.mLineMetrics.mnLineLength = nNextBreakIndex;
                    mLineLayout.mLineMetrics.mfSpace      = fNextBreakWidth;
                }
                else if((textWrap == kTWSoft) || ((textWrap == kTWEmergency) && (nCurrentBreakIndex == 0))) // If we are to break on grapheme cluster boundaries instead of word boundaries...
                {
                    // Find the last grapheme cluster that fits on the line.
                    // Start with nCurrentBreakIndex / fCurrentBreakWidth and   
                    // add the widths of each cluster until we don't fit.
                    index_t nSavedBreakIndex(nNextBreakIndex);
                    float   fSavedBreakWidth(fNextBreakWidth);

                    CharacterBreakIterator charBreakIterator(&textRun, 1);
                    charBreakIterator.SetPosition((uint32_t)nCurrentBreakIndex);

                    while(nCurrentBreakIndex < nTextLength)
                    {
                        nNextBreakIndex = (index_t)charBreakIterator.GetNextCharBreak();
                        fNextBreakWidth = GetTextWidth(nNextBreakIndex);

                        if(fNextBreakWidth > fLayoutWidth)  // If this break position results in text that's over the edge...
                        {
                            mLineLayout.mLineMetrics.mnLineLength = nSavedBreakIndex;  // Go back to the previous break.
                            mLineLayout.mLineMetrics.mfSpace      = fSavedBreakWidth;
                            break;
                        }

                        nSavedBreakIndex = nNextBreakIndex;
                        fSavedBreakWidth = fNextBreakWidth;
                    }
                }
                else // (textWrap == kTWWrap) || ((textWrap == kTWEmergency) && (nCurrentBreakIndex > 0))
                {
                    if(nCurrentBreakIndex > 0) // If there were any chars that fit...
                    {
                        mLineLayout.mLineMetrics.mnLineLength = nCurrentBreakIndex;
                        mLineLayout.mLineMetrics.mfSpace      = fCurrentBreakWidth;
                    }
                    else // Else we had one long word or fLayoutWidth was very small to start with.
                    {
                        // This is a dangerous situation, as it could result in infinite loops trying to fit text.
                        mLineLayout.mLineMetrics.mnLineLength = 0;
                        mLineLayout.mLineMetrics.mfSpace      = 0;
                        mLineState = kLineStatePartial;
                        return;
                    }
                }

                mLineState = kLineStateFull;
                return;
            }
            else if(nNextBreakIndex == nTextLength)
            {
                EA_ASSERT(lineBreakIterator.AtEnd());
                // Fall through. We'll break out of the loop naturally.
            }
            else if(lineBreakType == kLineBreakTypeMandatory) // If we are at a \n char or equivalent... we always break.
            {
                mLineLayout.mLineMetrics.mnLineLength = nNextBreakIndex;
                mLineLayout.mLineMetrics.mfSpace      = fNextBreakWidth;
                mLineState = kLineStateFull;
                return;
            }

            nCurrentBreakIndex = nNextBreakIndex;
            fCurrentBreakWidth = fNextBreakWidth;
        }

        // At this point, we ran out of text without filling our space.
        // We'll update our layout stats to be what the were as of the end of the text.
        mLineLayout.mLineMetrics.mnLineLength = nCurrentBreakIndex;
        mLineLayout.mLineMetrics.mfSpace      = fCurrentBreakWidth;
        mLineState = kLineStatePartial;
    }

    // Assert that if the line state is full, then line length and line space are sane values.
    EA_ASSERT((mLineState != kLineStateFull) || 
              ((mLineLayout.mLineMetrics.mnLineLength < 100000.f) && 
               (mLineLayout.mLineMetrics.mfSpace      >= 0.f)     &&
               (mLineLayout.mLineMetrics.mfSpace      < 1000000.f)));
}

///////////////////////////////////////////////////////////////////////////////
// AdjustWhitespaceEmbedding
//
// Unicode Annex #9 (Bidi), section 3.4 L1 specifies that whitespace at the 
// end of a line or paragraph gets converted to the base paragraph embedding 
// level, if it isn't so already.
//
void Typesetter::AdjustWhitespaceEmbedding()
{
    #if EATEXT_BIDI_SUPPORTED
        // As of this writing, we don't implement tabs as per section 3.4 L1.
        // We treat tabs just like whitespace and thus only convert trailing
        // tabs along with trailing whitespace. Implementing tabs as per L1
        // would be somewhat painful and not very useful to the large majority
        // of end-users.

        if(!mBidiRunInfoArray.empty())
        {
            RunInfo& runInfo = mBidiRunInfoArray.back();

            EA_COMPILETIME_ASSERT((kDirectionLTR == 0) && (kDirectionRTL == 1)); // These are 0 and 1 by design, we assert they are so just to make sure.

            if((runInfo.mnBidiLevel % 2) != mLayoutSettings.mDirection) // If the last embedding level != the base embedding level...
            {
                // We need to take any trailing whitespace and newlines and 
                // make a new RunInfo for them whereby the embedding level 
                // is the base paragraph level.

                eastl_size_t iEnd = mLineLayout.mCharArray.find_last_not_of(EATEXT_CHAR(" \r\n\t")); // We probably want to check for Unicode newlines as well.

                if(iEnd != (mLineLayout.mCharArray.size() - 1)) // If there are any such trailing chars...
                {
                    // If the entire line is space characters, then it should already be so
                    // that the characters match the base embedding level of the paragraph.
                    // Thus the following ought to always evaluate as false.
                    if(iEnd == eastl::basic_string<Char>::npos) // If the entire line was space characters...
                    {
                        mBidiRunInfoArray.pop_back();
                        iEnd = 0;
                    }
                    else
                        runInfo.mnCharEnd = ++iEnd;

                    const RunInfo runInfoNew(kScriptUnknown, mLayoutSettings.mDirection, iEnd, mLineLayout.mCharArray.size());
                    mBidiRunInfoArray.push_back(runInfoNew);
                }
            }
    }
    #endif
}

///////////////////////////////////////////////////////////////////////////////
// AdjustPositioning
//
void Typesetter::AdjustPositioning()
{
    /////////////
    // Metrics //
    /////////////

    for(eastl_size_t i = 0, iEnd = mLineLayout.mGlyphInfoArray.size(); i < iEnd; ++i)
    {
        GlyphLayoutInfo& gli = mLineLayout.mGlyphLayoutInfoArray[i];
        FontMetrics      fontMetrics;

        GlyphInfo& gi = mLineLayout.mGlyphInfoArray[i];

        if(gi.mbGlyphIsObject == 0) // If this is a regular character...
        {
            // Update the baseline and descent values for the line. 
            // If a line of characters is represented by multiple fonts, we want the 
            // line to know the max descent and max ascent found in these fonts.
            //
            // To consider: We are calling GetFontMetrics here for every character,
            // whereas we really only need to call it once for every newly represented
            // Font on the current line. There thus may be a way to optimize this better.
            gli.mpFont->GetFontMetrics(fontMetrics);

            if(fontMetrics.mfBaseline < -gli.mfY1)
               fontMetrics.mfBaseline = -gli.mfY1;

            if(fontMetrics.mfDescent > -gli.mfY2)
               fontMetrics.mfDescent = -gli.mfY2;
        }
        else
        {
            // Note that for our uses here, baseline is the same thing as the object's ascent, 
            // and for a simple rectangular object, the ascent is the same as the y-bearing.
            fontMetrics.mfBaseline = -gli.mfY1;
            fontMetrics.mfDescent  = -gli.mfY2;
        }

        // To consider: The font baseline and descent could be a fractional value, which it 
        // often is with some fonts. Thus the following mfBaseline and mfDescent could be fractional.
        if(mLineLayout.mLineMetrics.mfBaseline < fontMetrics.mfBaseline)
           mLineLayout.mLineMetrics.mfBaseline = fontMetrics.mfBaseline;

        if(mLineLayout.mLineMetrics.mfDescent > fontMetrics.mfDescent)
           mLineLayout.mLineMetrics.mfDescent = fontMetrics.mfDescent;
    }

    ///////////////
    // Alignment //
    ///////////////

    float fXOffset = mfLayoutPenX;
    float fYOffset = mfLayoutPenY;

    // It turns out that common practice is that when a line is the last line of
    // a paragraph, it isn't justified, but rather is left-aligned. The CSS standard
    // does not describe this; it appears to be a de-facto standard.
    if(mLayoutSettings.mTextStyleDefault.mHAlignment == kHAJustify)
    {
        // We check that the last char of the line is a paragraph separator, though it
        // might be more explicit if we provide some kind of SetLastLine() function
        // for the user.
        if(!mLineLayout.mCharArray.empty())
        {
            const Char c = mLineLayout.mCharArray.back();

            if((c == 0x000A) || // LINE FEED (LF)               kCharLF
               (c == 0x2029) || // PARAGRAPH SEPARATOR (PS)     kCharPSEP
               (c == 0x0085) || // NEXT LINE (NEL)              kCharNEL
               (c == 0x2028))   // LINE SEPARATOR (LS)          kCharLSEP
            {
                mLayoutSettings.mTextStyleDefault.mHAlignment = kHALeft;
            }
        }
    }

    // Question:
    // Do we use mLayoutSettings.mTextStyle.mDirection or mLayoutSettings.mDirection?
    // It seems to me that TextStyle::mDirection should be removed from TextStyle, 
    // as directionality is a paragraph style and not a text style.

    switch (mLayoutSettings.mTextStyleDefault.mHAlignment)
    {
        case kHAInherit:
        case kHALeft:
            if(mLayoutSettings.mDirection == kDirectionRTL)
                fXOffset = fXOffset + mfLayoutSpace - mLineLayout.mLineMetrics.mfSpace;
            // Else we do nothing because in RTL text, left and right are reversed.
            break;

        case kHARight:
            if(mLayoutSettings.mDirection == kDirectionLTR)
                fXOffset = fXOffset + mfLayoutSpace - mLineLayout.mLineMetrics.mfSpace;
            // Else we do nothing because in RTL text, left and right are reversed.
            break;

        case kHACenter:
            fXOffset += floorf((mfLayoutSpace - mLineLayout.mLineMetrics.mfSpace) / 2);
            break;

        case kHAJustify:
            Justify();
            break;
    }

    // To do (?): Deal with vertical alignment. This function (AdjustPositioning) is about 
    // the positioning of a single line. Vertical alignment might be best dealt with here
    // and maybe should be dealt with at a higher level with functions like LayoutParagraph.
    //switch (mLayoutSettings.mTextStyleDefault.mVAlignment)
    //{
    //    // kVATop, kVACenter, kVABottom
    //}
    
    if(mLayoutSettings.mbCellTopPosition) // If we want [0,0] to refer to the top of the line box instead of the baseline...
        fYOffset += floorf((mLineLayout.mLineMetrics.mfBaseline + 0.5f) * mLayoutSettings.mfYScale); // Round it.

    mLineLayout.Offset(fXOffset, fYOffset);
}


///////////////////////////////////////////////////////////////////////////////
// Justify
//
// We implement justification, which is the spreading out of text across the 
// available layout space. 
//
// Justification is discussed briefly in the Unicode Standard 4.0 section 5.13,
// but little information is given about the topic there. A discussion of space
// characters is given in section 6.2 and provides some information. Lastly, 
// section 15.2 discusses some of the space characters in more detail.
//
// * Latin *
// An ideal typesetting system might attempt to shrink the space between
// words instead of increase it if it turns out that such shrinking will allow
// one more word to fit on the line instead of being pushed to the next line.
// If we want to support such functionality, we would need to do it as part
// of the line breaking routine, then the final rearrangement would be done here.
// 
// The set of space characters that are eligible for expansion are: 0020, 00A0,
// 202F, 205F, and 3000. Other space chars such as 2002 ("EN SPACE") are 
// specifically fixed in width. Other space chars such as 200B ("ZERO WIDTH SPACE")
// have no width by design (and are thus also fixed in width). However, Thai
// uses zero width space to indicate breaks and so you can expand 200B if it
// is between Thai chars.
//
// We have mLayoutSettings.mTextStyleDefault.mJustify to tell us what kind of 
// justification to do based on the CSS 3 standard, though it would seem that
// we should be able to do this contextually instead of via a directive.
//
// We should probably not increase inter-character spacing in German, as such 
// spacing indicates emphasis in German and thus could confuse the user.
//
// * Chinese / Japanese *
// Ideagraphic scripts allow adjusting of distance between symbols where there 
// are no space characters between symbols of which to expand. However, Mozilla
// and Internet Explorer don't seem to employ this but instead expand only 
// space characters.
//
// * Thai *
// Normally, Unicode char 0x200B is of zero width and is not expanded.
// However, Thai uses zero width space to indicate breaks and so you can expand 
// 200B if it is between Thai chars.
//
// * Arabic *
// Arabic justification is done by extending glyphs via kashidas, which are 
// horizontal lines between glyphs. Arabic is a cursive script, which means it's 
// what we call "hand writing" as opposed to "printing". So if you want to make 
// your handwriting of a word stretch out as you write it, you make the connectors 
// between your letters longer. That's what kashidas are; they are little horizontal 
// line glyphs that implement this stretching. We can possibly have a variable such
// as mLayoutSettings.mfKashidaToTextRatio to tell us how much to stretch spaces 
// vs. stretching kashidas.
// 
// Note: We don't yet have support for Arabic justification, because as of this 
// writing we don't yet have support for Arabic shaping. 
//
// * Hyphenation *
// Justification via hyphenation is another option, but it doesn't appear that 
// web browsers emply automatic hyphenation. To support justification via 
// hyphenation, we would need to have a hyphenation dictionary so we can know
// where to safely put hyphenations, and we would need to modify the line
// breaking function to try hyphenation. Our LineBreakIterator already recognizes
// hyphenation but doesn't implement it. We likely will not implement automatic
// hyphenation unless it is asked for by somebody. 
//
void Typesetter::Justify()
{
    // To consider: Do something with ScriptProperties::mbCharacterJustify.
    // This may not be useful because we could be dealing with a paragraph
    // of arbitrary mixed scripts.
    //    ScriptProperties scriptProperties;
    //    GetScriptProperties(mLayoutSettings.mScript, &scriptProperties, true);

    // fExtraSpace is how much space we need to add to the line.
    const float fExtraSpace = (mfLayoutSpace - mLineLayout.mLineMetrics.mfVisibleSpace);

    // spaceIndexArray is a list of all characters that are candidates for inter-word spacing extension.
    eastl::fixed_vector<eastl_size_t, 64, true> spaceIndexArray; // To consider: Make this a member variable.

    // The full Unicode 4.0 set of space chars is: 0020, 00A0, 200B (Thai only), 202F, 205F, and 3000.
    // However, we ignore a couple of them because they are rare.
    for(eastl_size_t i = 0, iEnd = mLineLayout.mLineMetrics.mnVisibleLineLength; i < iEnd; i++)
    {
        const Char c = mLineLayout.mCharArray[i];

        if((c == 0x0020) || (c == 0x00A0) || (c == 0x3000)
           #if EATEXT_THAI_SCRIPT_SUPPORTED || EATEXT_LAO_SCRIPT_SUPPORTED
                // The line below checks to see if 200B is preceeded by a Thai char.
            || ((c == 0x200B) && (i > 0) && ((unsigned)mLineLayout.mCharArray[i - 1] - 0x0E00u) < (0x0E80u - 0x0E00u))
           #endif
           )
        {
            spaceIndexArray.push_back(i);
        }
    }

    if(!spaceIndexArray.empty())
    {
        // We go through the line's GlyphLayoutInfo array and expand the 
        // characters that were identified above. This is done by moving 
        // the glyphs after each space char rightward. Note that this works
        // for RTL text because we haven't re-ordered RTL text yet; it is 
        // still LTR.
        const float fPerSpaceIncrease = (fExtraSpace / spaceIndexArray.size());

        for(eastl_size_t i = 0, iEnd = spaceIndexArray.size(); i < iEnd; i++)
        {
            const eastl_size_t charIndex  = spaceIndexArray[i] + 1; // +1 because we want to move glyphs that are after the space.
            const eastl_size_t glyphIndex = mLineLayout.GetGlyphIndexFromCharIndex(charIndex);

            mLineLayout.OffsetSegment(fPerSpaceIncrease, 0, glyphIndex, mLineLayout.mGlyphLayoutInfoArray.size());
        }
    }
}

///////////////////////////////////////////////////////////////////////////////
// ReorderBidiRunInfoArray
//
// The Unicode Standard section 3.4 L2 says:
//    From the highest level found in the text to the lowest odd 
//    level on each line, including intermediate levels not actually 
//    present in the text, reverse any contiguous sequence of 
//    characters that are at that level or higher.
//
// We implement this algorithm, but do it on runs instead of 
// doing it on glyphs of runs. This is faster because we don't spend
// a lot of CPU cycles rearranging glyph positions repeatedly.
// And we can start with the highest level - 1 since we don't 
// need to reverse chars within a run.
//
void Typesetter::ReorderBidiRunInfoArray(RunInfoArray& runInfoArray)
{
    #if EATEXT_BIDI_SUPPORTED
        EA_ASSERT(!mBidiRunInfoArray.empty());

        // If we have just a single LTR run, we don't need to do anything complicated.
        if((mBidiRunInfoArray.size() == 1) && ((mBidiRunInfoArray[0].mnBidiLevel % 2) == 0)) // If there is one run and it is LTR...
            runInfoArray = mBidiRunInfoArray;
        else
        {
            typedef eastl::fixed_vector<eastl_size_t, 16, true> IndexArray;

            IndexArray indexArray; // Indexes into mBidiRunInfoArray.
            int        highestLevel   = INT_MIN;
            int        lowestOddLevel = INT_MAX;

            // Setup
            for(eastl_size_t i = 0, iEnd = mBidiRunInfoArray.size(); i < iEnd; i++)
            {
                const int level = mBidiRunInfoArray[i].mnBidiLevel;

                indexArray.push_back(i);

                if(level > highestLevel)
                    highestLevel = level;

                if((level % 2) && (level < lowestOddLevel))
                    lowestOddLevel = level;
            }

            if(highestLevel == INT_MIN)   // This shouldn't happen, because we wouldn't have bidi unless there
                highestLevel = 0;         // are both directions. That's what the bi in bidi means, of course.
            if(lowestOddLevel == INT_MAX)
                lowestOddLevel = 1;

            // "From the highest level found in the text to the lowest odd level" ...
            for(int e = (highestLevel - 1); e >= lowestOddLevel; e--)
            {
                // "reverse any contiguous sequence of characters that are at that level or higher"
                // Note that the vector iterators here are just pointers to indexes.
                for(IndexArray::iterator it = indexArray.begin(), itEnd = indexArray.end(), itContigEnd; it != itEnd; it = itContigEnd)
                {
                    // Find the first RunInfo that is >= e.
                    while((it != itEnd) && (mBidiRunInfoArray[*it].mnBidiLevel < e))
                        ++it;

                    if(it != itEnd)
                    {
                        itContigEnd = it;

                        // Find the next RunInfo that is < e.
                        while((itContigEnd != itEnd) && (mBidiRunInfoArray[*itContigEnd].mnBidiLevel >= e))
                            ++itContigEnd;

                        eastl::reverse(it, itContigEnd);
                    }
                    else
                        itContigEnd = itEnd;
                }
            }

            // Generate runInfoArray, based on the reordering in indexArray.
            runInfoArray.clear();

            for(eastl_size_t b = 0, bEnd = indexArray.size(); b < bEnd; b++)
            {
                const eastl_size_t index   = indexArray[b];
                const RunInfo&     runInfo = mBidiRunInfoArray[index];

                runInfoArray.push_back(runInfo);
            }
        }
    #else
        runInfoArray = mBidiRunInfoArray;
    #endif
}

///////////////////////////////////////////////////////////////////////////////
// ReverseGlyphs
//
// We want to reorder the clusters within the run so that instead of the run
// being from fRunStartPos to fRunEndPos, it goes from fRunEndPos to fRunStartPos.
// All horizontal glyph position values should simply be mirrored.
// We leave the order of our GlyphLayoutInfo array as it is, we merely adjust the 
// positions of the glyphs. So the result is that mGlyphLayoutInfoArray lists
// glyphs in logical (memory) order, but the glyphs are merely non-contiguously
// drawn on the screen. In some cases, the temporal order of glyph drawing within
// a cluster matters due to the way the font is designed and things look a little
// different when the order is reversed.
//
void Typesetter::ReverseGlyphs(GlyphLayoutInfo* pGLIBegin, GlyphLayoutInfo* pGLIEnd, 
                               float fRunStartPos, float fRunEndPos)
{
    #if EATEXT_BIDI_SUPPORTED
        EA_ASSERT(pGLIBegin < pGLIEnd);

        // fOriginMirror is a point to the right of fRunEndPos that is the same distance
        // to the right of fRunEndPos that the coordinate system origin (i.e. zero) is 
        // to the left of fRunStartPos.
        const float fOriginMirror = (fRunEndPos + fRunStartPos);

        while(pGLIBegin < pGLIEnd)
        {
            const float fPenXNew      = fOriginMirror - pGLIBegin->mfPenX;
            const float fXTranslation = fPenXNew - pGLIBegin->mfPenX - pGLIBegin->mfAdvance;

            pGLIBegin->mfX1      += fXTranslation;
            pGLIBegin->mfX2      += fXTranslation;
            pGLIBegin->mfPenX     = fPenXNew;
            pGLIBegin->mfAdvance  = -pGLIBegin->mfAdvance;

            ++pGLIBegin;
        }
    #else
        (void)pGLIBegin; (void)pGLIEnd; (void)fRunStartPos; (void)fRunEndPos;
    #endif
}

    #if EATEXT_BIDI_SUPPORTED
    #endif

///////////////////////////////////////////////////////////////////////////////
// LayoutLine
//
index_t Typesetter::LayoutLine(const Char* pText, index_t nTextSize, float x, float y, const TextStyle* pTextStyle)
{
    const float kRightBoundary = 100000.f;

    Reset();
    SetLayoutSpace(kRightBoundary, x, y);
    SetDefaultTextStyle(pTextStyle);
    mLayoutSettings.mTextStyleDefault.mHAlignment = kHALeft; // By definition, this function lays out left-aligned text.
    AddTextRun(pText, nTextSize);
    FinalizeLine();

    // Possibly offset the line, based on the resulting font/line metrics.
    // To do: If the Font for the line is fixed, then we'll know the line
    // metrics before doing the layout above and can apply the adjustment
    // before layout instead of afterwards.
    float xOffset = 0.f;

    //if(mLayoutSettings.mbCellTopPosition) // If the user wants their input y position to refer to the top of the text box instead of the baseline...
    //{
    //    //bool bFitPixelGrid = true; // To do: Make this pixel fitting optional. Should it be an argument or a LayoutSettings member?
    //    //if(bFitPixelGrid) 
    //    //   mLineLayout.mLineMetrics.mfBaseline = (float)ceilf(mLineLayout.mLineMetrics.mfBaseline);
    //}

    if(mLayoutSettings.mDirection % 1) // If the base paragraph direction is RTL...
        xOffset = mLineLayout.mLineMetrics.mfSpace - kRightBoundary;

    mLineLayout.Offset(xOffset, 0);

    return mLineLayout.mGlyphArray.size();
}

///////////////////////////////////////////////////////////////////////////////
// GetParagraphSize
//
EA::Text::Point Typesetter::GetParagraphSize(const Char* pText, index_t nTextSize, 
                                             const TextStyle* pTextStyle, float fLayoutWidth)
{
    Point       result(0, 0);
    LineLayout& layout = GetLineLayout();

    Reset();
    SetLayoutSpace((fLayoutWidth > 0) ? fLayoutWidth : 10000, 0, 0);
    SetDefaultTextStyle(pTextStyle);
    AddTextRun(pText, nTextSize);

    while(GetLineState() != Typesetter::kLineStateComplete)
    {
        FinalizeLine(); // This will take care of alignment or justification.
        result.mY += layout.GetLineHeight();
        result.mX = eastl::max_alt(result.mX, layout.mLineMetrics.mfVisibleSpace);
        NextLine(false);
    }

    return result;
}

///////////////////////////////////////////////////////////////////////////////
// Validate
//
// This function is linked away when not used, as would be the case in a release build.
//
bool Typesetter::Validate()
{
    bool bReturnValue = true;

    // Useful during unit testing:
    // EATextTest_CheckMemory_Imp(__FILE__, __LINE__);

    if(!mLineLayout.Validate())
        bReturnValue = false;

    if(mLineState == kLineStateComplete)
    {
        // Verify that if we have any glyphs, then mLineCount is non-zero.
        EA_ASSERT(mLineLayout.mGlyphArray.empty() || (mLineLayout.mLineCount != 0));
        if(!mLineLayout.mGlyphArray.empty() && (mLineLayout.mLineCount == 0))
            bReturnValue = false;
    }

    // The schedule end value should be equal to the schedule size.
    EA_ASSERT(mScheduleEnd.mnScheduleIndex == (uint32_t)mSchedule.size());
    if(mScheduleEnd.mnScheduleIndex != (uint32_t)mSchedule.size())
        bReturnValue = false;

    // The schedule end is not used, so its subindex is not used and should always be zero.
    EA_ASSERT(mScheduleEnd.mnCharOffset == 0);
    if(mScheduleEnd.mnCharOffset != 0)
        bReturnValue = false;

    // To do: Verify that the following have sane values relative to each other:
    //    Schedule         mSchedule;
    //    ScheduleLocation mLineBegin;
    //    ScheduleLocation mLineEnd;
    //    ScheduleLocation mAnalysisEnd;
    //    ScheduleLocation mScheduleEnd;

    return bReturnValue;
}

} // namespace Text

} // namespace EA

///////////////////////////////////////////////////////////////////////////////
// EATextUnicode.cpp
//
// By Paul Pedriana - 2004
//
///////////////////////////////////////////////////////////////////////////////

#include <EAText/EATextUnicode.h>
#include "internal/UnicodeData.inl"
#include <string.h>
#include <stdio.h>
#include <EAStdC/EASprintf.h>
#include EA_ASSERT_HEADER

namespace EA
{

namespace Text
{

/// upper_bound
///
/// This is similar to eastl::upper_bound and std::upper_bound. The reason we implement it 
/// here like this is that some users of this module want to be independent of EASTL and std STL.
/// The primary difference between this and the std upper_bound is that this requires 
/// RandomAccessIterator instead of just ForwardIterator.
///
template <typename RandomAccessIterator, typename T, typename Compare>
RandomAccessIterator
upper_bound(RandomAccessIterator first, RandomAccessIterator last, const T& value, Compare compare)
{
    ptrdiff_t len = last - first;

    while(len > 0)
    {
        RandomAccessIterator i    = first;
        ptrdiff_t            len2 = len >> 1; // We use '>>1' here instead of '/2' because MSVC++ for some reason generates significantly worse code for '/2'.

        i += len2;

        if(!compare(value, *i))
        {
            first = ++i;
            len -= len2 + 1;
        }
        else
        {
            len = len2;
        }
    }

    return first;
}

///////////////////////////////////////////////////////////////////////////////
// GetSpaceProperties
//
static int GetSpaceProperties(Char c)
{
    switch (c)
    {
        case kCharLF:
        case kCharVT:
        case kCharFF:
        case kCharCR:
            return (kSTBreak | kSTControl);

        case kCharHT:
            return (kSTWidth | kSTBreak | kSTControl);

        case kCharSpace:
        case kCharNQSP:
        case kCharMQSP:
        case kCharENSP:
        case kCharEMSP:
        case kChar3MSP:
        case kChar4MSP:
        case kChar6MSP:
        case kCharPSP:
        case kCharTHSP:
        case kCharHSP:
        case kCharIDSP:
        // Also 0x205F (medium mathematical space)
            return (kSTWidth | kSTBreak);

        case kCharNBSP:
        case kCharFSP:  // Question: Should this char be here or above?
        // Also 0x202F (narrow no-break space)
            return (kSTWidth | kSTNoBreak);

        case kCharZWSP:
        case kCharZWNJ:     
            return (kSTZeroWidth | kSTBreak);

        case kCharZWJ:
        case kCharWJoin:
        case kCharZWNBSP   :
            return (kSTZeroWidth | kSTNoBreak);
    }

    return 0;
}

///////////////////////////////////////////////////////////////////////////////
// IsSpace
//
EATEXT_API bool IsSpace(Char c, int spaceTypeFlags, bool bRequireAllFlags)
{
    const int spaceProperties = GetSpaceProperties(c);

    if(bRequireAllFlags)
        return (spaceProperties & spaceTypeFlags) == spaceTypeFlags;
    return (spaceProperties & spaceTypeFlags) != 0;
}

///////////////////////////////////////////////////////////////////////////////
// GetCharName
//
    EATEXT_API uint32_t GetCharName(Char c, Char* pName, uint32_t nameCapacity)
    {
        if(nameCapacity >= 7) // "0xHHHH"
        {
            char buffer[32]; // sprintf as 8 bit, because some systems don't support 16 bit string libraries or wide string libraries at all.

            #if (EATEXT_CHAR_TYPE_SIZE == 2)
                EA::StdC::Sprintf(buffer, "0x%04x", (unsigned)c);

                for(int i = 0; i < 6; i++)
                    pName[i] = (uint8_t)buffer[i];
                pName[6] = 0;

                return 6; // Return value is the Strlen of the returned string.
            #else
            #endif
        }

        return 0;
    }

///////////////////////////////////////////////////////////////////////////////
// GetMirrorChar
//
EATEXT_API Char GetMirrorChar(Char c)
{
    // We do a classic binary search of the RLE array.
    // To consider: Convert this to a hash table. If we don't use a hash table then consider  
    // breaking this into a two phase search where the most likely results are tested first.  
    int nLower = 0; // This must be a signed type.
    int nUpper = (int)gnMirrorPairArrayCount;

    while(nLower <= nUpper)
    {
        const int nMid = (nLower + nUpper) / 2;

        if(c == gpMirrorPairArray[nMid].mFirst)
            return gpMirrorPairArray[nMid].mSecond;
        else if(c < gpMirrorPairArray[nMid].mFirst)
            nUpper = nMid - 1;
        else // if(c > gpMirrorPairArray[nMid].mFirst)
            nLower = nMid + 1;
    }

    return c;
}

///////////////////////////////////////////////////////////////////////////////
// SetMirrorPairArray
//
/*
static void SetMirrorPairArray(MirrorPair* pMirrorPairArray, uint32_t nMirrorPairArrayCount)
{
    gpMirrorPairArray      = pMirrorPairArray;
    gnMirrorPairArrayCount = nMirrorPairArrayCount;

    #if EATEXT_DEBUG
        for(uint32_t i = 1; i < nMirrorPairArrayCount; i++)
            EA_ASSERT(gpMirrorPairArray[i].mFirst > gpMirrorPairArray[i - 1].mFirst);
    #endif
}
*/

///////////////////////////////////////////////////////////////////////////////
// IsCharAlphabetic
//
EATEXT_API bool IsCharAlphabetic(Char c)
{
    // Boolean property Alphabetic. Lu + Ll + Lt + Lm + Lo + Nl + Other_Alphabetic
    
    if(IsCharCategory(c, kCCFlagUppercaseLetter | kCCFlagLowercaseLetter | kCCFlagTitlecaseLetter | kCCFlagModifierLetter | kCCFlagOtherLetter | kCCFlagLetterNumber))
        return true;

    // We need to test for Other_Alphabetic. The Unicode Database PropList.txt file
    // lists them, though there are nearly 500 of them. We pick just the ones of 
    // interest to ourselves here. In particular, we are targeting Thai, Hebrew, 
    // Arabic, Greek, and Devanagari. The implementation here might well be better
    // done with a table, as it is starting to go beyond what works better in code.

    switch (c)
    {
        case 0x0E31:
        case 0x0E4D:
        case 0x05BF:
        case 0x05C7:
        case 0x0670:
        case 0x06ED:
        case 0x0345:
        case 0xFB1E:
            return true;
    }

    const unsigned cu = (unsigned)c;

    if(EA_UNLIKELY(cu >= 0x05B0)) // Most of the time this will evaluate to false.
    {
        if(((cu - 0x0E34u) <= (0x0E3Au - 0x0E34u)) || // Note that this is a faster way of saying (cu >= 0x0E34 && cu <= 0x0E3A), as it involves only a single comparison.
           ((cu - 0x05B0u) <= (0x05B9u - 0x05B0u)) || // However, it's important in such comparisons that we use the trailing 'u' in order to make the expression unsigned.
           ((cu - 0x05BBu) <= (0x05BDu - 0x05BBu)) ||
           ((cu - 0x05C1u) <= (0x05C2u - 0x05C1u)) ||
           ((cu - 0x05C4u) <= (0x05C5u - 0x05C4u)) ||
           ((cu - 0x0610u) <= (0x0615u - 0x0610u)) ||
           ((cu - 0x064Bu) <= (0x0657u - 0x064Bu)) ||
           ((cu - 0x0659u) <= (0x065Eu - 0x0659u)) ||
           ((cu - 0x06D6u) <= (0x06DCu - 0x06D6u)) ||
           ((cu - 0x06E1u) <= (0x06E4u - 0x06E1u)) ||
           ((cu - 0x06E7u) <= (0x06E8u - 0x06E7u)) ||
           ((cu - 0x0901u) <= (0x0903u - 0x0901u)) ||
           ((cu - 0x093Eu) <= (0x0940u - 0x093Eu)) ||
           ((cu - 0x0941u) <= (0x0948u - 0x0941u)) ||
           ((cu - 0x0949u) <= (0x094Cu - 0x0949u)) ||
           ((cu - 0x0962u) <= (0x0963u - 0x0962u)))
        {
            return true;
        }
    }

    return false;
}

///////////////////////////////////////////////////////////////////////////////
// IsCharIdeographic
//
EATEXT_API bool IsCharIdeographic(Char c)
{
    if(c > 0x3000) // Most of the time this will evaluate to false. Unless we are working with Asian text, in which case it will usually be true.
    {
        if(((c - 0x3400u) <= (0x4DB5u - 0x3400u)) ||
           ((c - 0x4E00u) <= (0x9FBBu - 0x4E00u)) ||
           ((c - 0xF900u) <= (0xFA2Du - 0xF900u)) ||
           ((c - 0xFA70u) <= (0xFAD9u - 0xFA70u)) ||
           ((c - 0x3006u) <= (0x3007u - 0x3006u)) ||
           ((c - 0x3021u) <= (0x3029u - 0x3021u)) ||
           ((c - 0x3038u) <= (0x303Au - 0x3038u)))
        {
            return true;
        }
    }

    return false;
}
 

///////////////////////////////////////////////////////////////////////////////
// IsCharWhiteSpace
//
EATEXT_API bool IsCharWhiteSpace(Char c)
{
    if(c < 0x2000) // This branch is taken the large majority of the time.
    {
        return (c == 0x0020u) ||                          // SPACE
               ((c - 0x0009u) <= (0x000Du - 0x0009u)) ||  // <control-0009> - <control-000D>
               (c == 0x00A0u);                            // NO-BREAK SPACE
               
    }

    return ((c - 0x2000u) <= (0x200Au - 0x2000u)) ||    // EN QUAD - HAIR SPACE
           (c == 0x0085u) ||                            // <control-0085>
           (c == 0x1680u) ||                            // OGHAM SPACE MARK
           (c == 0x180Eu) ||                            // MONGOLIAN VOWEL SEPARATOR
           (c == 0x2028u) ||                            // LINE SEPARATOR
           (c == 0x2029u) ||                            // PARAGRAPH SEPARATOR
           (c == 0x202Fu) ||                            // NARROW NO-BREAK SPACE
           (c == 0x205Fu) ||                            // MEDIUM MATHEMATICAL SPACE
           (c == 0x3000u);                              // IDEOGRAPHIC SPACE
}

///////////////////////////////////////////////////////////////////////////////
// IsCharDigit
//
// http://www.fileformat.info/info/unicode/category/Nd/list.htm
// We don't support many of the esoteric language digits that the Unicode standard defines.
//
EATEXT_API bool IsCharDigit(Char c, int& digit)
{
    if(((unsigned)c - 0x0030u) <= (0x0039u - 0x0030u))
    {
        digit = ((unsigned)c - 0x0030u);
        return true;
    }

    #if defined(EATEXT_KATAKANA_SCRIPT_SUPPORTED) && EATEXT_KATAKANA_SCRIPT_SUPPORTED
        if(((unsigned)c - 0xFF10u) <= (0xFF19u - 0xFF10u))
        {
            digit = ((unsigned)c - 0xFF10u);
            return true;
        }
    #endif

    #if defined(EATEXT_THAI_SCRIPT_SUPPORTED) && EATEXT_THAI_SCRIPT_SUPPORTED
        if(((unsigned)c - 0x0E50u) <= (0x0E59u - 0x0E50u))
        {
            digit = ((unsigned)c - 0x0E50u);
            return true;
        }
    #endif

    #if defined(EATEXT_ARABIC_SCRIPT_SUPPORTED) && EATEXT_ARABIC_SCRIPT_SUPPORTED
        if(((unsigned)c - 0x0660u) <= (0x0669u - 0x0660u))
        {
            digit = ((unsigned)c - 0x0660u);
            return true;
        }
    #endif
 
    #if defined(EATEXT_DEVANAGARI_SCRIPT_SUPPORTED) && EATEXT_DEVANAGARI_SCRIPT_SUPPORTED
        if(((unsigned)c - 0x0966u) <= (0x096fu - 0x0966u))
        {
            digit = ((unsigned)c - 0x0966u);
            return true;
        }

    #endif

    return false;
}

EATEXT_API BidiClass GetBidiClass(Char c)
{
    // The information for this function is derived from the Unicode Standard
    // "Derived Bidi Class.txt" document and the "Unicode Data.txt" document.
    // The comparisons done here are not in order of Unicode value but are in
    // order from most common to least common.

    if(c < 256)
        return (BidiClass)gBidiClassTable256[(uint16_t)c];

    // Check CJ characters
    #if EATEXT_HAN_SCRIPT_SUPPORTED
        if(((unsigned)c - 0x3400u) <= (0x9FBBu - 0x3400u))
            return kBidiClassL;
    #endif

    // Check Korean characters
    #if EATEXT_HANGUL_SCRIPT_SUPPORTED
        if(((unsigned)c - 0xAC00u) <= (0xD7A3u - 0xAC00u))
            return kBidiClassL;
    #endif

    // Check for asian numerals
    if(((unsigned)c - 0xFF10u) <= (0xFF19u - 0xFF10u)) // full width 0 - 9
        return kBidiClassEN;

    // Other numerals of possible interest.
    //06F0..06F9    ; EN # Nd  [10] EXTENDED ARABIC-INDIC DIGIT ZERO..EXTENDED ARABIC-INDIC DIGIT NINE
    //2070          ; EN # No       SUPERSCRIPT ZERO
    //2074..2079    ; EN # No   [6] SUPERSCRIPT FOUR..SUPERSCRIPT NINE
    //2080..2089    ; EN # No  [10] SUBSCRIPT ZERO..SUBSCRIPT NINE

    // Check for uncommon whitespace
    if(((unsigned)c - 0x2000u) <= (0x200Au - 0x2000u)) // A bunch of explicit space chars.
        return kBidiClassWS;
    if((c == 0x2028) || (c == 0x3000)) // LINE SEPARATOR, IDEOGRAPHIC SPACE
        return kBidiClassWS;

    // Check for non-spacing marks (usually diacriticals)
    if(((unsigned)c - 0x0300u) <= (0x036Fu - 0x0300u)) // Latin diacritics (accents and what-not)
        return kBidiClassNSM;

    // Check for common number separators
    if((c == 0x202F) || (c == 0x060C))
        return kBidiClassCS;

    // Check for European number terminator (currency symbols, actually)
    if(((unsigned)c - 0x20A0u) <= (0x20CFu - 0x20A0u))
        return kBidiClassET;

    // Check for Thai non-spacing marks.
    #if EATEXT_THAI_SCRIPT_SUPPORTED
        if(((unsigned)c - 0x0E34u) <= (0x0E3Au - 0x0E34u))
            return kBidiClassNSM;
        if(((unsigned)c - 0x0E47u) <= (0x0E4Eu - 0x0E47u))
            return kBidiClassNSM;
        if(c == 0x0E31)
            return kBidiClassNSM;
    #endif

    // Check for Hebrew
    #if EATEXT_HEBREW_SCRIPT_SUPPORTED
        // Standard Hebrew alphabet.
        if(EA_UNLIKELY(((unsigned)c - 0x0590u) <= (0x05FFu - 0x0590u))) // Faster way of saying (c >= 0x0590 && c <= 0x05FF)
        {
            if(c >= 0x05C5)
                return kBidiClassR;
            return kBidiClassNSM;
        }

        #if (EATEXT_HEBREW_SCRIPT_SUPPORTED >= 2)
            // Hebrew presentation forms.
            if(EA_UNLIKELY(((unsigned)c - 0xFB1Du) <= (0xFB4Fu - 0xFB1Du)))
            {
                if(EA_UNLIKELY(c == 0xFB1E))
                    return kBidiClassNSM;
                return kBidiClassR;
            }
        #endif
    #endif

    #if EATEXT_ARABIC_SCRIPT_SUPPORTED
        // Arabic characters
        if(((unsigned)c - 0x0600u) <= (0x06FFu - 0x0600u))
            return (BidiClass)gArabicBidiClassTable256[c - 0x0600u];
    #endif

    // Check for boundary-neutrals, which are mostly control chars and zero-width space.
    if(c == 0xFEFF) // ZERO WIDTH NO-BREAK SPACE
        return kBidiClassBN;
    if(((unsigned)c - 0x200Bu) <= (0x200Du - 0x200Bu)) // ZERO WIDTH SPACE..ZERO WIDTH JOINER
        return kBidiClassBN;
    if(((unsigned)c - 0x2060u) <= (0x2063u - 0x2060u)) // WORD JOINER..INVISIBLE SEPARATOR
        return kBidiClassBN;

    // Check for other neutrals
    if(((unsigned)c - 0x2018u) <= (0x201Du - 0x2018u))
        return kBidiClassBN;

    // Check for directional overrides, which we very rarely see.
    if(((unsigned)c - 0x202Au) <= (0x202Eu - 0x202Au)) // Directional overrides.
    {
        switch (c) {
            case 0x202A:
                return kBidiClassLRE;
            case 0x202B:
                return kBidiClassRLE;
            case 0x202C:
                return kBidiClassPDF;
            case 0x202D:
                return kBidiClassLRO;
            case 0x202E:
                return kBidiClassRLO;
        }
    }

    if(c == kCharLRM)
        return kBidiClassL;
    if(c == kCharRLM)
        return kBidiClassR;

    // Check for Lao non-spacing marks.
    #if EATEXT_LAO_SCRIPT_SUPPORTED
        if(((unsigned)c - 0x0EB4u) <= (0x0EB9u - 0x0EB4u))
            return kBidiClassNSM;
        if(((unsigned)c - 0x0EBBu) <= (0x0EBCu - 0x0EBBu))
            return kBidiClassNSM;
        if(((unsigned)c - 0x0EC8u) <= (0x0ECDu - 0x0EC8u))
            return kBidiClassNSM;
        if(c == 0x0EB1)
            return kBidiClassNSM;
    #endif

    return kBidiClassL;
}

///////////////////////////////////////////////////////////////////////////////
// IsCharSTerm
//
EATEXT_API bool IsCharSTerm(Char c)
{
    // See "STerm" in PropList.txt in the Unicode database.
    // To consider: Remove some of the items below, for brevity.
    // To consider: Implement this as an "in-code nibble trie".

    if(c < 0x0500) // This branch is taken the large majority of the time.
        return ((c == 0x0021) || (c == 0x002E) || (c == 0x003F));

    if(c < 0xfe52)
    {
        if(c < 0x1362)
        {
            return ((c == 0x055C) || (c == 0x055E) || (c == 0x0589) || (c == 0x061F) ||
                    (c == 0x06D4) || (c == 0x0700) || (c == 0x0701) || (c == 0x0702) ||
                    (c == 0x0964) || (c == 0x0965) || (c == 0x104A) || (c == 0x104B));
        }

        return ((c == 0x1362) || (c == 0x1367) || (c == 0x1368) || (c == 0x166E) || (c == 0x1803) || 
                (c == 0x1809) || (c == 0x1944) || (c == 0x1945) || (c == 0x203C) || (c == 0x203D) ||
                (c == 0x2047) || (c == 0x2048) || (c == 0x2049) || (c == 0x3002));
    }
    
    return ((c == 0xFE52) || (c == 0xFE56) || (c == 0xFE57) || 
            (c == 0xFF01) || (c == 0xFF0E) || (c == 0xFF1F) || (c == 0xFF61));
}

///////////////////////////////////////////////////////////////////////////////
// IsCharHyphen
//
EATEXT_API bool IsCharHyphen(Char c)
{
    // This information taken from the Unicode database property list.
    // To consider: Support the distinction between breaking and non-breaking
    // hyphens and possibly soft hyphens.

    switch(c)
    {
        case 0x002d: // HYPHEN-MINUS
        case 0x00ad: // SOFT HYPHEN
        case 0x058a: // ARMENIAN HYPHEN
        case 0x1806: // MONGOLIAN TODO SOFT HYPHEN
        case 0x2010: // HYPHEN
        case 0x2011: // NON-BREAKING HYPHEN
        case 0x2e17: // DOUBLE OBLIQUE HYPHEN
        case 0x30fb: // KATAKANA MIDDLE DOT
        case 0xfe63: // SMALL HYPHEN-MINUS
        case 0xff0d: // FULLWIDTH HYPHEN-MINUS
        case 0xff65: // HALFWIDTH KATAKANA MIDDLE DOT
            return true;
    }

    return false;
}

///////////////////////////////////////////////////////////////////////////////
// IsGraphemeExtend
//
EATEXT_API bool IsGraphemeExtend(Char c)
{
    // kCPGraphemeExtend means (Me + Mn + Mc + Other_Grapheme_Extend - Grapheme_Link - CGJ)
    // We can probably ignore Other_Grapheme_Extend, but the others are significant if we 
    // want to support Devanagari (which we need to do).

    // We choose to ignore Other_Grapheme_Extend, but for future use, 
    // here is the list of them:
    // 09BE          ; Other_Grapheme_Extend # Mc       BENGALI VOWEL SIGN AA
    // 09D7          ; Other_Grapheme_Extend # Mc       BENGALI AU LENGTH MARK
    // 0B3E          ; Other_Grapheme_Extend # Mc       ORIYA VOWEL SIGN AA
    // 0B57          ; Other_Grapheme_Extend # Mc       ORIYA AU LENGTH MARK
    // 0BBE          ; Other_Grapheme_Extend # Mc       TAMIL VOWEL SIGN AA
    // 0BD7          ; Other_Grapheme_Extend # Mc       TAMIL AU LENGTH MARK
    // 0CC2          ; Other_Grapheme_Extend # Mc       KANNADA VOWEL SIGN UU
    // 0CD5..0CD6    ; Other_Grapheme_Extend # Mc   [2] KANNADA LENGTH MARK..KANNADA AI LENGTH MARK
    // 0D3E          ; Other_Grapheme_Extend # Mc       MALAYALAM VOWEL SIGN AA
    // 0D57          ; Other_Grapheme_Extend # Mc       MALAYALAM AU LENGTH MARK
    // 0DCF          ; Other_Grapheme_Extend # Mc       SINHALA VOWEL SIGN AELA-PILLA
    // 0DDF          ; Other_Grapheme_Extend # Mc       SINHALA VOWEL SIGN GAYANUKITTA
    // 200C..200D    ; Other_Grapheme_Extend # Cf   [2] ZERO WIDTH NON-JOINER..ZERO WIDTH JOINER
    // 1D165         ; Other_Grapheme_Extend # Mc       MUSICAL SYMBOL COMBINING STEM
    // 1D16E..1D172  ; Other_Grapheme_Extend # Mc   [5] MUSICAL SYMBOL COMBINING FLAG-1..MUSICAL SYMBOL COMBINING FLAG-5

    const bool bIsExtender = IsCharCategory(c, kCCFlagNonSpacingMark | kCCFlagEnclosingMark | kCCFlagCombiningSpacingMark);

    if(bIsExtender)
    {
        // If not Grapheme_Link and not kCharCGJ (034F), then it is a bonafide extender.
        // Here is the list of all grapheme links. But we only chose to pay attention
        // to a couple of them right now, in order to reduce our code size.
        // 034F          ; Grapheme_Link # Mn       COMBINING GRAPHEME JOINER
        // 094D          ; Grapheme_Link # Mn       DEVANAGARI SIGN VIRAMA
        // 09CD          ; Grapheme_Link # Mn       BENGALI SIGN VIRAMA
        // 0A4D          ; Grapheme_Link # Mn       GURMUKHI SIGN VIRAMA
        // 0ACD          ; Grapheme_Link # Mn       GUJARATI SIGN VIRAMA
        // 0B4D          ; Grapheme_Link # Mn       ORIYA SIGN VIRAMA
        // 0BCD          ; Grapheme_Link # Mn       TAMIL SIGN VIRAMA
        // 0C4D          ; Grapheme_Link # Mn       TELUGU SIGN VIRAMA
        // 0CCD          ; Grapheme_Link # Mn       KANNADA SIGN VIRAMA
        // 0D4D          ; Grapheme_Link # Mn       MALAYALAM SIGN VIRAMA
        // 0DCA          ; Grapheme_Link # Mn       SINHALA SIGN AL-LAKUNA
        // 0E3A          ; Grapheme_Link # Mn       THAI CHARACTER PHINTHU
        // 1039          ; Grapheme_Link # Mn       MYANMAR SIGN VIRAMA
        // 17D2          ; Grapheme_Link # Mn       KHMER SIGN COENG
        // A806          ; Grapheme_Link # Mn       SYLOTI NAGRI SIGN HASANTA
        // 10A3F         ; Grapheme_Link # Mn       KHAROSHTHI VIRAMA

        if((c != 0x094D) && (c != 0x0E3A) && (c != 0x034F))
            return true;
    }

    return false;
}

///////////////////////////////////////////////////////////////////////////////
// GetCharBlock
//
EATEXT_API Block GetCharBlock(Char c)
{
    if(c < 0x0080)
        return kBlockBasicLatin;

    // We do a classic binary search of the RLE array.
    // Todo: Convert this to a hash table or some other kind of fast structure.
    int nLower = 0; // This must be a signed type.
    int nUpper = (int)gnBlockTableEntryArrayCount - 1;

    while(nLower <= nUpper)
    {
        const int nMid = (nLower + nUpper) / 2;

        if(c < gBlockTableEntryArray[nMid].mnBegin)
            nUpper = nMid - 1;
        else if(c >= (gBlockTableEntryArray[nMid].mnBegin + gBlockTableEntryArray[nMid].mnCount))
            nLower = nMid + 1;
        else
            return (Block)gBlockTableEntryArray[nMid].mnBlock;
    }

    return kBlockNone;
}

///////////////////////////////////////////////////////////////////////////////
// CharCategoryLess
//
struct CharCategoryLess
{
    inline bool operator()(const CharCategoryInfo& a, const CharCategoryInfo& b) const
        { return a.mCode < b.mCode; }
};

///////////////////////////////////////////////////////////////////////////////
// GetCharCategory
//
EATEXT_API CharCategory GetCharCategory(Char nChar)
{
    const size_t           kCCTableSize = sizeof(gCharCategoryTable) / sizeof(gCharCategoryTable[0]);
    const CharCategoryInfo cciTemp      = { nChar, 0, 0, 0 }; // We make this so we can use the generic upper_bound function.

    const CharCategoryInfo* const pCC = (EA::Text::upper_bound(gCharCategoryTable, gCharCategoryTable + kCCTableSize, cciTemp, CharCategoryLess()) - 1);
    EA_ASSERT((pCC >= gCharCategoryTable) && (pCC < gCharCategoryTable + kCCTableSize));

    if(pCC->mpBitMask == NULL) 
        return (CharCategory)pCC->mCharClass0;

    const int nBitIndex = nChar - pCC->mCode;
    return (CharCategory)((pCC->mpBitMask[nBitIndex >> 3] & (1 << (nBitIndex & 7))) ? pCC->mCharClass1 : pCC->mCharClass0);
}

///////////////////////////////////////////////////////////////////////////////
// GetHangulSyllableType
//
EATEXT_API HangulSyllableType GetHangulSyllableType(Char c)
{
    //const int kJamoLCount  = 19;
    //const int kJamoVCount  = 21;
      const int kJamoTCount  = 28;
    //const int kHangulCount = kJamoLCount * kJamoVCount * kJamoTCount; // kHangulCount == 11172

    if(c >= 0x1100) // 0x1100 is the first Jamo char in Unicode.
    {
        if(c < 0x1200) // 0x1200 is the end of the Jamo range in Unicode.
        {
            if(c < 0x1160) // 0x1160 is the end of the Jamo consonants (choseong).
                return kHSTLeadingJamo; // Strictly speaking, 0x115a - 0x115e are "reserved" and we might want to discount them.
            else if(c < 0x11a8) // 0x11a8 is the last of the Jamo medial vowels (jungseong). 
                return kHSTVowelJamo;
            else // Else we are dealing with final consonants (jongseong).
                return kHSTTrailingJamo;
        }
        else if((c - 0xac00u) < (0xd7a4u - 0xac00u)) // 0xac00 is the base of all Hangul. 0xd7a4 is the end of Hangul.
            return (((c - 0xac00) % kJamoTCount) == 0) ? kHSTLVSyllable : kHSTLVTSyllable;
    }

    return kHSTNone;
}

///////////////////////////////////////////////////////////////////////////////
// GetLineBreakCategory
//
EATEXT_API LineBreakCategory GetLineBreakCategory(Char c)
{
    // The large majority of the time for Western languages this function will 
    // simply return with the initial table lookup directly below. 
    // For other languages there will be other table lookups or some if/else code.
    // Unfortunately, the line break characteristics of characters are rather
    // disjoint in the Unicode Standard and there is no elegant way to encode 
    // them aside from possibly a single very large (64 Kb) lookup table.
    // The implementation we have here works with a much smaller amount of memory
    // but is not going to be as fast.

    // First 256 characters (mostly Latin). 
    if(c < 0x0100u)
        return (LineBreakCategory)gLineBreakCategoryTable256[c];

    // Hiragana, Katakana
    #if (defined(EATEXT_HIRAGANA_SCRIPT_SUPPORTED) && EATEXT_HIRAGANA_SCRIPT_SUPPORTED) || \
        (defined(EATEXT_KATAKANA_SCRIPT_SUPPORTED) && EATEXT_KATAKANA_SCRIPT_SUPPORTED)

        if((c - 0x3000u) < (0x3100u - 0x3000u)) // Hiragana, Katakana
            return (LineBreakCategory)gLineBreakCategoryTableHK[c - 0x3000u];

        if((c - 0xFF00u) <= (0xFFFFu - 0xFF00u)) // Halfwidth and Fullwidth forms
            return (LineBreakCategory)gLineBreakCategoryTableHF[c - 0xFF00u];
    #endif

    // Han ideographs and Yi syllables
    #if defined(EATEXT_HAN_SCRIPT_SUPPORTED) && EATEXT_HAN_SCRIPT_SUPPORTED
        if((c - 0x4E00u) < (0xA700u - 0x4E00u)) // Actually, 0xA015 is a non-spacing character, but we ignore it because it is rare.
            return kLBCIdeographic;
    #endif

    // Combining Diacritical Marks
    if((c - 0x0300u) < (0x0374u - 0x0300u))
        return kLBCCombiningMark;

    // General Punctuation
    if((c - 0x2000u) < (0x2062u - 0x2000u))
        return (LineBreakCategory)gLineBreakCategoryTableGP[c - 0x2000u];

    #if defined(EATEXT_HANGUL_SCRIPT_SUPPORTED) && EATEXT_HANGUL_SCRIPT_SUPPORTED
        if((c - 0xAC00u) < (0xD7A4u - 0xAC00u))
        {
            if((c - 0xAC00u) % 0x1C)
                return kLBCHangulJamo3;
            return kLBCHangulJamo2;
        }

        if((c - 0x1100u) < (0x1200u - 0x1100u))
        {
            if((c - 0x1100u) < (0x1160u - 0x1100u))
                return kLBCHangulJamoLeading;

            if((c - 0x1160u) < (0x11A8u - 0x1160u))
                return kLBCHangulJamoVowel;

            //else we have (c - 0x11A8u) < (0x1160u - 0x11A8u))
            return kLBCHangulJamoTrailing;
        }

        if((c - 0x302Eu) < (0x3030u - 0x302Eu))
            return kLBCCombiningMark;

        // These are uncommon enough that we might want to ignore them.
        if((c - 0x3131u) < (0x318Fu - 0x3131u))
            return kLBCIdeographic;
    #endif

    // Greek and Coptic, Cyrillic, Armenian
    #if defined(EATEXT_GREEK_SCRIPT_SUPPORTED) && EATEXT_GREEK_SCRIPT_SUPPORTED
        if((c - 0x0374u) < (0x0590u - 0x0374u)) 
        {
            // To consider: Replace this with a lookup table.

            if((c - 0x0374u) < (0x0483u - 0x0374u)) // Greek and Coptic, Cyrillic
            {
                if(c == 0x037E)
                    return kLBCInfixNumeric;
                return kLBCAlphabetic;
            }

            if((c - 0x0483u) < (0x048Au - 0x0483u)) // Cyrillic combining marks
                return kLBCCombiningMark;

            if((c - 0x048Au) < (0x0590u - 0x048Au)) // Cyrillic, Armenian
                return kLBCAlphabetic;
        }
    #endif

    // Hebrew
    #if defined(EATEXT_HEBREW_SCRIPT_SUPPORTED) && EATEXT_HEBREW_SCRIPT_SUPPORTED
        if((c - 0x0590u) < (0x0600u - 0x0590u))
        {
            if((c - 0x0591u) < (0x05D0u - 0x0591u)) // Hebrew combining marks
                return kLBCCombiningMark;

            if((c - 0x05D0u) < (0x064Bu - 0x05D0u)) // Hebrew and Arabic (bug: there are combining marks in here)
                return kLBCAlphabetic;
        }
    #endif

    // Arabic and Syriac
    #if defined(EATEXT_ARABIC_SCRIPT_SUPPORTED) && EATEXT_ARABIC_SCRIPT_SUPPORTED
        if((c - 0x0600u) < (0x0730u - 0x0600u))
        {
            // To consider: Replace this with a lookup table.

            if((c - 0x064Bu) < (0x0660u - 0x064Bu)) // Arabic combining marks
                return kLBCCombiningMark;

            if((c - 0x0660u) < (0x066Du - 0x0660u)) // Arabic numerals
                return kLBCNumeric;

            if((c - 0x066Du) < (0x06D4u - 0x066Du)) // Arabic
                return kLBCAlphabetic;

            if((c - 0x06D4u) < (0x06D5u - 0x06D4u)) // Arabic exclamation
                return kLBCExclamation;

            if((c - 0x06D5u) < (0x06FAu - 0x06D5u)) // Arabic combining marks
                return kLBCCombiningMark;

            if((c - 0x06FAu) < (0x0730u - 0x06FAu)) // Arabic and Syriac
                return kLBCAlphabetic;
        }
    #endif

    // Thai (which you really need a dictionary to do proper line-breaking for)
    #if defined(EATEXT_THAI_SCRIPT_SUPPORTED) && EATEXT_THAI_SCRIPT_SUPPORTED
        if((c - 0x0E00u) < (0x0E5Cu - 0x0E00u))
            return (LineBreakCategory)gLineBreakCategoryTableThai[c - 0x0E00u];
    #endif

    #if defined(EATEXT_DEVANAGARI_SCRIPT_SUPPORTED) && EATEXT_DEVANAGARI_SCRIPT_SUPPORTED
        if((c - 0x0900u) < (0x097eu - 0x0900u))
            return (LineBreakCategory)gLineBreakCategoryTableDevanagari[c - 0x0900u];
    #endif

    // The following is disabled because it is the same thing as the default return value.
    // Latin Extended A, Latin Extended B, IPA Extensions, Spacing Modifier Letters.
    //if((c - 0x0100u) < (0x0300u - 0x0100u))
    //    return kLBCAlphabetic;

    return kLBCAlphabetic;
}

///////////////////////////////////////////////////////////////////////////////
// GetDirection
//
EATEXT_API int GetDirection(const Char* pText, uint32_t nTextLength)
{
    // To do: Implement Unicode TR9, as soon as we have the table set up to 
    //        read this information.
    // TR9: 
    //     P2. In each paragraph, find the first character of type L, AL, or R.
    //         Because paragraph separators delimit text in this algorithm, 
    //         this will generally be the first strong character after a 
    //         paragraph separator or at the very beginning of the text. 
    //         Note that the characters of type LRE, LRO, RLE, RLO are ignored 
    //         in this rule. This is because typically they are used to indicate 
    //         that the embedded text is the opposite direction than the 
    //         paragraph level.
    //     P3. If a character is found in P2 and it is of type AL or R, then 
    //         set the paragraph embedding level to one; otherwise, set it to zero.

    for(const Char* pTextEnd = pText + nTextLength; pText != pTextEnd; ++pText)
    {
        const BidiClass bidiClass = GetBidiClass(*pText); // To do: Implement this

        switch(bidiClass)
        {
            case kBidiClassL:
                return kDirectionLTR;

            case kBidiClassR:
            case kBidiClassAL:
                return kDirectionRTL;

            case kBidiClassLRE:
            case kBidiClassLRO:
            case kBidiClassRLE:
            case kBidiClassRLO:
            case kBidiClassPDF:
            case kBidiClassEN:
            case kBidiClassES:
            case kBidiClassET:
            case kBidiClassAN:
            case kBidiClassCS:
            case kBidiClassNSM:
            case kBidiClassBN:
            case kBidiClassB:
            case kBidiClassS:
            case kBidiClassWS:
            case kBidiClassON:
                continue;
        }
    }

    return kDirectionNeutral;
}

///////////////////////////////////////////////////////////////////////////////
// GetCombiningClass
//
// We use the DerivedCombiningClass.txt file to implement this functionality.
//
EATEXT_API int32_t GetCombiningClass(Char c)
{
    // There are no combining marks below 0x0300, and there are no combining
    // marks of interest to us above 0x3100.

    if((c >= 0x0300) && (c < 0x3100))
    {
        // We do a classic binary search of the RLE array.
        int nLower = 0; // This must be a signed type.
        int nUpper = (int)(sizeof(gCombiningClassEntryArray) / sizeof(gCombiningClassEntryArray[0])) - 1;

        while(nLower <= nUpper)
        {
            const int nMid = (nLower + nUpper) / 2;

            if(c < gCombiningClassEntryArray[nMid].mnBegin)
                nUpper = nMid - 1;
            else if(c >= (gCombiningClassEntryArray[nMid].mnBegin + gCombiningClassEntryArray[nMid].mnCount))
                nLower = nMid + 1;
            else
                return gCombiningClassEntryArray[nMid].mnClass;
        }
    }

    return 0;
}

///////////////////////////////////////////////////////////////////////////////
// GetDecompositionType
//
// See http://icu-project.org/docs/papers/optimized_unicode_composition_and_decomposition.html
//
EATEXT_API DecompositionType GetDecompositionType(Char /*c*/)
{
    // Dummy implementation for now.
    // Notify the maintainer of this package when you need an implementation done.
    return kDTNone;
}

///////////////////////////////////////////////////////////////////////////////
// ASCIICompatibleEncoding
//
// See http://icu-project.org/docs/papers/optimized_unicode_composition_and_decomposition.html
//
EATEXT_API uint32_t ASCIICompatibleEncoding(const Char* pTextInput, uint32_t nTextLength, char8_t* pTextOutput, uint32_t nTextOutputCapacity)
{
    // Dummy implementation for now.
    // Notify the maintainer of this package when you need an implementation done.
    EA_ASSERT(pTextInput != NULL);
    uint32_t i, j;

    for(i = 0, j = 0; i != nTextLength; i++)
    {
        if((i + 1) < nTextOutputCapacity)
            pTextOutput[j++] = (char8_t)(uint8_t)pTextInput[i]; // This is completely wrong.
    }

    if(j < nTextOutputCapacity)
        pTextOutput[j] = 0;

    return i;
}

} // namespace Text

} // namespace EA

///////////////////////////////////////////////////////////////////////////////
// EATextBidi.cpp
//
// Written and maintained by Paul Pedriana.
//
///////////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
// This file implements the Unicode 4.0 Bidirectional Algorithm for EAText as 
// per the Unicode Standard and Unicode Standard Annex #9. Some of the 
// implementation is based on the Unicode standard Bidirectional Algorithm
// reference by Asmus Freytag. 
///////////////////////////////////////////////////////////////////////////////

#include <EAText/internal/EATextBidi.h>
#include <EAText/EATextUnicode.h>
#include <EAText/EATextLayout.h>
#include <EAText/EATextTypesetter.h>
#include EA_ASSERT_HEADER

// BidiClass abbreviations
// This allow us to use the BidiClass enumerated values with
// more consise text. We'll use these in some of the code 
// below but not all.
#define N    kBidiClassON
#define ON   kBidiClassON
#define L    kBidiClassL
#define R    kBidiClassR
#define AN   kBidiClassAN
#define EN   kBidiClassEN
#define AL   kBidiClassAL   
#define NSM  kBidiClassNSM
#define CS   kBidiClassCS
#define ES   kBidiClassES
#define ET   kBidiClassET
#define BN   kBidiClassBN
#define S    kBidiClassS
#define WS   kBidiClassWS
#define B    kBidiClassB
#define RLO  kBidiClassRLO
#define RLE  kBidiClassRLE
#define LRO  kBidiClassLRO
#define LRE  kBidiClassLRE
#define PDF  kBidiClassPDF

namespace EA
{

namespace Text
{

namespace
{

    inline int GetGreaterEven(int x)
    {
        return (x + 2) & -2;            // 0 -> 2, 1 -> 2, 2 -> 4, 3 -> 4, 4 -> 6, 5 -> 6
    }

    inline int GetGreaterOdd(int x)
    {
        return ((x + 1) & -2) + 1;      // 0 -> 1, 1 -> 3, 2 -> 3, 3 -> 5, 4 -> 5, 5 -> 7
    }

    inline BidiClass GetEmbeddingDirection(int nEmbeddingLevel)
    {
        EA_COMPILETIME_ASSERT((kBidiClassL == 1) && (kBidiClassR == 2)); 
        return (BidiClass)((nEmbeddingLevel % 2) + 1);  // 0 -> kBidiClassL, 1 -> kBidiClassR, 2 -> kBidiClassL, 3 -> kBidiClassR
    }

    inline void SetBidiClass(AnalysisInfo* pAI, size_t count, BidiClass newBidiClass)
    {
        for(const AnalysisInfo* const pAIEnd = (pAI + count); pAI != pAIEnd; ++pAI)
            pAI->mBidiClass = newBidiClass;
    }

} // namespace

///////////////////////////////////////////////////////////////////////////////
// BidiClassify
//
// Returns true if there are any RTL characters present (i.e. R or AL).
//
bool BidiClassify(const Char* pText, AnalysisInfo* pAnalysisInfoArray, size_t count)
{
    bool bRTLFound = false;

    // Compile-time assert that somebody hasn't messed with the kBidiClass ordering.
    EA_COMPILETIME_ASSERT((N   ==  0) && (ON  ==  0) && (L   ==  1) && (R   ==  2) && (AN  ==  3) && 
                          (EN  ==  4) && (AL  ==  5) && (NSM ==  6) && (CS  ==  7) && (ES  ==  8) && 
                          (ET  ==  9) && (BN  == 10) && (S   == 11) && (WS  == 12) && (B   == 13) && 
                          (RLO == 14) && (RLE == 15) && (LRO == 16) && (LRE == 17) && (PDF == 18));

    for(const Char* const pTextEnd(pText + count); pText != pTextEnd; ++pText, ++pAnalysisInfoArray)
    {
        const BidiClass bc = GetBidiClass(*pText);

        pAnalysisInfoArray->mBidiClass = bc;

        if((bc == kBidiClassR) || (bc == kBidiClassAL)) // Should we also include: kBidiClassRLO, kBidiClassRLE?
            bRTLFound = true;

        // What we do here is convert all neutral types (B, S, WS, ON) to kBidiClassON (other neutrals).
        // This simplifies our bidi processing a little bit, as it turns out that the bidi 
        // algorithm defines various types of neutral characters but doesn't do anything 
        // different depending on them.

        if((unsigned)(bc - kBidiClassS) <= (unsigned)(kBidiClassB - kBidiClassS))
            pAnalysisInfoArray->mBidiClass = kBidiClassON;
    }

    return bRTLFound;
}

///////////////////////////////////////////////////////////////////////////////
// BidiResolveExplicitImpl
//
// directionOverride is one of kBidiClassL, kBidiClassR, or 
// kBidiClassON (left, right, or neutral).
//
// nRecursionCount is the recursion count for this function.
// You should set it to zero when calling this function.
// Recursion count is not the same thing as embedding level,
// though they are related.
//
// To consider: Make this function iterative instead of recursive.
// The version we implement here closely parallels the Unicode standard
// Bidi reference implementation, at least for the time being.
//
size_t BidiResolveExplicitImpl(int nEmbeddingLevel, AnalysisInfo* pAnalysisInfoArray, size_t count,  
                                BidiClass directionOverride, int nRecursionCount)
{
    EA_ASSERT((nEmbeddingLevel >= 0) && (nEmbeddingLevel < kBidiLevelCount));
    EA_ASSERT((nRecursionCount >= 0) && (nRecursionCount < kBidiLevelCount));

    size_t i;
    const int nRecursionCountSaved = nRecursionCount;

    for(i = 0; i < count; i++)
    {
        BidiClass bidiClass = pAnalysisInfoArray[i].mBidiClass;

        switch(bidiClass)
        {
            case kBidiClassLRO: // Left to Right Override
            case kBidiClassLRE: // Left to Right Embedding
            {
                // "X3. With each LRE, compute the least greater even embedding level."
                nRecursionCount++;

                const int nGreaterEven = GetGreaterEven(nEmbeddingLevel);

                if(nGreaterEven <= kBidiLevelMax)    
                {
                    pAnalysisInfoArray[i].mnBidiLevel = nGreaterEven;
                    pAnalysisInfoArray[i].mBidiClass  = kBidiClassBN; // 5.2. Retaining Format Codes

                    const BidiClass newDirectionOverride = (bidiClass == kBidiClassLRE ? kBidiClassON : kBidiClassL);

                    i += BidiResolveExplicitImpl(nGreaterEven, pAnalysisInfoArray + (i + 1), count - (i + 1), newDirectionOverride, nRecursionCount);

                    nRecursionCount--;
                    continue;
                }

                bidiClass = pAnalysisInfoArray[i].mBidiClass = kBidiClassBN; // 5.2. Retaining Format Codes
                break;
            }

            case kBidiClassRLO: // Right to Left Override
            case kBidiClassRLE: // Right to Left Embedding
            {
                // "X2. With each RLE, compute the least greater odd embedding level."
                nRecursionCount++;

                const int nGreaterOdd = GetGreaterOdd(nEmbeddingLevel);

                if(nGreaterOdd <= kBidiLevelMax)  
                {
                    pAnalysisInfoArray[i].mnBidiLevel = nGreaterOdd;
                    pAnalysisInfoArray[i].mBidiClass  = kBidiClassBN; // 5.2. Retaining Format Codes

                    const BidiClass newDirectionOverride = (bidiClass == kBidiClassRLE ? kBidiClassON : kBidiClassR);

                    i += BidiResolveExplicitImpl(nGreaterOdd, pAnalysisInfoArray + (i + 1), count - (i + 1), newDirectionOverride, nRecursionCount);

                    nRecursionCount--;
                    continue;
                }

                bidiClass = pAnalysisInfoArray[i].mBidiClass = kBidiClassBN; // 5.2. Retaining Format Codes
                break;
            }

            case kBidiClassPDF: // Pop Directional Format
            {
                // X7. With each PDF, determine the matching embedding or override code. 
                //     If there was a valid matching code, restore (pop) the last 
                //     remembered (pushed) embedding level and directional override.

                bidiClass = pAnalysisInfoArray[i].mBidiClass = kBidiClassBN;

                if(nRecursionCount > 0) // If there is anything to pop...
                {
                    if(nRecursionCountSaved < nRecursionCount) // If we were able to implement the recursion that PDF is popping...
                        nRecursionCount--;
                    else // Else we were at the max recursion count and we stop processing after this character.
                        count = i;
                }
            }

            case kBidiClassB:
            case kBidiClassWS:
            case kBidiClassS:
            case kBidiClassBN:
            case kBidiClassET:
            case kBidiClassES:
            case kBidiClassCS:
            case kBidiClassNSM:
            case kBidiClassAL:
            case kBidiClassEN:
            case kBidiClassAN:
            case kBidiClassR:
            case kBidiClassL:
            case kBidiClassON:
                break;
        }

        // X6.a For all types besides RLE, LRE, RLO, LRO, and PDF: 
        //      Set the level of the current character to the current embedding level.
        pAnalysisInfoArray[i].mnBidiLevel = nEmbeddingLevel;

        // X6.b. For all types besides RLE, LRE, RLO, LRO, and PDF: 
        //       Whenever the directional override status is not neutral, 
        //       reset the current character type to the directional override status.
        if(directionOverride != kBidiClassON)
            bidiClass = directionOverride;

        if(pAnalysisInfoArray[i].mBidiClass != kBidiClassBN)
            pAnalysisInfoArray[i].mBidiClass = bidiClass;
    }

    // X8. All explicit directional embeddings and overrides are completely 
    //     terminated at the end of each paragraph. Paragraph separators are 
    //     not included in the embedding.

    // Note by Paul Pedriana: It would be hard to implement rule X8 here, as it is
    // our goal to be able to iteratively process a paragraph of text. We may need 
    // to inspect the paragraph after it is done to see if we need to append PDF
    // characters to it to match RLE/LRE/RLO/LRO characters.

    // X9. Remove all RLE, LRE, RLO, LRO, PDF, and kBidiClassBN codes.
    //     Note that an implementation does not have to actually remove 
    //     the codes, it just has to behave as though the codes were not 
    //     present for the remainder of the algorithm. Conformance does 
    //     not require any particular placement of these codes as long as 
    //     all other characters are ordered correctly.

    // Note by Paul Pedriana: X9 doesn't really need to be implemented. All that really
    // matters is that we leave these characters as described in section 5.2 of UAX9.

    // X10. The remaining rules are applied to each run of characters at the same level. 
    //      For each run, determine the start-of-level-run (sor) and end-of-level-run 
    //      (eor) type, either L or R. This depends on the higher of the two levels on 
    //      either side of the boundary (at the start or end of the paragraph, the level 
    //      of the 'other' run is the base embedding level). If the higher level is odd, 
    //      the type is R, otherwise it is L.

    // Note by Paul Pedriana: We don't so much need to implement this as we need to make
    // sure we understand the boundaries when using BidiResolveWeak() (the next step after
    // this function).

    return i;
}

///////////////////////////////////////////////////////////////////////////////
// BidiResolveExplicit
//
void BidiResolveExplicit(int nBaseEmbeddingLevel, AnalysisInfo* pAnalysisInfoArray, size_t count)
{
    // We merely call BidiResolveExplicitImpl with two extra parameters: (kBidiClassON, 0).
    BidiResolveExplicitImpl(nBaseEmbeddingLevel, pAnalysisInfoArray, count, kBidiClassON, 0);
}

namespace 
{

    ///////////////////////////////////////////////////////////////////////////////
    // WeakState
    //
    enum WeakState
    {
        xa,        //  arabic letter            
        xr,        //  right leter              
        xl,        //  left letter              
                                               
        ao,        //  arabic lett. foll by ON  
        ro,        //  right lett. foll by ON      
        lo,        //  left lett. foll by ON      
                                               
        rt,        //  ET following R          
        lt,        //  ET following L          
                                               
        cn,        //  EN, AN following AL      
        ra,        //  arabic number foll R    
        re,        //  european number foll R  
        la,        //  arabic number foll L    
        le,        //  european number foll L  
                                               
        ac,        //  CS following cn          
        rc,        //  CS following ra          
        rs,        //  CS,ES following re       
        lc,        //  CS following la          
        ls,        //  CS,ES following le          

        ret,    //  ET following re
        let,    //  ET following le
    };

    ///////////////////////////////////////////////////////////////////////////////
    // gWeakStateTable
    //
    static const WeakState gWeakStateTable[20][10] =
    {
              //  N,  L,  R  AN, EN, AL,NSM, CS, ES, ET,  
        /*xa*/ { ao, xl, xr, cn, cn, xa, xa, ao, ao, ao },   // arabic letter
        /*xr*/ { ro, xl, xr, ra, re, xa, xr, ro, ro, rt },   // right leter
        /*xl*/ { lo, xl, xr, la, le, xa, xl, lo, lo, lt },   // left letter
                                          
        /*ao*/ { ao, xl, xr, cn, cn, xa, ao, ao, ao, ao },   // arabic lett. foll by ON
        /*ro*/ { ro, xl, xr, ra, re, xa, ro, ro, ro, rt },   // right lett. foll by ON
        /*lo*/ { lo, xl, xr, la, le, xa, lo, lo, lo, lt },   // left lett. foll by ON
                                          
        /*rt*/ { ro, xl, xr, ra, re, xa, rt, ro, ro, rt },   // ET following R
        /*lt*/ { lo, xl, xr, la, le, xa, lt, lo, lo, lt },   // ET following L
                                          
        /*cn*/ { ao, xl, xr, cn, cn, xa, cn, ac, ao, ao },   // EN, AN following AL
        /*ra*/ { ro, xl, xr, ra, re, xa, ra, rc, ro, rt },   // arabic number foll R
        /*re*/ { ro, xl, xr, ra, re, xa, re, rs, rs,ret },   // european number foll R
        /*la*/ { lo, xl, xr, la, le, xa, la, lc, lo, lt },   // arabic number foll L
        /*le*/ { lo, xl, xr, la, le, xa, le, ls, ls,let },   // european number foll L
                                          
        /*ac*/ { ao, xl, xr, cn, cn, xa, ao, ao, ao, ao },   // CS following cn
        /*rc*/ { ro, xl, xr, ra, re, xa, ro, ro, ro, rt },   // CS following ra
        /*rs*/ { ro, xl, xr, ra, re, xa, ro, ro, ro, rt },   // CS,ES following re
        /*lc*/ { lo, xl, xr, la, le, xa, lo, lo, lo, lt },   // CS following la
        /*ls*/ { lo, xl, xr, la, le, xa, lo, lo, lo, lt },   // CS,ES following le

       /*ret*/ { ro, xl, xr, ra, re, xa,ret, ro, ro,ret },  // ET following re
       /*let*/ { lo, xl, xr, la, le, xa,let, lo, lo,let }   // ET following le
    };                                              

    ///////////////////////////////////////////////////////////////////////////////
    // WeakStateAction
    //
    enum WeakStateAction
    {
        // Primitives
        IX  = 0x0100,               // Increment
        XX  = 0x000F,               // No-op

        // Actions
        xxx = (XX << 4) + XX,       // No-op
        xIx = IX + xxx,             // Increment run
        xxN = (XX << 4) + ON,       // Set current to N
        xxE = (XX << 4) + EN,       // Set current to EN
        xxA = (XX << 4) + AN,       // Set current to AN
        xxR = (XX << 4) + R,        // Set current to R
        xxL = (XX << 4) + L,        // Set current to L
        Nxx = (ON << 4) + 0xF,      // Set run to neutral
        Axx = (AN << 4) + 0xF,      // Set run to AN
        ExE = (EN << 4) + EN,       // Set run to EN, set current to EN
        NIx = (ON << 4) + 0xF + IX, // Set run to N, increment
        NxN = (ON << 4) + ON,       // Set run to N, set current to N
        NxR = (ON << 4) + R,        // Set run to N, set current to R
        NxE = (ON << 4) + EN,       // Set run to N, set current to EN

        AxA = (AN << 4) + AN,       // Set run to AN, set current to AN
        NxL = (ON << 4) + L,        // Set run to N, set current to L
        LxL = ( L << 4) + L,        // Set run to L, set current to L
    };

    ///////////////////////////////////////////////////////////////////////////////
    // gWeakStateActionTable
    //
    const WeakStateAction gWeakStateActionTable[20][11] =                          
    {                                               
               //  N,   L,   R   AN,  EN,  AL, NSM,  CS,  ES,  ET,  BN
        /*xa*/ { xxx, xxx, xxx, xxx, xxA, xxR, xxR, xxN, xxN, xxN, xxx },  // arabic letter
        /*xr*/ { xxx, xxx, xxx, xxx, xxE, xxR, xxR, xxN, xxN, xIx, xxx },  // right leter
        /*xl*/ { xxx, xxx, xxx, xxx, xxL, xxR, xxL, xxN, xxN, xIx, xxx },  // left letter

        /*ao*/ { xxx, xxx, xxx, xxx, xxA, xxR, xxN, xxN, xxN, xxN, xxx },  // arabic lett. foll by ON
        /*ro*/ { xxx, xxx, xxx, xxx, xxE, xxR, xxN, xxN, xxN, xIx, xxx },  // right lett. foll by ON
        /*lo*/ { xxx, xxx, xxx, xxx, xxL, xxR, xxN, xxN, xxN, xIx, xxx },  // left lett. foll by ON

        /*rt*/ { Nxx, Nxx, Nxx, Nxx, ExE, NxR, xIx, NxN, NxN, xIx, xxx },  // ET following R
        /*lt*/ { Nxx, Nxx, Nxx, Nxx, LxL, NxR, xIx, NxN, NxN, xIx, xxx },  // ET following L

        /*cn*/ { xxx, xxx, xxx, xxx, xxA, xxR, xxA, xIx, xxN, xxN, xxx },  // EN, AN following  AL
        /*ra*/ { xxx, xxx, xxx, xxx, xxE, xxR, xxA, xIx, xxN, xIx, xxx },  // arabic number foll R
        /*re*/ { xxx, xxx, xxx, xxx, xxE, xxR, xxE, xIx, xIx, xxE, xxx },  // european number foll R
        /*la*/ { xxx, xxx, xxx, xxx, xxL, xxR, xxA, xIx, xxN, xIx, xxx },  // arabic number foll L
        /*le*/ { xxx, xxx, xxx, xxx, xxL, xxR, xxL, xIx, xIx, xxL, xxx },  // european number foll L

        /*ac*/ { Nxx, Nxx, Nxx, Axx, AxA, NxR, NxN, NxN, NxN, NxN, xxx },  // CS following cn
        /*rc*/ { Nxx, Nxx, Nxx, Axx, NxE, NxR, NxN, NxN, NxN, NIx, xxx },  // CS following ra
        /*rs*/ { Nxx, Nxx, Nxx, Nxx, ExE, NxR, NxN, NxN, NxN, NIx, xxx },  // CS,ES following re
        /*lc*/ { Nxx, Nxx, Nxx, Axx, NxL, NxR, NxN, NxN, NxN, NIx, xxx },  // CS following la
        /*ls*/ { Nxx, Nxx, Nxx, Nxx, LxL, NxR, NxN, NxN, NxN, NIx, xxx },  // CS,ES following le

       /*ret*/ { xxx, xxx, xxx, xxx, xxE, xxR, xxE, xxN, xxN, xxE, xxx },  // ET following re
       /*let*/ { xxx, xxx, xxx, xxx, xxL, xxR, xxL, xxN, xxN, xxL, xxx }   // ET following le
    };

    inline BidiClass GetResolvedType(WeakStateAction weakStateAction)
    {
        return (BidiClass)(weakStateAction & 0xf);
    }

    inline BidiClass GetDeferredType(WeakStateAction weakStateAction)
    {
        return (BidiClass)((weakStateAction >> 4) & 0xf);
    }

} // namespace

///////////////////////////////////////////////////////////////////////////////
// BidiResolveWeak
//
void BidiResolveWeak(int nBaseEmbeddingLevel, AnalysisInfo* pAnalysisInfoArray, size_t count)
{
    // Compile-time assert that somebody hasn't messed with the kBidiClass ordering.
    EA_COMPILETIME_ASSERT((N   ==  0) && (ON  ==  0) && (L   ==  1) && (R   ==  2) && (AN  ==  3) && 
                          (EN  ==  4) && (AL  ==  5) && (NSM ==  6) && (CS  ==  7) && (ES  ==  8) && 
                          (ET  ==  9) && (BN  == 10) && (S   == 11) && (WS  == 12) && (B   == 13) && 
                          (RLO == 14) && (RLE == 15) && (LRO == 16) && (LRE == 17) && (PDF == 18));

    int       level = nBaseEmbeddingLevel;
    WeakState weakState = (nBaseEmbeddingLevel & 1) ? xr : xl;
    size_t    nRunLength = 0;
    BidiClass bidiClass;
    size_t    i;

    for(i = 0; i < count; i++)
    {
        // We expect mBidiClass to be one of: ON, L, R, AN, EN, AL, NSM, CS, ES, ET, BN.
        EA_ASSERT(pAnalysisInfoArray[i].mBidiClass <= kBidiClassBN); 

        // Ignore boundary neutrals
        if(pAnalysisInfoArray[i].mBidiClass == kBidiClassBN)
        {
            // must flatten levels unless at a level change;
            pAnalysisInfoArray[i].mnBidiLevel = level;

            // Look ahead for level changes.
            if(((i + 1) == count) && (level != nBaseEmbeddingLevel))
            {
                // Need to fixup last kBidiClassBN before end of the loop, 
                // since its fix-upped value will be needed below the assert.
                pAnalysisInfoArray[i].mBidiClass = GetEmbeddingDirection(level);
            } 
            else if(((i + 1) < count) && (level != pAnalysisInfoArray[i + 1].mnBidiLevel) && 
                     (pAnalysisInfoArray[i + 1].mBidiClass != kBidiClassBN))
            {
                // Fixup the last kBidiClassBN in front / after a level 
                // run to make it act like the SOR/EOR in rule X10.
                int newLevel = pAnalysisInfoArray[i + 1].mnBidiLevel;

                if(level > newLevel)
                    newLevel = level;

                pAnalysisInfoArray[i].mnBidiLevel = newLevel;

                // Must match assigned level.
                pAnalysisInfoArray[i].mBidiClass = GetEmbeddingDirection(newLevel);
                level = pAnalysisInfoArray[i + 1].mnBidiLevel;
            }
            else
            {
                // Don't interrupt runs
                if(nRunLength) 
                    nRunLength++;

                continue;
            }
        }

        // We expect mBidiClass to be one of: ON, L, R, AN, EN, AL, NSM, CS, ES, ET, BN.
        EA_ASSERT(pAnalysisInfoArray[i].mBidiClass <= kBidiClassBN); 
        bidiClass = pAnalysisInfoArray[i].mBidiClass;

        // Set the directionality for deferred runs.
        const WeakStateAction weakStateAction = gWeakStateActionTable[weakState][bidiClass];
        const BidiClass       clsRun          = GetDeferredType(weakStateAction);

        if((uint32_t)clsRun != XX)
        {
            SetBidiClass(pAnalysisInfoArray + (i - nRunLength), nRunLength, clsRun);
            nRunLength = 0;
        }

        // Resolve the directionality class at the current location
        BidiClass clsNew = GetResolvedType(weakStateAction);

        if((uint32_t)clsNew != XX)
            pAnalysisInfoArray[i].mBidiClass = clsNew;

        // Increment a deferred run.
        if(IX & weakStateAction)
            nRunLength++;

        weakState = gWeakStateTable[weakState][bidiClass];
    }
    
    // Resolve any deferred runs. Use the direction of the current 
    // level to emulate PDF (pop directional format).
    bidiClass = GetEmbeddingDirection(level);

    // Resolve the directionality for deferred runs.
    const WeakStateAction weakStateAction = gWeakStateActionTable[weakState][bidiClass];
    const BidiClass       clsRun          = GetDeferredType(weakStateAction);

    if((uint32_t)clsRun != XX) 
        SetBidiClass(pAnalysisInfoArray + (i - nRunLength), nRunLength, clsRun);
}

namespace
{
    enum NeutralState
    {
        r,      // R and characters resolved to R
        l,      // L and characters resolved to L
        rn,     // N preceded by right
        ln,     // N preceded by left
        a,      // AN preceded by left (the abbrev 'la' is used up above)
        na,     // N preceeded by a
    };

    enum NeutralStateAction
    {
        ns0 =  0,           // Placeholder for unused actions.
        nL  =  L,           // Resolve EN to L
        En  =  3 << 4,      // Resolve neutrals run to embedding level direction
        Rn  =  R << 4,      // Resolve neutrals run to strong right
        Ln  =  L << 4,      // Resolved neutrals run to strong left
        In  = (1 << 8),     // Increment count of deferred neutrals
        LnL = (1 << 4) + L, // Set run and EN to L
    };

    const NeutralState gNeutralStateTable[6][5] =
    {
        //  N, L,  R,  AN, EN = bidiClass
                               // state =   
        { rn, l,  r,  r,  r }, // r   right                                        
        { ln, l,  r,  a,  l }, // l   left                                      
                                                                              
        { rn, l,  r,  r,  r }, // rn  N preceded by right                       
        { ln, l,  r,  a,  l }, // ln  N preceded by left                        
                                                                            
        { na, l,  r,  a,  l }, // a  AN preceded by left                       
        { na, l,  r,  a,  l }  // na  N preceded by la                      
    };

    // By rule W7, whenever a EN is dominated by an L (including start 
    // of run with embedding direction = L) it is resolved to, and further  
    // treated as L. This leads to the need for 'a' and 'na' states.

    const NeutralStateAction gNeutralStateActionTable[6][5] =                   
    {
      // N,   L,   R,  AN,  EN = bidiClass
                                     // state =                      
        { In, ns0, ns0, ns0, ns0 },  // r    right                               
        { In, ns0, ns0, ns0,  nL },  // l    left
                   
        { In,  En,  Rn,  Rn,  Rn },  // rn   N preceded by right                           
        { In,  Ln,  En,  En, LnL },  // ln   N preceded by left                            
                                             
        { In, ns0, ns0,  ns0, nL },  // a   AN preceded by left
        { In,  En,  Rn,   Rn, En }   // na   N  preceded by a     
    };

    BidiClass GetDeferredNeutrals(NeutralStateAction action, int level)
    {
        const BidiClass bidiClass = (BidiClass)((action >> 4) & 0xf);

        if(bidiClass == (En >> 4))
            return GetEmbeddingDirection(level);

        return bidiClass;
    }

    BidiClass GetResolvedNeutrals(NeutralStateAction action)
    {
        const BidiClass bidiClass = (BidiClass)(action & 0xf);

        // It's mathematically impossible for the following to happen, since In is greater than 0xf.
        //if((uint32_t)bidiClass == In)
        //    return kBidiClassON;

        return bidiClass;
    }

} // namespace

void BidiResolveNeutral(int nBaseEmbeddingLevel, AnalysisInfo* pAnalysisInfoArray, size_t count)
{   
    int          level = nBaseEmbeddingLevel;
    NeutralState neutralState = (nBaseEmbeddingLevel & 1) ? r : l;
    size_t       nRunLength = 0;
    BidiClass    bidiClass;
    size_t       i;

    for(i = 0; i < count; i++)
    {
        // Ignore boundary neutrals.
        if(pAnalysisInfoArray[i].mBidiClass == BN)
        {
            // Include in the count for a deferred run.
            if(nRunLength)
                nRunLength++;

            // Skip any further processing.
            continue;
        }

        EA_ASSERT(pAnalysisInfoArray[i].mBidiClass <= kBidiClassEN); // Only ON, L, R, AN, EN are allowed.
        bidiClass = pAnalysisInfoArray[i].mBidiClass;

        const NeutralStateAction neutralStateAction = gNeutralStateActionTable[neutralState][bidiClass];

        // resolve the directionality for deferred runs
        const BidiClass clsRun = GetDeferredNeutrals(neutralStateAction, level);

        if(clsRun != N)
        {
            SetBidiClass(pAnalysisInfoArray + (i - nRunLength), nRunLength, clsRun);
            nRunLength = 0;
        }

        // Resolve the directionality class at the current location.
        const BidiClass clsNew = GetResolvedNeutrals(neutralStateAction);

        if(clsNew != N)
            pAnalysisInfoArray[i].mBidiClass = clsNew;

        if(In & neutralStateAction)
            nRunLength++;

        neutralState = gNeutralStateTable[neutralState][bidiClass];
        level = pAnalysisInfoArray[i].mnBidiLevel;
    }
    
    // Resolve any deferred runs
    bidiClass = GetEmbeddingDirection(level); // eor has type of current level

    // Resolve the directionality for deferred runs.
    const BidiClass clsRun = GetDeferredNeutrals(gNeutralStateActionTable[neutralState][bidiClass], level);

    if(clsRun != N) 
        SetBidiClass(pAnalysisInfoArray + (i - nRunLength), nRunLength, clsRun);
}

namespace
{
    const int gAddLevelTable[2][4] =
    {
       // L,  R, AN, EN = BidiClass 
        { 0,  1,  2,  2 }, // level == even
        { 1,  0,  1,  1 }  // level == odd
    };
}

///////////////////////////////////////////////////////////////////////////////
// BidiResolveImplicit
//
void BidiResolveImplicit(AnalysisInfo* pAnalysisInfoArray, size_t count)
{
    for(size_t i = 0; i < count; i++)
    {
        // We cannot resolve kBidiClassBN here, since some kBidiClassBN chars
        // were resolved to strong types in BidiResolveWeak. To remove these 
        // we need the original BidiClass types for the chars.

        if(pAnalysisInfoArray[i].mBidiClass != kBidiClassBN)
        {
            EA_ASSERT((pAnalysisInfoArray[i].mBidiClass > 0) && (pAnalysisInfoArray[i].mBidiClass < 5));

            const int levelAddition = gAddLevelTable[pAnalysisInfoArray[i].mnBidiLevel & 1][pAnalysisInfoArray[i].mBidiClass - 1];

            pAnalysisInfoArray[i].mnBidiLevel += levelAddition;
        }
    }
}

///////////////////////////////////////////////////////////////////////////////
// Bidi
//
void Bidi(int nBaseEmbeddingLevel, const Char* pText, AnalysisInfo* pAnalysisInfoArray, size_t count)
{
    #if EATEXT_BIDI_SUPPORTED
        const bool bRTLPresent = BidiClassify(pText, pAnalysisInfoArray, count);

        if(bRTLPresent) // For all but Hebrew and Arabic script, bRTLPresent will almost always be false.
        {
            BidiResolveExplicit(nBaseEmbeddingLevel, pAnalysisInfoArray, count);
            BidiResolveWeak    (nBaseEmbeddingLevel, pAnalysisInfoArray, count);
            BidiResolveNeutral (nBaseEmbeddingLevel, pAnalysisInfoArray, count);
            BidiResolveImplicit(                     pAnalysisInfoArray, count);
        }
    #else
        (void)nBaseEmbeddingLevel; (void)pText;

        for(const AnalysisInfo* const pEnd = pAnalysisInfoArray + count; pAnalysisInfoArray < pEnd; ++pAnalysisInfoArray)
        {
            pAnalysisInfoArray->mBidiClass  = kBidiClassL;
            pAnalysisInfoArray->mnBidiLevel = 0;
        }
    #endif
}

} // namespace Text

} // namespace EA

// Undefine the above definitions
#undef N
#undef ON
#undef L  
#undef R  
#undef AN 
#undef EN 
#undef AL 
#undef NSM
#undef CS 
#undef ES 
#undef ET 
#undef BN 
#undef S  
#undef WS 
#undef B  
#undef RLO  
#undef RLE  
#undef LRO
#undef LRE
#undef PDF

/////////////////////////////////////////////////////////////////////////////
// EATextBitmap.cpp
// By Paul Pedriana - 2007
/////////////////////////////////////////////////////////////////////////////

#include <EAText/EATextConfig.h>
#include <EAText/EAText.h>
#include <EAText/internal/EATextBitmap.h>
#include <coreallocator/icoreallocator_interface.h>
#include <EASTL/algorithm.h>
#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include EA_ASSERT_HEADER

namespace EA
{

namespace Text
{

namespace Internal
{
    template <typename T>
    inline void swap(T& a, T& b)
    {
        T temp(a);
        a = b;
        b = temp;
    }
}

///////////////////////////////////////////////////////////////////////////////
// Bitmap32
///////////////////////////////////////////////////////////////////////////////

Bitmap32::Bitmap32(Allocator::ICoreAllocator* pCoreAllocator, int w, int h)
  : mpData(NULL),
    mnWidth(w),
    mnHeight(h),
    mnStride(w),
    mnCapacity(0),
    mpCoreAllocator(pCoreAllocator ? pCoreAllocator : EA::Text::GetAllocator())
{
    Init(w, h);
}

bool Bitmap32::Init(int w, int h)
{
    Shutdown();
    return SetSize(w, h);
}

void Bitmap32::Acquire(Pixel* pData, int w, int h, int stride)
{
    mpData          = pData;
    mnWidth         = w;
    mnHeight        = h;
    mnStride        = stride;
    mnCapacity      = w * h;
    mpCoreAllocator = NULL;
}

Bitmap32::Pixel Bitmap32::GetPixelClamped(int x, int y) const
{
    if(x < 0)
        x = 0;
    else if(x >= mnWidth)
        x = mnWidth - 1;

    if(y < 0)
        y = 0;
    else if (y >= mnHeight)
        y = mnHeight - 1;

    return mpData[(y * mnWidth) + x];
}

Bitmap32::Pixel Bitmap32::GetPixelClamped(int x, int y, Pixel cOutOfBounds) const
{
    if((x >= 0) && (y >= 0) && (x < mnWidth) && (y < mnHeight))
        return mpData[(y * mnWidth) + x];
    return cOutOfBounds;
}

void Bitmap32::Blit(const Pixel* pSourceBitmap, int sourceX, int sourceY, int width, int height, int sourceStride, int destX, int destY)
{
    EA_ASSERT((sourceX >= 0) && (sourceY >= 0) && (destX >= 0) && (destY >= 0) && ((destX + width) <= mnWidth) && ((destY + height) <= mnHeight));

    for(int sx = sourceX, sxEnd = sourceX + width, dx = destX; sx < sxEnd; sx++, dx++)
    {
        for(int sy = sourceY, syEnd = sourceY + height, dy = destY; sy < syEnd; sy++, dy++)
        {
            Pixel c = pSourceBitmap[(sy * (sourceStride / sizeof(Pixel))) + sx];
            mpData[(dy * (mnStride / sizeof(Pixel))) + dx] = c;
        }
    }
}

void Bitmap32::Clear()
{
    Pixel* pDstRow = mpData;

    for(int y = 0; y < mnHeight; y++)
    {
        memset(pDstRow, 0, mnWidth * sizeof(Pixel));
        pDstRow += mnStride / sizeof(Pixel);
    }
}

void Bitmap32::Fill(Pixel c)
{
    for(int y = 0; y < mnHeight; y++)
    {
        for(int x = 0; x < mnWidth; x++)
            mpData[(y * (mnStride / sizeof(Pixel))) + x] = c;
    }
}

void Bitmap32::TransferFrom(Bitmap32* pSourceBitmap)
{
    Shutdown();

    mpData   = pSourceBitmap->mpData;
    mnWidth  = pSourceBitmap->mnWidth;
    mnHeight = pSourceBitmap->mnHeight;
    mnStride = pSourceBitmap->mnStride;

    pSourceBitmap->mpData   = NULL;
    pSourceBitmap->mnWidth  = 0;
    pSourceBitmap->mnHeight = 0;
    pSourceBitmap->mnStride = 0;
}

void Bitmap32::Swap(Bitmap32* pSourceBitmap)
{
    Internal::swap(mpData,   pSourceBitmap->mpData);
    Internal::swap(mnWidth,  pSourceBitmap->mnWidth);
    Internal::swap(mnHeight, pSourceBitmap->mnHeight);
    Internal::swap(mnStride, pSourceBitmap->mnStride);
}

#if EATEXT_DEBUG
    bool Bitmap32::WritePPMFile(const char* pPath, Pixel d)
    {
        // See http://netpbm.sourceforge.net/doc/ppm.html
        // PPM supports alpha somehow, but it's not well documented.

        FILE* const fp = fopen(pPath, "w");

        if(fp)
        {
            fprintf(fp, "P3\n");
            fprintf(fp, "# %s\n", pPath);
            fprintf(fp, "%d %d\n", mnWidth, mnHeight);
            fprintf(fp, "%d\n", 255);

            for(int y = 0; y < mnHeight; y++)
            {
                for(int x = 0; x < mnWidth; x++)
                {
                    const Pixel s = GetPixel(x, y);

                    if((s >> 24) == 0x00) // If source is transparent (which will often be so)...
                    {
                        const int32_t r = ((d >> 16) & 0xff);
                        const int32_t g = ((d >>  8) & 0xff);
                        const int32_t b = ((d >>  0) & 0xff);

                        fprintf(fp, "%03d %03d %03d \t", (int)r, (int)g, (int)b);
                    }
                    else
                    {
                        const float sa = ((s >> 24) & 0xff) / 255.f;
                        const float sr = ((s >> 16) & 0xff) / 255.f;
                        const float sg = ((s >>  8) & 0xff) / 255.f;
                        const float sb = ((s >>  0) & 0xff) / 255.f;

                        const float dr = ((d >> 16) & 0xff) / 255.f;
                        const float dg = ((d >>  8) & 0xff) / 255.f;
                        const float db = ((d >>  0) & 0xff) / 255.f;

                        const int32_t r = (int32_t)(255 * ((dr * (1.f - sa)) + (sr * sa)));
                        const int32_t g = (int32_t)(255 * ((dg * (1.f - sa)) + (sg * sa)));
                        const int32_t b = (int32_t)(255 * ((db * (1.f - sa)) + (sb * sa)));

                        fprintf(fp, "%03d %03d %03d \t", (int)r, (int)g, (int)b);
                    }
                }

                fprintf(fp, "\n");
            }

            fprintf(fp, "\n");
            fclose(fp);

            return true;
        }

        return false;
    }
#endif

///////////////////////////////////////////////////////////////////////////////
// Bitmap8
///////////////////////////////////////////////////////////////////////////////

Bitmap8::Bitmap8(Allocator::ICoreAllocator* pCoreAllocator, int w, int h)
  : mpData(NULL),
    mnWidth(w),
    mnHeight(h),
    mnStride(w),
    mnCapacity(0),
    mpCoreAllocator(pCoreAllocator ? pCoreAllocator : EA::Text::GetAllocator())
{
    Init(w, h);
}

bool Bitmap8::Init(int w, int h)
{
    Shutdown();
    return SetSize(w, h);
}

void Bitmap8::Acquire(Pixel* pData, int w, int h, int stride)
{
    mpData          = pData;
    mnWidth         = w;
    mnHeight        = h;
    mnStride        = stride;
    mnCapacity      = w * h;
    mpCoreAllocator = NULL;
}

Bitmap8::Pixel Bitmap8::GetPixelClamped(int x, int y, Pixel cOutOfBounds) const
{
    if((x >= 0) && (y >= 0) && (x < mnWidth) && (y < mnHeight))
        return mpData[(y * mnWidth) + x];
    return cOutOfBounds;
}

void Bitmap8::Blit(const Pixel* pSourceBitmap, int sourceX, int sourceY, int width, int height, int sourceStride, int destX, int destY)
{
    EA_ASSERT((sourceX >= 0) && (sourceY >= 0) && (destX >= 0) && (destY >= 0) && ((destX + width) <= mnWidth) && ((destY + height) <= mnHeight));

    const Pixel* pSrcRow     = pSourceBitmap + (sourceY * sourceStride) + sourceX;
    const Pixel* pSrcRowEnd  = pSrcRow + (height * sourceStride);
          Pixel* pDestRow    = mpData + (destY * mnStride) + destX;

    while(pSrcRow < pSrcRowEnd)
    {
        memcpy(pDestRow, pSrcRow, width * sizeof(Pixel));
        pSrcRow += (sourceStride / sizeof(Pixel));
    }
}

void Bitmap8::Blit1BPP(const uint8_t* pSourceBitmap, int sourceX, int sourceY, int width, int height, int sourceStride, int destX, int destY)
{
    (void)sourceX; (void)sourceY;
    EA_ASSERT((sourceX >= 0) && (sourceY >= 0) && (destX >= 0) && (destY >= 0) && ((destX + width) <= mnWidth) && ((destY + height) <= mnHeight));

    const uint8_t* pSrc8Row         = pSourceBitmap;
    const uint8_t* pSrc8RowEnd      = pSourceBitmap + (height * sourceStride);
    uint8_t*       pDest8Row        = mpData + (destY * mnWidth) + destX;

    while(pSrc8Row < pSrc8RowEnd)
    {
        const uint8_t*  pSrc8       = pSrc8Row;
        uint8_t*        pDest8      = pDest8Row;
        const uint8_t*  pDest8End   = pDest8 + width;
        uint32_t        nSourceMask = 0x00000080;

        while(pDest8 < pDest8End)
        {
            if(*pSrc8 & nSourceMask)
                *pDest8 = 255;

            if((nSourceMask >>= 1) == 0)
            {
                ++pSrc8;
                nSourceMask = 0x00000080;
            }

            ++pDest8;
        }

        pSrc8Row  += sourceStride;
        pDest8Row += mnStride;
    }
}

void Bitmap8::Clear()
{
    Pixel* pDstRow = mpData;

    for(int y = 0; y < mnHeight; y++)
    {
        memset(pDstRow, 0, mnWidth * sizeof(Pixel));
        pDstRow += mnStride / sizeof(Pixel);
    }
}

void Bitmap8::Fill(Pixel c)
{
    for(int y = 0; y < mnHeight; y++)
    {
        for(int x = 0; x < mnWidth; x++)
            mpData[(y * (mnStride / sizeof(Pixel))) + x] = c;
    }
}

void Bitmap8::CopyFrom(const Bitmap8* pBitmap8)
{
    EA_ASSERT((mnWidth  == pBitmap8->mnWidth) && 
              (mnHeight == pBitmap8->mnHeight));

    const Pixel* pSrcRow = pBitmap8->mpData;
          Pixel* pDstRow = mpData;

    for(int y = 0; y < mnHeight; y++)
    {
        memcpy(pDstRow, pSrcRow, mnWidth * sizeof(Pixel));
        pSrcRow += pBitmap8->mnStride / sizeof(Pixel);
        pDstRow += mnStride / sizeof(Pixel);
    }
}

#if EATEXT_DEBUG
    bool Bitmap8::WritePPMFile(const char* pPath, Pixel /*d*/)
    {
        // See http://netpbm.sourceforge.net/doc/ppm.html
        // PPM supports alpha somehow, but it's not well documented.

        FILE* const fp = fopen(pPath, "w");

        if(fp)
        {
            fprintf(fp, "P3\n");
            fprintf(fp, "# %s\n", pPath);
            fprintf(fp, "%d %d\n", mnWidth, mnHeight);
            fprintf(fp, "%d\n", 255);

            for(int y = 0; y < mnHeight; y++)
            {
                for(int x = 0; x < mnWidth; x++)
                {
                    const Pixel s = GetPixel(x, y);
                    fprintf(fp, "%03d %03d %03d \t", (int)s, (int)s, (int)s);
                }

                fprintf(fp, "\n");
            }

            fprintf(fp, "\n");
            fclose(fp);

            return true;
        }

        return false;
    }
#endif

#if 0
/*
///////////////////////////////////////////////////////////////////////////////
// ColorARGB8
///////////////////////////////////////////////////////////////////////////////

namespace ColorARGB8
{
    /// Colors are represented as a Pixel
    typedef Pixel color_t;

    //////////////////////////////////////////////////////////////////////////
    /// Pack values A, R, G and B into a 32-bit color
    inline color_t PackARGB( uint8_t a, uint8_t r, uint8_t g, uint8_t b ) {
        return color_t((a << 24) | (r << 16) | (g << 8) | b);
    }

    //////////////////////////////////////////////////////////////////////////
    /// Pack values A, R, G and B into a 32-bit color.
    inline color_t PackARGB( int32_t a, int32_t r, int32_t g, int32_t b ) {
        return color_t(((a & 0x00ff) << 24) | ((r & 0x00ff) << 16) | ((g & 0x00ff) << 8) | (b & 0x00ff));
    }

    //////////////////////////////////////////////////////////////////////////
    /// Pack values A, R, G and B into a 32-bit color
    inline color_t PackARGB( float a, float r, float g, float b ) {
        return PackARGB( int32_t( a * 255.0f ),
                         int32_t( r * 255.0f ),
                         int32_t( g * 255.0f ),
                         int32_t( b * 255.0f ) );
    }

    //////////////////////////////////////////////////////////////////////////
    /// Generate a color from hue, saturation and value
    color_t PackAHSV(float_t alpha, float_t hue, float_t saturation, float_t value);

    //////////////////////////////////////////////////////////////////////////
    /// Unpack just the Alpha component of a color
    inline uint8_t UnpackA( color_t color ) {
        return (uint8_t)(color >> 24);
    }

    //////////////////////////////////////////////////////////////////////////
    /// Unpack just the Red component of a color
    inline uint8_t UnpackR( color_t color ) {
        return (uint8_t)(color >> 16);
    }

    //////////////////////////////////////////////////////////////////////////
    /// Unpack just the Green component of a color
    inline uint8_t UnpackG( color_t color ) {
        return (uint8_t)(color >> 8);
    }

    //////////////////////////////////////////////////////////////////////////
    /// Unpack just the Blue component of a color
    inline uint8_t UnpackB( color_t color ) {
        return (uint8_t)color;
    }

    //////////////////////////////////////////////////////////////////////////
    /// Unpack just the Alpha component of a color
    inline float UnpackAf( color_t color ) {
        return (float)(UnpackA(color) * 1.0f/255.0f);
    }

    //////////////////////////////////////////////////////////////////////////
    /// Unpack just the Red component of a color
    inline float UnpackRf( color_t color ) {
        return (float)(UnpackR(color) * 1.0f/255.0f);
    }

    //////////////////////////////////////////////////////////////////////////
    /// Unpack just the Green component of a color
    inline float UnpackGf( color_t color ) {
        return (float)(UnpackG(color) * 1.0f/255.0f);
    }

    //////////////////////////////////////////////////////////////////////////
    /// Unpack just the Blue component of a color
    inline float UnpackBf( color_t color ) {
        return (float)(UnpackB(color) * 1.0f/255.0f);
    }

    //////////////////////////////////////////////////////////////////////////
    /// Convert ARGB to RGBA
    inline color_t ARGBToRGBA( color_t color ) {
        return (color << 8) | (color >> 24);
    }

    //////////////////////////////////////////////////////////////////////////
    /// Conver RGBA to ARGB
    inline color_t RGBAToARGB( color_t color ) 
    {
        return (color >> 8) | (color << 24);
    }

    //////////////////////////////////////////////////////////////////////////
    // Add
    inline color_t Add( color_t x, color_t y )
    {
        // rgb components are saturated, a wraps around.
        Pixel c = (x & 0xfefefefe) + (y & 0xfefefefe);
        return (c | ((c & 0x01010101) - ((c & 0x01010101) >> 8)));
    }

    //////////////////////////////////////////////////////////////////////////
    // Multiply
    inline color_t Multiply(color_t x, color_t y )
    {
        ////////////////////////////////////////////////////////
        // Reference implementation:
        //
        // Pixel a = (Pixel)(((((x >> 24) & 0xff) / 255.f) * (((y >> 24) & 0xff) / 255.f)) * 255.f);
        // Pixel r = (Pixel)(((((x >> 16) & 0xff) / 255.f) * (((y >> 16) & 0xff) / 255.f)) * 255.f);
        // Pixel g = (Pixel)(((((x >>  8) & 0xff) / 255.f) * (((y >>  8) & 0xff) / 255.f)) * 255.f);
        // Pixel b = (Pixel)(((((x >>  0) & 0xff) / 255.f) * (((y >>  0) & 0xff) / 255.f)) * 255.f);
        // 
        // return (a << 24) | (r << 16) | (g << 8) | b;
        ////////////////////////////////////////////////////////

        // The following could likely be done better with VMX instructions 
        // on processors that support such instructions. 

        Pixel a = ((x >> 24) * (y >> 24)) + 1;   // Multiply x alpha * y alpha
        a = ((a + (a >> 8)) >> 8);                  // Divide by 255

        Pixel r = (((x & 0x00ff0000) >> 16) * (y & 0x00ff0000)) + 0x00010000;
        r = ((r + (r >> 8)) >> 8) & 0x00ff0000;

        Pixel g = (((x & 0x0000ff00) >> 8) * (y & 0x0000ff00)) + 0x00000100;
        g = ((g + (g >> 8)) >> 8) & 0x0000ff00;

        Pixel b = (x & 0xff) * (y & 0xff) + 1;
        b = ((b + (b >> 8)) >> 8);

        return (a << 24) | r | g | b;
    }

    //////////////////////////////////////////////////////////////////////////
    /// Average
    /// Returns the average of the two colors calculated per channel:
    /// ((a.c + b.c) / 2), where [0, 255] is treated as [0,1].
    inline color_t Average( color_t x, color_t y ) 
    {
        Pixel vx = x & 0x00ff00ff;
        Pixel rb = vx + ((((y & 0x00ff00ff) - vx) * 127) >> 8) & 0x00ff00ff;
        vx = x & 0xff00ff00;
        return (rb | (vx + ((((y >> 8) & 0x00ff00ff) - (vx >> 8))) & 0xff00ff00));
    }

    //////////////////////////////////////////////////////////////////////////
    /// Interpolate between two colors, using a floating interpolation parameter
    inline color_t Lerp( color_t x, color_t y, float fParam )
    {
        // To do: Make a more efficient version of this.
        return PackARGB(
            (uint8_t)(UnpackA( x ) + uint8_t(((int32_t)UnpackA( y ) - (int32_t)UnpackA( x )) * fParam)),
            (uint8_t)(UnpackR( x ) + uint8_t(((int32_t)UnpackR( y ) - (int32_t)UnpackR( x )) * fParam)),
            (uint8_t)(UnpackG( x ) + uint8_t(((int32_t)UnpackG( y ) - (int32_t)UnpackG( x )) * fParam)),
            (uint8_t)(UnpackB( x ) + uint8_t(((int32_t)UnpackB( y ) - (int32_t)UnpackB( x )) * fParam)) );
    }

    //////////////////////////////////////////////////////////////////////////
    /// Interpolate between two colors, using a ratio of integers interpolation parameter
    inline color_t Lerp( color_t x, color_t y, int32_t nNumerator, int32_t nDenominator ) 
    {
        // To do: Make a more efficient version of this.
        return PackARGB(
            (uint8_t)(UnpackA( x ) + uint8_t((int32_t)UnpackA( y ) - (int32_t)UnpackA( x )) * nNumerator / nDenominator),
            (uint8_t)(UnpackR( x ) + uint8_t((int32_t)UnpackR( y ) - (int32_t)UnpackR( x )) * nNumerator / nDenominator),
            (uint8_t)(UnpackG( x ) + uint8_t((int32_t)UnpackG( y ) - (int32_t)UnpackG( x )) * nNumerator / nDenominator),
            (uint8_t)(UnpackB( x ) + uint8_t((int32_t)UnpackB( y ) - (int32_t)UnpackB( x )) * nNumerator / nDenominator) );
    }

    //////////////////////////////////////////////////////////////////////////
    /// Combine color x with color y, using x's alpha
    inline color_t AlphaCombine( color_t x, color_t y )
    {
        uint8_t alpha = UnpackA( x );
        return PackARGB(
            UnpackA( y ),
            uint8_t(UnpackR( y ) + ((int32_t)UnpackR( x ) - (int32_t)UnpackR( y )) * alpha / 255),
            uint8_t(UnpackG( y ) + ((int32_t)UnpackG( x ) - (int32_t)UnpackG( y )) * alpha / 255),
            uint8_t(UnpackB( y ) + ((int32_t)UnpackB( x ) - (int32_t)UnpackB( y )) * alpha / 255) );
    }

    //////////////////////////////////////////////////////////////////////////
    /// Return the 'lightness' (as defined by the HLS color space) of this color.
    /// This is defined as the average of the largest and smallest color component.
    inline float Lightness( color_t color ) {
        float r = (float)UnpackR( color ) * (1.0f/255.0f);
        float g = (float)UnpackG( color ) * (1.0f/255.0f);
        float b = (float)UnpackB( color ) * (1.0f/255.0f);
        float maxcomp = r;
        float mincomp = r;

        if (g > maxcomp) maxcomp = g;
        else if (g < mincomp) mincomp = g;

        if (b > maxcomp) maxcomp = b;
        else if (b < mincomp) mincomp = b;

        return (maxcomp - mincomp) * 0.5f;
    }

    //////////////////////////////////////////////////////////////////////////
    /// Lighten a color. Does not affect alpha.
    inline color_t Lighten( color_t color, float fParam ) 
    {
        return Lerp( color, color | 0x00ffffff, fParam );
    }

    //////////////////////////////////////////////////////////////////////////
    /// Darken a color. Does not affect alpha.
    //////////////////////////////////////////////////////////////////////////
    inline color_t Darken( color_t color, float fParam ) 
    {
        return Lerp( color, color & 0xff000000, fParam );
    }

} // namespace ColorARGB8

*/
#endif

} // namespace Text

} // namespace EA

///////////////////////////////////////////////////////////////////////////////
// EATextOpenType.cpp
//
// Written and maintained by Paul Pedriana.
//
///////////////////////////////////////////////////////////////////////////////

#include <EAText/internal/EATextOpenType.h>
#include <EAText/internal/EAStackAllocatorNew.h>
#include <EAText/internal/EATextCoreAllocatorNew.h>
#include <EAText/internal/EATextCoreAllocatorStack.h>
#include <coreallocator/icoreallocator_interface.h>
#include <EAIO/EAStreamAdapter.h>
#include <EASTL/fixed_vector.h>
#include <string.h>
#include EA_ASSERT_HEADER

namespace EA
{

namespace Text
{

typedef eastl::fixed_vector<uint16_t, 1024, true> GlyphBuffer;
typedef eastl::fixed_vector<uint16_t, 1024, true> OffsetBuffer;

// kOTFTableTypeNames
//
// This must match the order of values in enum OTFTableType.
//
const char* kOTFTableTypeNames[kOTFTableTypeCount] = 
{
    "head", "name", "GDEF", "GPOS", "GSUB"
};

static inline uint16_t OTFFromBigEndianUint16(uint16_t n16)
{
    #if defined(EA_SYSTEM_LITTLE_ENDIAN)
        n16 = (uint16_t) ((n16 >> 8) | (n16 << 8));
    #endif

    return n16;
}

static inline uint32_t OTFFromBigEndianUint32(uint32_t n32)
{
    #if defined(EA_SYSTEM_LITTLE_ENDIAN)
        n32 = ((n32 >> 24)               |
              ((n32 << 24) & 0xff000000) |
              ((n32 <<  8) & 0x00ff0000) |
              ((n32 >>  8) & 0x0000ff00)); 
    #endif

    return n32;
}

///////////////////////////////////////////////////////////////////////////////
// OTF
//
OTF::OTF(EA::Allocator::ICoreAllocator* pCoreAllocator)
  : mbLoaded(false),
    mpFontStream(NULL),
    mStackAlloctor(),
    mpCoreAllocator(pCoreAllocator ? pCoreAllocator : EA::Text::GetAllocator()),
    mLastError(kOTFErrorNone)
{
    // We can safely do these memsets because all these structs are PODs.
    memset(&mOffsetTable, 0, sizeof(mOffsetTable));
    memset(mTableDirectory, 0, sizeof(mTableDirectory));
    memset(&mHead, 0, sizeof(mHead));
    memset(&mGdef, 0, sizeof(mGdef));
    memset(&mGsub, 0, sizeof(mGsub));
    memset(&mGpos, 0, sizeof(mGpos));
}

///////////////////////////////////////////////////////////////////////////////
// ~OTF
//
OTF::~OTF()
{
    Unload();
}

///////////////////////////////////////////////////////////////////////////////
// SetAllocator
//
void OTF::SetAllocator(EA::Allocator::ICoreAllocator* pCoreAllocator)
{
    mpCoreAllocator = pCoreAllocator;
}

///////////////////////////////////////////////////////////////////////////////
// Load
//
bool OTF::Load(IO::IStream* pFontStream)
{
    if(!mbLoaded)
    {
        // Regardless of the success of this function, we set mbIsLoaded to true.
        mbLoaded = true;

        mStackAlloctor.Init(NULL, 512, Text::StackAllocatorCoreAllocate, Text::StackAllocatorCoreFree, mpCoreAllocator);

        EA_ASSERT(pFontStream);
        mpFontStream = pFontStream;
        mpFontStream->AddRef();

        if(ReadTableDirectory())
        {
            ReadHead();
            ReadName();
            ReadGdef();
            ReadGsub();
            ReadGpos();

            return true;
        }
    }

    return false;
}

///////////////////////////////////////////////////////////////////////////////
// Unload
//
bool OTF::Unload()
{
    if(mpFontStream)
    {
        mpFontStream->Release();
        mpFontStream = NULL;
    }

    // This Reset call will free all the allocations for all the table structs.
    mStackAlloctor.Reset();

    return true;
}

///////////////////////////////////////////////////////////////////////////////
// IsLoaded
//
bool OTF::IsLoaded() const
{
    return mbLoaded;
}

///////////////////////////////////////////////////////////////////////////////
// IsScriptSupported
//
bool OTF::IsScriptSupported(const char* pScript, const char* pLanguage) const
{
    if(mbLoaded)
    {
        const OTFTagStruct tagScript(pScript); // tagScript is a uint32_t version of the name, such as 'arab'.

        if((tagScript == kOTFTag_arab) || (tagScript == kOTFTag_deva))
        {
            // Arabic text layout requires OpenType glyph substitution. You cannot 
            // in any practicality draw Arabic text correctly without substitution
            // information. We assume that if any substitution records exist for 
            // Arabic script then Arabic script is supported. Ditto for Devanagari.
            const OTFTagStruct tagLanguage(pLanguage ? OTFTagStruct(pLanguage) : kOTFTag_0000);

            const OTFLangSys* const pLangSys = mGsub.mScriptList.GetLangSys(tagScript, tagLanguage, true);

            return (pLangSys != NULL);
        }

        // Other scripts don't actually require OpenType information to work. 
        // So we return true regardless of the presence and nature of any 
        // OpenType information in this font.
        return true;
    }

    return false;
}

///////////////////////////////////////////////////////////////////////////////
// ReadUint16
//
bool OTF::ReadUint16(uint16_t& value)
{
    return IO::ReadUint16(mpFontStream, value, IO::kEndianBig);
}

///////////////////////////////////////////////////////////////////////////////
// ReadUint16
//
bool OTF::ReadUint16(uint16_t* pValueArray, IO::size_type count)
{
    return IO::ReadUint16(mpFontStream, pValueArray, count, IO::kEndianBig);
}

///////////////////////////////////////////////////////////////////////////////
// ReadUint32
//
bool OTF::ReadUint32(uint32_t& value)
{
    return IO::ReadUint32(mpFontStream, value, IO::kEndianBig);
}

///////////////////////////////////////////////////////////////////////////////
// ReadUint32
//
bool OTF::ReadUint32(uint32_t* pValueArray, IO::size_type count)
{
    return IO::ReadUint32(mpFontStream, pValueArray, count, IO::kEndianBig);
}

///////////////////////////////////////////////////////////////////////////////
// GetTableDirectoryEntry
//
OTFTableDirectoryEntry* OTF::GetTableDirectoryEntry(const char* pType)
{
    // To consider: There ought to be a faster way to do this.
    const OTFTagStruct t(pType);

    for(size_t i = 0; i < kOTFTableTypeCount; i++)
    {
        if(mTableDirectory[i].mTag == t)
            return &mTableDirectory[i];
    }

    return NULL;
}

///////////////////////////////////////////////////////////////////////////////
// ReadTableDirectory
//
bool OTF::ReadTableDirectory()
{
    mpFontStream->SetPosition(0);

    IO::size_type count = mpFontStream->Read(&mOffsetTable, sizeof(mOffsetTable));

    if(count == sizeof(mOffsetTable))
    {
        mOffsetTable.mSfntVersion.mValue32 = OTFFromBigEndianUint32(mOffsetTable.mSfntVersion.mValue32);
        //EA_ASSERT(mOffsetTable.mSfntVersion.mValue32 == 0x00010000);

        if(mOffsetTable.mSfntVersion.mValue32 == 0x00010000)
        {
            mOffsetTable.mTableCount = OTFFromBigEndianUint16(mOffsetTable.mTableCount);
            memset(mTableDirectory, 0, sizeof(mTableDirectory));

            // Go through all tables directory entries and collect the ones we are interested in.
            for(size_t i = 0; i < mOffsetTable.mTableCount; i++)
            {
                OTFTableDirectoryEntry temp;
                mpFontStream->Read(&temp, sizeof(temp));
                temp.mTag.mOTFTag = OTFFromBigEndianUint32(temp.mTag.mOTFTag);

                for(size_t k = 0; k < kOTFTableTypeCount; ++k)
                {
                    if(temp.mTag == kOTFTableTypeNames[k]) // kOTFTableTypeNames is an array of "head", "name", "GPOS", etc.
                    {
                        temp.mCheckSum = OTFFromBigEndianUint32(temp.mCheckSum);
                        temp.mOffset   = OTFFromBigEndianUint32(temp.mOffset);
                        temp.mLength   = OTFFromBigEndianUint32(temp.mLength);

                        mTableDirectory[k] = temp;
                        break;
                    }
                }
            }

            EA_ASSERT(GetTableDirectoryEntry("head"));
            return true;
        }
    }

    return false;
}

///////////////////////////////////////////////////////////////////////////////
// ReadHead
//
bool OTF::ReadHead()
{
    const OTFTableDirectoryEntry& teHead = mTableDirectory[kOTFTableTypeHead];

    EA_ASSERT(teHead.mOffset != 0); // Assert that it is present.
    mpFontStream->SetPosition(teHead.mOffset);
    mpFontStream->Read(&mHead, sizeof(OTFHead));

    mHead.mMagicNumber = OTFFromBigEndianUint32(mHead.mMagicNumber);
    EA_ASSERT(mHead.mMagicNumber == 0x5F0F3CF5);
    if(mHead.mMagicNumber == 0x5F0F3CF5)
    {
        // To consider: Byte-swap the struct values. However, these values may not be important to us.
        return true;
    }

    return false;
}

///////////////////////////////////////////////////////////////////////////////
// ReadName
//
bool OTF::ReadName()
{
    // Currently disabled because we don't use the 'name' record.
    //const OTFTableDirectoryEntry& teName = mTableDirectory[kOTFTableTypeName];
    //EA_ASSERT(teName.mOffset != 0); // Assert that it is present.
    //
    //memset(&mName, 0, sizeof(mName));
    //mpFontStream->SetPosition(teName.mOffset);
    //mpFontStream->Read(&mName, sizeof(OTFName));

    return true;
}

///////////////////////////////////////////////////////////////////////////////
// ReadGdef
//
// See http://www.microsoft.com/typography/otspec/gdef.htm
//
bool OTF::ReadGdef()
{
    const OTFTableDirectoryEntry& teGdef = mTableDirectory[kOTFTableTypeGdef];

    if(teGdef.mOffset) // If this table is present...
    {
        mpFontStream->SetPosition(teGdef.mOffset);
        mpFontStream->Read(&mGdef, sizeof(OTFGdef)); // This is too large of a read.

        if(mGdef.mOffsetGlyphClassDef) // This will usually be valid for complex scripts.
        {
            mGdef.mOffsetGlyphClassDef = OTFFromBigEndianUint16(mGdef.mOffsetGlyphClassDef);
            ReadClassDef(mGdef.mGlyphClassDef, teGdef.mOffset + mGdef.mOffsetGlyphClassDef);
        }

        if(mGdef.mOffsetAttachList) // This isn't very often used.
        {
            mGdef.mOffsetAttachList = OTFFromBigEndianUint16(mGdef.mOffsetAttachList);
            mpFontStream->SetPosition(teGdef.mOffset + mGdef.mOffsetAttachList);

            // We read the coverage offset here, but we don't read mCoverage from that offset until later below.
            // The reason for this delay is that it causes less disk head thrashing.
            ReadUint16(mGdef.mAttachList.mCoverageOffset);

            ReadUint16(mGdef.mAttachList.mGlyphCount);
            EA_ASSERT(mGdef.mAttachList.mGlyphCount < 8192); // Sanity check.

            // Need to read mGdef.mAttachList.mGlyphCount offsets. 
            // Offsets are relative to the beginning of the attach list table (i.e. mGdef.mOffsetAttachList).
            OffsetBuffer offsetBuffer(mGdef.mAttachList.mGlyphCount, 0);
            ReadUint16(&offsetBuffer[0], mGdef.mAttachList.mGlyphCount);

            mGdef.mAttachList.mpAttachPointArray = 
                    EATEXT_SA_NEW_ARRAY(OTFAttachPoint, &mStackAlloctor, mGdef.mAttachList.mGlyphCount);

            for(uint32_t i = 0; i < mGdef.mAttachList.mGlyphCount; i++)
            {
                mpFontStream->SetPosition(teGdef.mOffset + mGdef.mOffsetAttachList + offsetBuffer[i]);

                ReadUint16(mGdef.mAttachList.mpAttachPointArray[i].mPointIndexCount);
                EA_ASSERT(mGdef.mAttachList.mpAttachPointArray[i].mPointIndexCount < 8192); // Sanity check.
                
                mGdef.mAttachList.mpAttachPointArray[i].mPointIndexArray = 
                        EATEXT_SA_NEW_ARRAY(uint16_t, &mStackAlloctor, mGdef.mAttachList.mpAttachPointArray[i].mPointIndexCount);

                ReadUint16(mGdef.mAttachList.mpAttachPointArray[i].mPointIndexArray, 
                            mGdef.mAttachList.mpAttachPointArray[i].mPointIndexCount);
            }

            // We delay this read in order to reduce disk head thrashing. This Coverage data is often after the above data in the file anyway.
            ReadCoverage(mGdef.mAttachList.mCoverage, teGdef.mOffset + mGdef.mOffsetAttachList + mGdef.mAttachList.mCoverageOffset);
        }

        if(mGdef.mOffsetLigCaretList) // This isn't very often used.
        {
            // For now we don't support the ligature caret list.
            //mGdef.mOffsetLigCaretList = OTFFromBigEndianUint16(mGdef.mOffsetLigCaretList);
            memset(&mGdef.mLigatureCaretList, 0, sizeof(mGdef.mLigatureCaretList));
        }

        if(mGdef.mOffsetMarkAttachClassDef) // This isn't very often used.
        {
            mGdef.mOffsetMarkAttachClassDef = OTFFromBigEndianUint16(mGdef.mOffsetMarkAttachClassDef);
            ReadClassDef(mGdef.mMarkAttachClassDef, teGdef.mOffset + mGdef.mOffsetMarkAttachClassDef);
        }

        return true;
    }

    return false;
}

///////////////////////////////////////////////////////////////////////////////
// ReadClassDef
//
// Reads a generic ClassDef.
//
// See http://www.microsoft.com/typography/otspec/chapter2.htm
// A font developer can assign any glyph to any class, each identified with 
// an integer called a class value. A Class Definition table (ClassDef) groups
// glyph indices by class, beginning with Class 1, then Class 2, and so on. 
// All glyphs not assigned to a class fall into Class 0. Within a given class 
// definition table, each glyph in the font belongs to exactly one class.
// 
bool OTF::ReadClassDef(OTFClassDef& classDef, uint32_t fileOffset)
{
    mpFontStream->SetPosition(fileOffset);

    // Read the class format.
    ReadUint16(classDef.mClassFormat); // Usually the format will be 2.

    // Read the class def data.
    if(classDef.mClassFormat == 1)
    {
        ReadUint16(classDef.mFormat.mFormat1.mStartGlyph);
        ReadUint16(classDef.mFormat.mFormat1.mGlyphCount);
        EA_ASSERT(classDef.mFormat.mFormat1.mGlyphCount < 8192); // Sanity check.

        classDef.mFormat.mFormat1.mpClassValueArray = 
                EATEXT_SA_NEW_ARRAY(uint16_t, &mStackAlloctor, classDef.mFormat.mFormat1.mGlyphCount);

        ReadUint16(classDef.mFormat.mFormat1.mpClassValueArray, 
                    classDef.mFormat.mFormat1.mGlyphCount);
    }
    else if(classDef.mClassFormat == 2)
    {
        ReadUint16(classDef.mFormat.mFormat2.mClassRangeCount);
        EA_ASSERT(classDef.mFormat.mFormat2.mClassRangeCount < 8192); // Sanity check.

        classDef.mFormat.mFormat2.mpClassRangeRecordArray = 
                EATEXT_SA_NEW_ARRAY(OTFClassRangeRecord, &mStackAlloctor, classDef.mFormat.mFormat2.mClassRangeCount);

        for(uint32_t i = 0; i < classDef.mFormat.mFormat2.mClassRangeCount; i++)
        {
            ReadUint16(classDef.mFormat.mFormat2.mpClassRangeRecordArray[i].mStart);
            ReadUint16(classDef.mFormat.mFormat2.mpClassRangeRecordArray[i].mLast);
            ReadUint16(classDef.mFormat.mFormat2.mpClassRangeRecordArray[i].mClass);

            EA_ASSERT(classDef.mFormat.mFormat2.mpClassRangeRecordArray[i].mStart <= classDef.mFormat.mFormat2.mpClassRangeRecordArray[i].mLast); // Sanity check.
            // For the gdef record, mClass must always be of enum OTFGlyphClass. And also, the Gsub and Gpos lookup classes also must be of enum OTFGlyphClass.
            // However, we are a generic function here and we don't know if we are being used to read one of these types of class defs.
        }
    }

    return true;
}

///////////////////////////////////////////////////////////////////////////////
// ReadCoverage
//
// Reads a generic OTFCoverage record.
//
// See http://www.microsoft.com/typography/otspec/chapter2.htm
//
bool OTF::ReadCoverage(OTFCoverage& coverage, uint32_t fileOffset)
{
    mpFontStream->SetPosition(fileOffset);

    // Read the class format.
    ReadUint16(coverage.mCoverageFormat);
    //EA_ASSERT((coverage.mCoverageFormat == 1) || (coverage.mCoverageFormat == 2));

    // Read the count.
    ReadUint16(coverage.mCount);
    
    // Read the coverage data.
    if(coverage.mCoverageFormat == 1)
    {
        coverage.mTable.mpGlyphIdArray = 
                EATEXT_SA_NEW_ARRAY(OTFGlyphId, &mStackAlloctor, coverage.mCount);

        ReadUint16(coverage.mTable.mpGlyphIdArray, coverage.mCount);
    }
    else if(coverage.mCoverageFormat == 2)
    {
        coverage.mTable.mpRangeRecordArray =
                EATEXT_SA_NEW_ARRAY(OTFRangeRecord, &mStackAlloctor, coverage.mCount);

        for(uint32_t i = 0; i < coverage.mCount; i++)
        {
            ReadUint16(coverage.mTable.mpRangeRecordArray[i].mStart);
            ReadUint16(coverage.mTable.mpRangeRecordArray[i].mLast);
            ReadUint16(coverage.mTable.mpRangeRecordArray[i].mStartCoverageIndex);
        }
    }
    else
    {
       // EA_ASSERT(false);
    }

    return true;
}

///////////////////////////////////////////////////////////////////////////////
// ReadGsub
//
// See http://www.microsoft.com/typography/otspec/gsub.htm
//
bool OTF::ReadGsub()
{
    const OTFTableDirectoryEntry& teGsub = mTableDirectory[kOTFTableTypeGsub];

    if(teGsub.mOffset) // If this table is present (and it usually is for complex scripts such as Arabic and Devanagari)...
    {
        mpFontStream->SetPosition(teGsub.mOffset);
        mpFontStream->Read(&mGsub, sizeof(OTFGsub));  // This is too large of a read.

        if(mGsub.mOffsetScriptList) // This will usually be valid for complex scripts.
        {
            mGsub.mOffsetScriptList = OTFFromBigEndianUint16(mGsub.mOffsetScriptList);
            ReadScriptList(mGsub.mScriptList, teGsub.mOffset + mGsub.mOffsetScriptList);
        }

        if(mGsub.mOffsetFeatureList) // This will usually be valid for complex scripts.
        {
            mGsub.mOffsetFeatureList = OTFFromBigEndianUint16(mGsub.mOffsetFeatureList);
            ReadFeatureList(mGsub.mFeatureList, teGsub.mOffset + mGsub.mOffsetFeatureList);
        }

        if(mGsub.mOffsetLookupList) // This will usually be valid for complex scripts.
        {
            mGsub.mOffsetLookupList = OTFFromBigEndianUint16(mGsub.mOffsetLookupList);
            ReadLookupList(mGsub.mLookupList, teGsub.mOffset + mGsub.mOffsetLookupList, kOTFTableTypeGsub);
        }

        return true;
    }

    return false;
}

///////////////////////////////////////////////////////////////////////////////
// ReadScriptList
//
// See http://www.microsoft.com/typography/otspec/chapter2.htm
//
bool OTF::ReadScriptList(OTFScriptList& scriptList, uint32_t fileOffset)
{
    uint32_t i, j;

    mpFontStream->SetPosition(fileOffset);

    // Read the script list count.
    ReadUint16(scriptList.mScriptCount);
    EA_ASSERT(scriptList.mScriptCount < 100); // Sanity check. For most fonts this number is less than five.

    // Read the script list.
    scriptList.mpScriptArray =
            EATEXT_SA_NEW_ARRAY(OTFScript, &mStackAlloctor, scriptList.mScriptCount);

    // Note that we write this separate loops instead of hierarchical loops. The reason for this 
    // is that the latter would trigger a lot of disk head thrashing while the current method
    // reads things in linear streams.

    for(i = 0; i < scriptList.mScriptCount; i++)
    {
        ReadUint32(scriptList.mpScriptArray[i].mScriptTag); // mScriptTag will be something like 'arab'.
        ReadUint16(scriptList.mpScriptArray[i].mScriptTableOffset);
    }

    for(i = 0; i < scriptList.mScriptCount; i++)
    {
        mpFontStream->SetPosition(fileOffset + scriptList.mpScriptArray[i].mScriptTableOffset);

        // We read the DefaultLangSys offset here, but we don't read mDefaultLangSys until below, 
        // in order to keep the file reading most efficient.
        ReadUint16(scriptList.mpScriptArray[i].mDefaultLangSysOffset);

        ReadUint16(scriptList.mpScriptArray[i].mLangSysRecordCount);
        EA_ASSERT(scriptList.mpScriptArray[i].mLangSysRecordCount < 200); // Sanity check.

        scriptList.mpScriptArray[i].mpLangSysRecordArray =
                EATEXT_SA_NEW_ARRAY(OTFLangSysRecord, &mStackAlloctor, scriptList.mpScriptArray[i].mLangSysRecordCount);

        for(j = 0; j < scriptList.mpScriptArray[i].mLangSysRecordCount; j++)
        {
            ReadUint32(scriptList.mpScriptArray[i].mpLangSysRecordArray[j].mLangSysTag);
            ReadUint16(scriptList.mpScriptArray[i].mpLangSysRecordArray[j].mLangSysOffset);
        }

        for(j = 0; j < scriptList.mpScriptArray[i].mLangSysRecordCount; j++)
        {
            // To do: Merge the code here with the equivalent code a little ways further below.
            mpFontStream->SetPosition(fileOffset + scriptList.mpScriptArray[i].mScriptTableOffset + scriptList.mpScriptArray[i].mpLangSysRecordArray[j].mLangSysOffset);

            ReadUint16(scriptList.mpScriptArray[i].mpLangSysRecordArray[j].mLangSys.mLookupOrder);
            EA_ASSERT(scriptList.mpScriptArray[i].mpLangSysRecordArray[j].mLangSys.mLookupOrder == 0); // Sanity check.

            ReadUint16(scriptList.mpScriptArray[i].mpLangSysRecordArray[j].mLangSys.mReqFeatureIndex); // A mReqFeatureIndex of 0xffff means 'no required features'.

            ReadUint16(scriptList.mpScriptArray[i].mpLangSysRecordArray[j].mLangSys.mFeatureCount);
            EA_ASSERT(scriptList.mpScriptArray[i].mpLangSysRecordArray[j].mLangSys.mFeatureCount < 100); // Sanity check.

            scriptList.mpScriptArray[i].mpLangSysRecordArray[j].mLangSys.mpFeatureIndexArray = 
                    EATEXT_SA_NEW_ARRAY(uint16_t, &mStackAlloctor, scriptList.mpScriptArray[i].mpLangSysRecordArray[j].mLangSys.mFeatureCount);

            ReadUint16(scriptList.mpScriptArray[i].mpLangSysRecordArray[j].mLangSys.mpFeatureIndexArray,
                        scriptList.mpScriptArray[i].mpLangSysRecordArray[j].mLangSys.mFeatureCount); // This will often result in an array of 0, 1, 2, etc.
        }

        // To do: Merge the code here with the equivalent code a little ways above.
        if(scriptList.mpScriptArray[i].mDefaultLangSysOffset)
        {
            mpFontStream->SetPosition(fileOffset + scriptList.mpScriptArray[i].mScriptTableOffset + scriptList.mpScriptArray[i].mDefaultLangSysOffset);
            
            ReadUint16(scriptList.mpScriptArray[i].mDefaultLangSys.mLookupOrder);
            ReadUint16(scriptList.mpScriptArray[i].mDefaultLangSys.mReqFeatureIndex);
            ReadUint16(scriptList.mpScriptArray[i].mDefaultLangSys.mFeatureCount);
            EA_ASSERT(scriptList.mpScriptArray[i].mDefaultLangSys.mFeatureCount < 1000); // Sanity check.

            scriptList.mpScriptArray[i].mDefaultLangSys.mpFeatureIndexArray =
                    EATEXT_SA_NEW_ARRAY(uint16_t, &mStackAlloctor, scriptList.mpScriptArray[i].mDefaultLangSys.mFeatureCount);

            ReadUint16(scriptList.mpScriptArray[i].mDefaultLangSys.mpFeatureIndexArray, 
                        scriptList.mpScriptArray[i].mDefaultLangSys.mFeatureCount);
        }
        else
            memset(&scriptList.mpScriptArray[i].mDefaultLangSys, 0, sizeof(scriptList.mpScriptArray[i].mDefaultLangSys));
    }

    return true;
}

///////////////////////////////////////////////////////////////////////////////
// ReadFeatureList
//
// See http://www.microsoft.com/typography/otspec/chapter2.htm
//
bool OTF::ReadFeatureList(OTFFeatureList& featureList, uint32_t fileOffset)
{
    uint32_t i;

    mpFontStream->SetPosition(fileOffset);

    // Read the script list count.
    ReadUint16(featureList.mFeatureCount);
    EA_ASSERT(featureList.mFeatureCount < 500); // Sanity check.

    // Read the feature list.
    featureList.mpFeatureArray =
            EATEXT_SA_NEW_ARRAY(OTFFeature, &mStackAlloctor, featureList.mFeatureCount);

    // Note that we write this separate loops instead of hierarchical loops. The reason for this 
    // is that the latter would trigger a lot of disk head thrashing while the current method
    // reads things in linear streams.

    for(i = 0; i < featureList.mFeatureCount; i++)
    {
        ReadUint32(featureList.mpFeatureArray[i].mFeatureTag);    // This will be a value like (for Arabic) 'isol', 'init', medi', 'fina', 'liga', 'rlig'.
        ReadUint16(featureList.mpFeatureArray[i].mFeatureTableOffset);
    }

    for(i = 0; i < featureList.mFeatureCount; i++)
    {
        mpFontStream->SetPosition(fileOffset + featureList.mpFeatureArray[i].mFeatureTableOffset);

        ReadUint16(featureList.mpFeatureArray[i].mFeatureParams);
        EA_ASSERT(featureList.mpFeatureArray[i].mFeatureParams == 0); // Sanity check.

        ReadUint16(featureList.mpFeatureArray[i].mLookupListIndexCount);
        EA_ASSERT(featureList.mFeatureCount < 500); // Sanity check.

        featureList.mpFeatureArray[i].mpLookupListIndexArray = 
                EATEXT_SA_NEW_ARRAY(uint16_t, &mStackAlloctor, featureList.mpFeatureArray[i].mLookupListIndexCount);

        ReadUint16(featureList.mpFeatureArray[i].mpLookupListIndexArray, 
                    featureList.mpFeatureArray[i].mLookupListIndexCount);
    }

    return true;
}

///////////////////////////////////////////////////////////////////////////////
// ReadLookupList
//
// See http://www.microsoft.com/typography/otspec/chapter2.htm
//
bool OTF::ReadLookupList(OTFLookupList& lookupList, uint32_t fileOffset, OTFTableType tableType)
{
    uint32_t i, j;

    mpFontStream->SetPosition(fileOffset);

    // Read the lookup list count.
    ReadUint16(lookupList.mLookupCount);
    EA_ASSERT(lookupList.mLookupCount < 1000); // Sanity check.

    // Read the feature list.
    lookupList.mpLookupArray =
            EATEXT_SA_NEW_ARRAY(OTFLookup, &mStackAlloctor, lookupList.mLookupCount);

    // Note that we write this separate loops instead of hierarchical loops. The reason for this 
    // is that the latter would trigger a lot of disk head thrashing while the current method
    // reads things in linear streams.

    for(i = 0; i < lookupList.mLookupCount; i++)
        ReadUint16(lookupList.mpLookupArray[i].mOffset);

    for(i = 0; i < lookupList.mLookupCount; i++)
    {
        mpFontStream->SetPosition(fileOffset + lookupList.mpLookupArray[i].mOffset);

        ReadUint16(lookupList.mpLookupArray[i].mLookupType);
        EA_ASSERT(lookupList.mpLookupArray[i].mLookupType < 15); // Sanity check.

        ReadUint16(lookupList.mpLookupArray[i].mLookupFlags);

        ReadUint16(lookupList.mpLookupArray[i].mSubTableOffsetCount);
        EA_ASSERT(lookupList.mpLookupArray[i].mSubTableOffsetCount < 8192); // Sanity check.

        lookupList.mpLookupArray[i].mpSubTableOffsetArray = 
                EATEXT_SA_NEW_ARRAY(OTFOffset, &mStackAlloctor, lookupList.mpLookupArray[i].mSubTableOffsetCount);

        ReadUint16(lookupList.mpLookupArray[i].mpSubTableOffsetArray, 
                    lookupList.mpLookupArray[i].mSubTableOffsetCount);
    }

    for(i = 0; i < lookupList.mLookupCount; i++)
    {
        if(tableType == kOTFTableTypeGsub)
        {
            lookupList.mpLookupArray[i].mSubTable.mpGsubArray = 
                    EATEXT_SA_NEW_ARRAY(OTFLookupSubTableGsub, &mStackAlloctor, lookupList.mpLookupArray[i].mSubTableOffsetCount);

            for(j = 0; j < lookupList.mpLookupArray[i].mSubTableOffsetCount; j++)
            {
                const uint32_t substitutionTableOffset = fileOffset + lookupList.mpLookupArray[i].mOffset + lookupList.mpLookupArray[i].mpSubTableOffsetArray[j];

                mpFontStream->SetPosition(substitutionTableOffset);

                ReadUint16(lookupList.mpLookupArray[i].mSubTable.mpGsubArray[j].mFormat);
                EA_ASSERT(lookupList.mpLookupArray[i].mSubTable.mpGsubArray[j].mFormat <= 3); // Sanity check.

                ReadUint16(lookupList.mpLookupArray[i].mSubTable.mpGsubArray[j].mCoverageOffset);

                // How we read mpGsubArray depends on mLookupType and mFormat. The mpGsubArray is a union of 13 structs
                // and so we make a separate function for dealing choosing the right one of those 13 from mLookupType and mFormat and reading it.
                ReadGsubArrayEntry(substitutionTableOffset, lookupList.mpLookupArray[i].mLookupType, 
                            lookupList.mpLookupArray[i].mSubTable.mpGsubArray[j].mFormat, lookupList.mpLookupArray[i].mSubTable.mpGsubArray[j]);
            }

            for(j = 0; j < lookupList.mpLookupArray[i].mSubTableOffsetCount; j++)
            {
                const uint32_t coveragePosition = fileOffset + lookupList.mpLookupArray[i].mOffset + 
                                                  lookupList.mpLookupArray[i].mpSubTableOffsetArray[j] + 
                                                  lookupList.mpLookupArray[i].mSubTable.mpGsubArray[j].mCoverageOffset;

                ReadCoverage(lookupList.mpLookupArray[i].mSubTable.mpGsubArray[j].mCoverage, coveragePosition);
            }
        }
        else // kOTFTableTypeGpos
        {
            //lookupList.mpLookupArray[i].mSubTable.mpGposArray = 
            //        EATEXT_SA_NEW_ARRAY(OTFLookupSubTableGpos, &mStackAlloctor, lookupList.mpLookupArray[i].mSubTableOffsetCount);
            // To do.
        }
    }

    return true;
}

///////////////////////////////////////////////////////////////////////////////
// ReadGsubArrayEntry
//
bool OTF::ReadGsubArrayEntry(uint32_t substitutionTableOffset, uint32_t nType, uint32_t nFormat, OTFLookupSubTableGsub& gsubEntry)
{
    // Upon entering this function, we've already read the gsubEntry.mFormat and mCoverageOffset fields.
    // We need to read the mLookup union here. The file stream pointer should be at the position
    // after mCoverageOffset in the OpenType record.
    uint32_t i, j;

    switch(nType)
    {
        case 1: // Single Substitution Subtable
        {
            if(nFormat == 1) // SingleSubstFormat1
            {
                // This format is rarely used.
                ReadInt16(mpFontStream, gsubEntry.mLookup.mSingle1.mDeltaGlyphId);
            }
            else // SingleSubstFormat2
            {
                // This format is commonly used with complex scripts.
                ReadUint16(gsubEntry.mLookup.mSingle2.mSubstitutionCount);
                EA_ASSERT(gsubEntry.mLookup.mSingle2.mSubstitutionCount < 10000); // Sanity check.
                // To do: Assert that mSubstitutionCount is the same size as the corresponding coverage table.

                gsubEntry.mLookup.mSingle2.mpSubstitutionArray = 
                        EATEXT_SA_NEW_ARRAY(OTFGlyphId, &mStackAlloctor, gsubEntry.mLookup.mSingle2.mSubstitutionCount);

                ReadUint16(gsubEntry.mLookup.mSingle2.mpSubstitutionArray, 
                            gsubEntry.mLookup.mSingle2.mSubstitutionCount);
            }

            break;
        }

        case 2: // Multiple Substitution Subtable (this is for glyph decomposition)
        {
            // This format is commonly used with complex scripts.
            ReadUint16(gsubEntry.mLookup.mMultiple1.mSequenceCount);
            EA_ASSERT(gsubEntry.mLookup.mMultiple1.mSequenceCount < 500); // Sanity check.

            gsubEntry.mLookup.mMultiple1.mpSequenceArray = 
                    EATEXT_SA_NEW_ARRAY(OTFSequence, &mStackAlloctor, gsubEntry.mLookup.mMultiple1.mSequenceCount);

            for(i = 0; i < gsubEntry.mLookup.mMultiple1.mSequenceCount; i++)
                ReadUint16(gsubEntry.mLookup.mMultiple1.mpSequenceArray[i].mOffset);

            for(i = 0; i < gsubEntry.mLookup.mMultiple1.mSequenceCount; i++)
            {
                mpFontStream->SetPosition(substitutionTableOffset + gsubEntry.mLookup.mMultiple1.mpSequenceArray[i].mOffset);

                ReadUint16(gsubEntry.mLookup.mMultiple1.mpSequenceArray[i].mSubstitutionCount);
                EA_ASSERT(gsubEntry.mLookup.mMultiple1.mpSequenceArray[i].mSubstitutionCount < 50); // Sanity check.

                gsubEntry.mLookup.mMultiple1.mpSequenceArray[i].mpSubstitutionArray = 
                        EATEXT_SA_NEW_ARRAY(OTFGlyphId, &mStackAlloctor, gsubEntry.mLookup.mMultiple1.mpSequenceArray[i].mSubstitutionCount);

                ReadUint16(gsubEntry.mLookup.mMultiple1.mpSequenceArray[i].mpSubstitutionArray, 
                            gsubEntry.mLookup.mMultiple1.mpSequenceArray[i].mSubstitutionCount);
            }

            break;
        }

        case 3: // Alternate Substitution Subtable
        {
            // This format is rarely used.
            // We intentionally don't read this record, as it is something that is simply not 
            // commonly used in the real world. If you want to have alternative glyph support, 
            // you can implement this or ask Paul Pedriana to implement it.
            gsubEntry.mLookup.mAlternate1.mAlternateSetCount = 0;
            gsubEntry.mLookup.mAlternate1.mpAlternateSetArray = NULL;

            break;
        }

        case 4: // Ligature Substitution Subtable
        {
            // This format is commonly used.

            ReadUint16(gsubEntry.mLookup.mLigature1.mLigatureSetCount);
            EA_ASSERT(gsubEntry.mLookup.mLigature1.mLigatureSetCount < 500); // Sanity check.

            gsubEntry.mLookup.mLigature1.mpLigatureSetArray = 
                    EATEXT_SA_NEW_ARRAY(OTFLigatureSet, &mStackAlloctor, gsubEntry.mLookup.mLigature1.mLigatureSetCount);

            for(i = 0; i < gsubEntry.mLookup.mLigature1.mLigatureSetCount; i++)
                ReadUint16(gsubEntry.mLookup.mLigature1.mpLigatureSetArray[i].mOffset);

            for(i = 0; i < gsubEntry.mLookup.mLigature1.mLigatureSetCount; i++)
            {
                mpFontStream->SetPosition(substitutionTableOffset + gsubEntry.mLookup.mLigature1.mpLigatureSetArray[i].mOffset);

                ReadUint16(gsubEntry.mLookup.mLigature1.mpLigatureSetArray[i].mLigatureCount);
                EA_ASSERT(gsubEntry.mLookup.mLigature1.mpLigatureSetArray[i].mLigatureCount < 500); // Sanity check.

                gsubEntry.mLookup.mLigature1.mpLigatureSetArray[i].mpLigatureArray = 
                        EATEXT_SA_NEW_ARRAY(OTFLigature, &mStackAlloctor, gsubEntry.mLookup.mLigature1.mpLigatureSetArray[i].mLigatureCount);

                for(j = 0; j < gsubEntry.mLookup.mLigature1.mpLigatureSetArray[i].mLigatureCount; j++)
                    ReadUint16(gsubEntry.mLookup.mLigature1.mpLigatureSetArray[i].mpLigatureArray[j].mOffset);

                for(j = 0; j < gsubEntry.mLookup.mLigature1.mpLigatureSetArray[i].mLigatureCount; j++)
                {
                    const uint32_t ligatureOffset = substitutionTableOffset + gsubEntry.mLookup.mLigature1.mpLigatureSetArray[i].mOffset + 
                                                        gsubEntry.mLookup.mLigature1.mpLigatureSetArray[i].mpLigatureArray[j].mOffset;
                    mpFontStream->SetPosition(ligatureOffset);

                    ReadUint16(gsubEntry.mLookup.mLigature1.mpLigatureSetArray[i].mpLigatureArray[j].mGlyph);
                    ReadUint16(gsubEntry.mLookup.mLigature1.mpLigatureSetArray[i].mpLigatureArray[j].mComponentCount);
                    EA_ASSERT(gsubEntry.mLookup.mLigature1.mpLigatureSetArray[i].mpLigatureArray[j].mComponentCount < 500); // Sanity check.

                    // The mComponentCount variable refers to the total number of glyphs that get converted to a single ligature.
                    // The first glyph to be converted is specified in the coverage table, and the additional glyph(s) are 
                    // specified here. So if you have two glyphs that get converted to one, mComponentCount will be 2, 
                    // the first will be in the coverage array, and the second will be here. So mComponentCount is one greater than 
                    // the glyph count stored here.
                    const uint32_t arraySize = gsubEntry.mLookup.mLigature1.mpLigatureSetArray[i].mpLigatureArray[j].mComponentCount - 1;

                    gsubEntry.mLookup.mLigature1.mpLigatureSetArray[i].mpLigatureArray[j].mpComponentArray = 
                            EATEXT_SA_NEW_ARRAY(OTFGlyphId, &mStackAlloctor, arraySize);

                    ReadUint16(gsubEntry.mLookup.mLigature1.mpLigatureSetArray[i].mpLigatureArray[j].mpComponentArray, arraySize);
                }
            }

            break;
        }

        case 5: // Contextual Substitution Subtable
        {
            if(nFormat == 1) // ContextSubstFormat1
            {
                // We'll make the effort to support this when we see a font that uses this. Contact Paul Pedriana.
                EA_FAIL_MESSAGE("EAText::OTF::ReadGsubArrayEntry: ContextSubstFormat1 not yet supported.");
                memset(&gsubEntry.mLookup.mContext1, 0, sizeof(gsubEntry.mLookup.mContext1));
            }
            else if(nFormat == 2) // ContextSubstFormat2
            {
                // We read the ClassDef offset here, we'll read the actual mClassDef below, for best performance.
                OTFOffset offsetClassDef;
                ReadUint16(offsetClassDef);

                ReadUint16(gsubEntry.mLookup.mContext2.mClassSetCount);
                EA_ASSERT(gsubEntry.mLookup.mContext2.mClassSetCount < 200); // Sanity check.

                gsubEntry.mLookup.mContext2.mpClassSetArray = 
                        EATEXT_SA_NEW_ARRAY(OTFClassSet, &mStackAlloctor, gsubEntry.mLookup.mContext2.mClassSetCount);

                for(i = 0; i < gsubEntry.mLookup.mContext2.mClassSetCount; i++) // Some of the resulting mOffsets here may be NULL. See the standard.
                    ReadUint16(gsubEntry.mLookup.mContext2.mpClassSetArray[i].mOffset);

                for(i = 0; i < gsubEntry.mLookup.mContext2.mClassSetCount; i++)
                {
                    // "If no contexts begin with a particular class (that is, if a SubClassSet 
                    // contains no SubClassRule tables), then the offset to that particular 
                    // SubClassSet in the SubClassSet array will be set to NULL (0)."

                    if(gsubEntry.mLookup.mContext2.mpClassSetArray[i].mOffset)
                    {
                        mpFontStream->SetPosition(substitutionTableOffset + gsubEntry.mLookup.mContext2.mpClassSetArray[i].mOffset);

                        ReadUint16(gsubEntry.mLookup.mContext2.mpClassSetArray[i].mClassRuleCount);
                        EA_ASSERT(gsubEntry.mLookup.mContext2.mpClassSetArray[i].mClassRuleCount < 200); // Sanity check.

                        gsubEntry.mLookup.mContext2.mpClassSetArray[i].mpClassRuleArray = 
                                EATEXT_SA_NEW_ARRAY(OTFClassRule, &mStackAlloctor, gsubEntry.mLookup.mContext2.mpClassSetArray[i].mClassRuleCount);

                        for(j = 0; j < gsubEntry.mLookup.mContext2.mpClassSetArray[i].mClassRuleCount; j++)
                            ReadUint16(gsubEntry.mLookup.mContext2.mpClassSetArray[i].mpClassRuleArray[j].mOffset);

                        for(j = 0; j < gsubEntry.mLookup.mContext2.mpClassSetArray[i].mClassRuleCount; j++)
                        {
                            const uint32_t classRuleOffset = substitutionTableOffset + gsubEntry.mLookup.mContext2.mpClassSetArray[i].mOffset + 
                                                                gsubEntry.mLookup.mContext2.mpClassSetArray[i].mpClassRuleArray[j].mOffset;

                            mpFontStream->SetPosition(classRuleOffset);

                            ReadUint16(gsubEntry.mLookup.mContext2.mpClassSetArray[i].mpClassRuleArray[j].mGlyphCount);
                            EA_ASSERT(gsubEntry.mLookup.mContext2.mpClassSetArray[i].mpClassRuleArray[j].mGlyphCount < 2000); // Sanity check.

                            gsubEntry.mLookup.mContext2.mpClassSetArray[i].mpClassRuleArray[j].mpClassArray = 
                                    EATEXT_SA_NEW_ARRAY(uint16_t, &mStackAlloctor, gsubEntry.mLookup.mContext2.mpClassSetArray[i].mpClassRuleArray[j].mGlyphCount - 1);

                            ReadUint16(gsubEntry.mLookup.mContext2.mpClassSetArray[i].mpClassRuleArray[j].mSubstCount);
                            EA_ASSERT(gsubEntry.mLookup.mContext2.mpClassSetArray[i].mpClassRuleArray[j].mSubstCount < 2000); // Sanity check.

                            gsubEntry.mLookup.mContext2.mpClassSetArray[i].mpClassRuleArray[j].mpLookupRecordArray = 
                                    EATEXT_SA_NEW_ARRAY(OTFLookupRecord, &mStackAlloctor, gsubEntry.mLookup.mContext2.mpClassSetArray[i].mpClassRuleArray[j].mSubstCount);

                            // We read (mGlypyCount - 1) glyph ids, because that's how the standard works.
                            ReadUint16(gsubEntry.mLookup.mContext2.mpClassSetArray[i].mpClassRuleArray[j].mpClassArray, 
                                        gsubEntry.mLookup.mContext2.mpClassSetArray[i].mpClassRuleArray[j].mGlyphCount - 1);

                            // We do something that is, strictly speaking, questionable. We read an array of OTFLookupRecords 
                            // in a single read, as a OTFLookupRecord record has merely two uint32_t members.
                            EA_COMPILETIME_ASSERT(sizeof(OTFLookupRecord) == (2 * sizeof(uint16_t)));
                            ReadUint16((uint16_t*)(void*)&gsubEntry.mLookup.mContext2.mpClassSetArray[i].mpClassRuleArray[j].mpLookupRecordArray[0],
                                        gsubEntry.mLookup.mContext2.mpClassSetArray[i].mpClassRuleArray[j].mSubstCount * 2);
                        }
                    }
                    else
                    {
                        gsubEntry.mLookup.mContext2.mpClassSetArray[i].mClassRuleCount  = 0;
                        gsubEntry.mLookup.mContext2.mpClassSetArray[i].mpClassRuleArray = NULL;
                    }
                }

                // Here we read the ClassDef for which we got the offset earlier
                ReadClassDef(gsubEntry.mLookup.mContext2.mClassDef, substitutionTableOffset + offsetClassDef);
            }
            else // ContextSubstFormat3
            {
                // We'll make the effort to support this when we see a font that uses this. Contact Paul Pedriana.
                // EA_FAIL_MESSAGE("EAText::OTF::ReadGsubArrayEntry: ContextSubstFormat3 not yet supported.");
                memset(&gsubEntry.mLookup.mContext3, 0, sizeof(gsubEntry.mLookup.mContext3));
            }

            break;
        }

        case 6: // Chaining Contextual Substitution Subtable
        {
            if(nFormat == 1) // ChainContextSubstFormat1
            {
                // We'll make the effort to support this when we see a font that uses this. Contact Paul Pedriana.
                EA_FAIL_MESSAGE("EAText::OTF::ReadGsubArrayEntry: ChainContextSubstFormat1 not yet supported.");
                memset(&gsubEntry.mLookup.mChainContext1, 0, sizeof(gsubEntry.mLookup.mChainContext1));
            }
            else if(nFormat == 2) // ChainContextSubstFormat2
            {
                // We read the ClassDef offset here, we'll read the actual mBacktrackClassDef below, for best performance.
                OTFOffset offsetBacktrackClassDef;
                ReadUint16(offsetBacktrackClassDef);

                OTFOffset inputClassDef;
                ReadUint16(inputClassDef);

                OTFOffset lookaheadClassDef;
                ReadUint16(lookaheadClassDef);

                // Rad the ChainClassSetArray
                ReadUint16(gsubEntry.mLookup.mChainContext2.mChainClassSetCount);

                gsubEntry.mLookup.mChainContext2.mpChainClassSetArray = 
                        EATEXT_SA_NEW_ARRAY(OTFChainClassSet, &mStackAlloctor, gsubEntry.mLookup.mChainContext2.mChainClassSetCount);

                for(i = 0; i < gsubEntry.mLookup.mChainContext2.mChainClassSetCount; i++)
                    ReadUint16(gsubEntry.mLookup.mChainContext2.mpChainClassSetArray[i].mOffset);

                for(i = 0; i < gsubEntry.mLookup.mChainContext2.mChainClassSetCount; i++)
                {
                    if(gsubEntry.mLookup.mChainContext2.mpChainClassSetArray[i].mOffset)
                    {
                        mpFontStream->SetPosition(substitutionTableOffset + gsubEntry.mLookup.mChainContext2.mpChainClassSetArray[i].mOffset);

                        ReadUint16(gsubEntry.mLookup.mChainContext2.mpChainClassSetArray[i].mChainClassRuleCount);
                        EA_ASSERT(gsubEntry.mLookup.mChainContext2.mpChainClassSetArray[i].mChainClassRuleCount < 200); // Sanity check.

                        gsubEntry.mLookup.mChainContext2.mpChainClassSetArray[i].mpChainClassRuleArray = 
                                EATEXT_SA_NEW_ARRAY(OTFChainClassRule, &mStackAlloctor, gsubEntry.mLookup.mChainContext2.mpChainClassSetArray[i].mChainClassRuleCount);

                        for(j = 0; j < gsubEntry.mLookup.mChainContext2.mpChainClassSetArray[i].mChainClassRuleCount; j++)
                            ReadUint16(gsubEntry.mLookup.mChainContext2.mpChainClassSetArray[i].mpChainClassRuleArray[j].mOffset);

                        for(j = 0; j < gsubEntry.mLookup.mChainContext2.mpChainClassSetArray[i].mChainClassRuleCount; j++)
                        {
                            const uint32_t chainClassRuleOffset = substitutionTableOffset + gsubEntry.mLookup.mChainContext2.mpChainClassSetArray[i].mOffset + 
                                                                    gsubEntry.mLookup.mChainContext2.mpChainClassSetArray[i].mpChainClassRuleArray[j].mOffset;

                            mpFontStream->SetPosition(chainClassRuleOffset);

                            // Read BacktrackGlyphArray
                            ReadUint16(gsubEntry.mLookup.mChainContext2.mpChainClassSetArray[i].mpChainClassRuleArray[j].mBacktrackGlyphCount);
                            EA_ASSERT(gsubEntry.mLookup.mChainContext2.mpChainClassSetArray[i].mpChainClassRuleArray[j].mBacktrackGlyphCount < 32); // Sanity check.

                            if(gsubEntry.mLookup.mChainContext2.mpChainClassSetArray[i].mpChainClassRuleArray[j].mBacktrackGlyphCount)
                            {
                                gsubEntry.mLookup.mChainContext2.mpChainClassSetArray[i].mpChainClassRuleArray[j].mpBacktrackGlyphArray = 
                                        EATEXT_SA_NEW_ARRAY(uint16_t, &mStackAlloctor, gsubEntry.mLookup.mChainContext2.mpChainClassSetArray[i].mpChainClassRuleArray[j].mBacktrackGlyphCount);

                                ReadUint16(gsubEntry.mLookup.mChainContext2.mpChainClassSetArray[i].mpChainClassRuleArray[j].mpBacktrackGlyphArray, 
                                            gsubEntry.mLookup.mChainContext2.mpChainClassSetArray[i].mpChainClassRuleArray[j].mBacktrackGlyphCount);
                            }
                            else
                                gsubEntry.mLookup.mChainContext2.mpChainClassSetArray[i].mpChainClassRuleArray[j].mpBacktrackGlyphArray = NULL;

                            // Read InputGlyphArray
                            ReadUint16(gsubEntry.mLookup.mChainContext2.mpChainClassSetArray[i].mpChainClassRuleArray[j].mInputGlyphCount);
                            EA_ASSERT(gsubEntry.mLookup.mChainContext2.mpChainClassSetArray[i].mpChainClassRuleArray[j].mInputGlyphCount < 32); // Sanity check.

                            // Note that we allocate and read (mInputGlyphCount - 1) glyphIds. 
                            if(gsubEntry.mLookup.mChainContext2.mpChainClassSetArray[i].mpChainClassRuleArray[j].mInputGlyphCount > 1)
                            {
                                gsubEntry.mLookup.mChainContext2.mpChainClassSetArray[i].mpChainClassRuleArray[j].mpInputGlyphArray = 
                                        EATEXT_SA_NEW_ARRAY(uint16_t, &mStackAlloctor, gsubEntry.mLookup.mChainContext2.mpChainClassSetArray[i].mpChainClassRuleArray[j].mInputGlyphCount - 1);

                                ReadUint16(gsubEntry.mLookup.mChainContext2.mpChainClassSetArray[i].mpChainClassRuleArray[j].mpInputGlyphArray, 
                                            gsubEntry.mLookup.mChainContext2.mpChainClassSetArray[i].mpChainClassRuleArray[j].mInputGlyphCount - 1);
                            }
                            else
                                gsubEntry.mLookup.mChainContext2.mpChainClassSetArray[i].mpChainClassRuleArray[j].mpInputGlyphArray = NULL;

                            // Read LookaheadGlyphArray
                            ReadUint16(gsubEntry.mLookup.mChainContext2.mpChainClassSetArray[i].mpChainClassRuleArray[j].mLookaheadGlyphCount);

                            if(gsubEntry.mLookup.mChainContext2.mpChainClassSetArray[i].mpChainClassRuleArray[j].mLookaheadGlyphCount)
                            {
                                gsubEntry.mLookup.mChainContext2.mpChainClassSetArray[i].mpChainClassRuleArray[j].mpLookaheadGlyphArray = 
                                        EATEXT_SA_NEW_ARRAY(uint16_t, &mStackAlloctor, gsubEntry.mLookup.mChainContext2.mpChainClassSetArray[i].mpChainClassRuleArray[j].mLookaheadGlyphCount);

                                ReadUint16(gsubEntry.mLookup.mChainContext2.mpChainClassSetArray[i].mpChainClassRuleArray[j].mpLookaheadGlyphArray, 
                                            gsubEntry.mLookup.mChainContext2.mpChainClassSetArray[i].mpChainClassRuleArray[j].mLookaheadGlyphCount);
                            }
                            else
                                gsubEntry.mLookup.mChainContext2.mpChainClassSetArray[i].mpChainClassRuleArray[j].mpLookaheadGlyphArray = NULL;

                            // Read LookupRecordArray
                            ReadUint16(gsubEntry.mLookup.mChainContext2.mpChainClassSetArray[i].mpChainClassRuleArray[j].mSubstCount);
                            EA_ASSERT(gsubEntry.mLookup.mChainContext2.mpChainClassSetArray[i].mpChainClassRuleArray[j].mSubstCount < 500); // Sanity check.

                            gsubEntry.mLookup.mChainContext2.mpChainClassSetArray[i].mpChainClassRuleArray[j].mpLookupRecordArray = 
                                    EATEXT_SA_NEW_ARRAY(OTFLookupRecord, &mStackAlloctor, gsubEntry.mLookup.mChainContext2.mpChainClassSetArray[i].mpChainClassRuleArray[j].mSubstCount);

                            // We do something that is, strictly speaking, questionable. We read an array of OTFLookupRecords 
                            // in a single read, as a OTFLookupRecord record has merely two uint32_t members.
                            EA_COMPILETIME_ASSERT(sizeof(OTFLookupRecord) == (2 * sizeof(uint16_t)));
                            ReadUint16((uint16_t*)(void*)&gsubEntry.mLookup.mChainContext2.mpChainClassSetArray[i].mpChainClassRuleArray[j].mpLookupRecordArray[0],
                                        gsubEntry.mLookup.mChainContext2.mpChainClassSetArray[i].mpChainClassRuleArray[j].mSubstCount * 2);
                        }
                    }
                    else
                    {
                        gsubEntry.mLookup.mChainContext2.mpChainClassSetArray[i].mChainClassRuleCount = 0;
                        gsubEntry.mLookup.mChainContext2.mpChainClassSetArray[i].mpChainClassRuleArray = NULL;
                    }
                }

                // Here we read the ClassDef for which we got the offset earlier
                if(offsetBacktrackClassDef)
                    ReadClassDef(gsubEntry.mLookup.mChainContext2.mBacktrackClassDef, substitutionTableOffset + offsetBacktrackClassDef);
                else
                    memset(&gsubEntry.mLookup.mChainContext2.mBacktrackClassDef, 0, sizeof(gsubEntry.mLookup.mChainContext2.mBacktrackClassDef));

                if(inputClassDef)
                    ReadClassDef(gsubEntry.mLookup.mChainContext2.mInputClassDef, substitutionTableOffset + inputClassDef);
                else
                    memset(&gsubEntry.mLookup.mChainContext2.mInputClassDef, 0, sizeof(gsubEntry.mLookup.mChainContext2.mInputClassDef));

                if(lookaheadClassDef)
                    ReadClassDef(gsubEntry.mLookup.mChainContext2.mLookaheadClassDef, substitutionTableOffset + lookaheadClassDef);
                else
                    memset(&gsubEntry.mLookup.mChainContext2.mLookaheadClassDef, 0, sizeof(gsubEntry.mLookup.mChainContext2.mLookaheadClassDef));
            }
            else // ChainContextSubstFormat3
            {
                // We'll make the effort to support this when we see a font that uses this. Contact Paul Pedriana.
                // EA_FAIL_MESSAGE("EAText::OTF::ReadGsubArrayEntry: ChainContextSubstFormat3 not yet supported.");
                memset(&gsubEntry.mLookup.mChainContext3, 0, sizeof(gsubEntry.mLookup.mChainContext3));
            }

            break;
        }

        case 7: // Extension Substitution
        {
            // This format is rarely used. I (Paul Pedriana) have not seen it used on any font.
            // Its purpose is to support fonts files with so much information that the 16 bit offsets aren't enough.
            // To do: Make this fail optional. Sometimes we just set EAText to load all fonts in the 
            // system directory, and some huge fonts may in fact have this option even though we don't use that font.
            // EA_FAIL_MESSAGE("EAText::OTF::ReadGsubArrayEntry: Extension Substitution not yet supported.");
            memset(&gsubEntry.mLookup.mExtension1, 0, sizeof(gsubEntry.mLookup.mExtension1));
            break;
        }

        case 8: // Reverse Chaining Contextual Single Substitution Subtable
        {
            // This format is rarely used. I (Paul Pedriana) have not seen this format used on any font.
            // To do: Make this fail optional. Sometimes we just set EAText to load all fonts in the 
            // system directory, and some huge fonts may in fact have this option even though we don't use that font.
            // EA_FAIL_MESSAGE("EAText::OTF::ReadGsubArrayEntry: Reverse Substitution not yet supported.");
            memset(&gsubEntry.mLookup.mReverseChain1, 0, sizeof(gsubEntry.mLookup.mReverseChain1));
            break;
        }
    }

    return true;
}

///////////////////////////////////////////////////////////////////////////////
// ReadGpos
//
// See http://www.microsoft.com/typography/otspec/gpos.htm
//
// You need GPOS information if you want to read Devanagari (Hindi) script.
// You usually don't need it for other scripts, including complex scripts such as Arabic and Thai.
// However, one would think that Thai should be using GPOS information to position its ornaments.
// But you can achieve the same thing in Thai with contextual glyph substitution, or by knowing
// that in fact Windows Thai fonts all have the same substitution rules and so you don't really 
// need OpenType information to read the rules dynamically.
//
bool OTF::ReadGpos()
{
    const OTFTableDirectoryEntry& teGpos = mTableDirectory[kOTFTableTypeGpos];

    if(teGpos.mOffset) // If this table is present...
    {
        // To do.

        //mpFontStream->SetPosition(teGpos.mOffset);
        //mpFontStream->Read(&mGpos, sizeof(OTFGpos));
    }

    return false;
}

///////////////////////////////////////////////////////////////////////////////
// GetGlyphClass
//
uint32_t OTFClassDef::GetGlyphClass(OTFGlyphId glyphId) const
{
    if(mClassFormat == 2)
    {
        for(uint32_t i = 0; i < mFormat.mFormat2.mClassRangeCount; i++)
        {
            if((glyphId >= mFormat.mFormat2.mpClassRangeRecordArray[i].mStart) &&
               (glyphId <= mFormat.mFormat2.mpClassRangeRecordArray[i].mLast))
            {
                return mFormat.mFormat2.mpClassRangeRecordArray[i].mClass;
            }
        }
    }
    else // mClassFormat == 1
    {
        const uint32_t i = (glyphId - mFormat.mFormat1.mStartGlyph);

        if(i < mFormat.mFormat1.mGlyphCount) // 'i' is unsigned, so we don't need to check for (i < 0).
            return mFormat.mFormat1.mpClassValueArray[i];
    }

    return 0; // The default class is zero.
}

///////////////////////////////////////////////////////////////////////////////
// GetCoverageIndex
//
int32_t OTFCoverage::GetCoverageIndex(OTFGlyphId glyphId) const
{
    if(mCoverageFormat == 2)
    {
        for(uint32_t i = 0; i < mCount; i++)
        {
            if((mTable.mpRangeRecordArray[i].mStart <= glyphId) &&
               (mTable.mpRangeRecordArray[i].mLast  >= glyphId))
            {
                return (mTable.mpRangeRecordArray[i].mStartCoverageIndex + (glyphId - mTable.mpRangeRecordArray[i].mStart));
            }
        }
    }
    else // mCoverageFormat == 1
    {
        for(uint32_t i = 0; i < mCount; i++)
        {
            if(mTable.mpGlyphIdArray[i] == glyphId)
                return i;
        }
    }

    return -1;
}

///////////////////////////////////////////////////////////////////////////////
// GetLangSys
//
const OTFLangSys* OTFScriptList::GetLangSys(const OTFTagStruct& script, const OTFTagStruct& language, 
                                             bool bRequireScriptMatch) const
{
    const OTFScript* pScriptDefault = NULL;

    for(uint32_t i = 0; i < mScriptCount; i++)
    {
        const OTFScript& scriptCurrent = mpScriptArray[i];

        if(mpScriptArray[i].mScriptTag == kOTFTag_DFLT) // Default
            pScriptDefault = &scriptCurrent;

        if(mpScriptArray[i].mScriptTag == script) // If there is a match to what the user requested...
        {
            if(language != 0) // If a specific language is requested...
            {
                for(uint32_t j = 0; j < scriptCurrent.mLangSysRecordCount; j++)
                {
                    if(scriptCurrent.mpLangSysRecordArray[j].mLangSysTag == language)
                        return &scriptCurrent.mpLangSysRecordArray[j].mLangSys;
                }
            }

            return &scriptCurrent.mDefaultLangSys;
        }
    }

    if(!bRequireScriptMatch) // If it's OK to return a default LangSys when the specifically requested one was not found...
    {
        if(!pScriptDefault)
            pScriptDefault = &mpScriptArray[0];

        if(language != 0) // If a specific language is requested...
        {
            for(uint32_t j = 0; j < pScriptDefault->mLangSysRecordCount; j++)
            {
                if(pScriptDefault->mpLangSysRecordArray[j].mLangSysTag == language)
                    return &pScriptDefault->mpLangSysRecordArray[j].mLangSys;
            }
        }

        return &pScriptDefault->mDefaultLangSys;
    }

    return NULL;
}

///////////////////////////////////////////////////////////////////////////////
// Empty
//
bool OTFGsubGpos::Empty() const
{
    return (mFeatureList.mFeatureCount == 0);
}

///////////////////////////////////////////////////////////////////////////////
// BuildFeatureLookup
//
void OTFGsubGpos::BuildFeatureLookup(const OTFTagStruct& script, const OTFTagStruct& language,
                                     FeatureLookupArray& featureLookupArray) const
{
    const OTFLangSys* const pLangSys = mScriptList.GetLangSys(script, language, false); // 'false' means to return the default LangSys if the specific one isn't present.

    // The loops below may look like an O(n^3) operation, but in practice it is actually
    // an (n^2) operation, because the 'k' loop will only ever get run for a single
    // 'j' loop. Since i,j,k are relatively small numbers, the performance here isn't
    // very bad. But it isn't trivial either and so it's best if the results of this
    // map lookup be cached and not rebuilt every time a run of glyphs are operated on.

    // featureLookupArray.size will almost always be in the range of [1,10]
    for(eastl_size_t i = 0, iEnd = featureLookupArray.size(); i < iEnd; i++) // For each requested feature...
    {
        FeatureLookup& featureLookup = featureLookupArray[i];

        // pLangSys->mFeatureCount will almost always be in the range of [1,10]
        for(size_t j = 0; j < pLangSys->mFeatureCount; j++) // For each available feature...
        {
            const uint32_t    featureIndex = pLangSys->mpFeatureIndexArray[j];
            const OTFFeature& feature      = mFeatureList.mpFeatureArray[featureIndex];

            if(feature.mFeatureTag == featureLookup.mFeatureTag)
            {
                featureLookup.mLookupPtrArray.clear();

                // feature.mLookupListIndexCount will usually be in the range of [1,30]
                for(size_t k = 0; k < feature.mLookupListIndexCount; k++) // For each lookup set for the feature...
                {
                    const uint32_t lookupIndex = feature.mpLookupListIndexArray[k];

                    featureLookup.mLookupPtrArray.push_back(&mLookupList.mpLookupArray[lookupIndex]);
                }

                break;
            }
        }
    }
}

} // namespace Text

} // namespace EA

///////////////////////////////////////////////////////////////////////////////
// EATextShapeArabic.cpp
//
// Written and maintained by Paul Pedriana.
//
///////////////////////////////////////////////////////////////////////////////

#include <EAText/EATextUnicode.h>
#include <EAText/EATextTypesetter.h>
#include <EAText/internal/EATextScriptArabic.h>
#include <EAText/internal/EATextOpenType.h>
#include EA_ASSERT_HEADER

namespace EA
{
namespace Text
{

const size_t kMaxArabicCharClusterSize  = 32; // In reality, valid clusters are only as many as 3 chars.
const size_t kMaxArabicGlyphClusterSize = 32; // In reality, valid clusters are only as many as 3 glyphs unless there is some unusual stuff happening such as ligatures.

///////////////////////////////////////////////////////////////////////////////
// We follow the Unicode standard section 8.2, rules R1-R7.
//
// R1: Transparent characters do not affect the joining behaviour or base 
//     (spacing) characters.
// R2: A right-joining character X that has a right join-causing character on 
//     the right will adopt the form Xr.
// R3: A left-joining character X that has a left join-causing character on 
//     the left will adope the form Xl.
// R4: A dual-joining character X that has a right join-causing character on 
//     the right and a left join-causing character on the left will adopt the 
//     form Xm.
// R5: A dual-joining character X that has a right join-causing character on 
//     the right and no left join-causing character on the left will adopt
//     the form Xr.
// R6: A dual-joining character X that has a left join-causing character on 
//     the left and non right join-causing character on the right will adopt 
//     the form Xl.
// R7: If none of the above ruls applies to a character X, then it will adopt 
//     the nominal form Xn.
///////////////////////////////////////////////////////////////////////////////

#define U kAJCNonJoining   // The standard uses 'U' and not 'N'.
#define C kAJCJoinCausing
#define D kAJCDualJoining
#define L kAJCLeftJoining
#define R kAJCRightJoining
#define T kAJCTransparent

/// gAJCArray
///
/// Defines the joining class for Arabic chars.
///
const ArabicJoiningClass gAJCArray[] =
{
    U, U, R, R, R, R, D, R, D, R, D, D, D, D, D, R,     // 0620
    R, R, R, D, D, D, D, D, D, D, D, U, U, U, U, U,     // 0630
    C, D, D, D, D, D, D, D, R, D, D, T, T, T, T, T,     // 0640
    T, T, T, T, T, T, T, T, T, T, T, T, T, T, T, U,     // 0650
    U, U, U, U, U, U, U, U, U, U, U, U, U, U, D, D,     // 0660
    T, R, R, R, U, R, R, R, D, D, D, D, D, D, D, D,     // 0670
    D, D, D, D, D, D, D, D, R, R, R, R, R, R, R, R,     // 0680
    R, R, R, R, R, R, R, R, R, R, D, D, D, D, D, D,     // 0690
    D, D, D, D, D, D, D, D, D, D, D, D, D, D, D, D,     // 06A0
    D, D, D, D, D, D, D, D, D, D, D, D, D, D, D, D,     // 06B0
    R, D, R, R, R, R, R, R, R, R, R, R, D, R, D, R,     // 06C0
    D, D, R, R, U, R, U, T, T, T, T, T, T, T, T, T,     // 06D0
    T, T, T, T, T, U, U, T, T, U, T, T, T, T, R, R,     // 06E0
    U, U, U, U, U, U, U, U, U, U, D, D, D, U, U, D      // 06F0
};

/// gAJCArray2
///
/// Defines the joining class for supplemental Arabic chars.
///
const ArabicJoiningClass gAJCArray2[] =
{
    D, D, D, D, D, D, D, D, D, R, R, R, D, D, D, D,     // 0750
    D, D, D, D, D, D, D, D, D, D, D, R, R, D, U, U,     // 0760
    U, U, U, U, U, U, U, U, U, U, U, U, U, U, U, U      // 0770
};

/// GetArabicJoiningClass
///
/// The direction argument (-1, 0, +1) refers to whether we want the previous 
/// non-transparent Arabic char, the current Arabic char, or the next non-transparent 
/// Arabic char. 
///
static ArabicJoiningClass GetArabicJoiningClass(const Char* pText, eastl_size_t nTextLength, eastl_size_t pos, int direction)
{
    for(;;)
    {
        if((pos == 0) && (direction < 0))
            return U;

        pos += direction;

        if(pos >= nTextLength)
            return U;

        ArabicJoiningClass jc;
        const unsigned c = pText[pos];

        if((c - 0x0620u) < (0x0700u - 0x0620u))
            jc = gAJCArray[c - 0x0620];
        else if((c - 0x0750u) < (0x0780u - 0x0750u))
            jc = gAJCArray2[c - 0x0750];
        else if(c == kCharZWJ)
            return C;
        else
            return U;

        if((direction == 0) || (jc != T))
            return jc;
    }
}

/// AssignArabicCharProperties
///
/// The direction argument (-1, 0, +1) refers to whether we want the previous 
/// non-transparent Arabic char, the current Arabic char, or the next non-transparent 
/// Arabic char. 
///
void AssignArabicCharProperties(const Char* pText, eastl_size_t nTextLength, GlyphInfo* pGlyphInfo)
{
    EA_ASSERT(pText && (nTextLength > 0) && pGlyphInfo);

    for(eastl_size_t i = 0; i < nTextLength; i++)
    {
        const ArabicJoiningClass jcPrev = GetArabicJoiningClass(pText, nTextLength, i, -1);
        const ArabicJoiningClass jcCur  = GetArabicJoiningClass(pText, nTextLength, i,  0);
        const ArabicJoiningClass jcNext = GetArabicJoiningClass(pText, nTextLength, i, +1);

        // R1
        if(jcCur == kAJCTransparent)
        {
            pGlyphInfo[i].mScriptFlags = kAGEFIsolated;
            continue;
        }

        // R2
        if(jcPrev == kAJCJoinCausing ||
           jcPrev == kAJCLeftJoining ||
           jcPrev == kAJCDualJoining)
        {
            if(jcCur == kAJCRightJoining)
            {
                pGlyphInfo[i].mScriptFlags = kAGEFFinal;
                continue;
            }
        }

        // R3
        if(jcCur == kAJCLeftJoining)
        {
            if(jcNext == kAJCJoinCausing  ||
               jcNext == kAJCRightJoining ||
               jcNext == kAJCDualJoining)
            {
                pGlyphInfo[i].mScriptFlags = kAGEFInitial;
                continue;
            }
        }

        // R4
        if(jcPrev == kAJCJoinCausing ||
           jcPrev == kAJCLeftJoining ||
           jcPrev == kAJCDualJoining)
        {
            if(jcCur == kAJCDualJoining)
            {
                if(jcNext == kAJCJoinCausing  ||
                   jcNext == kAJCRightJoining ||
                   jcNext == kAJCDualJoining)
                {
                    pGlyphInfo[i].mScriptFlags = kAGEFMedial;
                    continue;
                }
            }
        }

        // R5
        if(jcPrev == kAJCJoinCausing ||
           jcPrev == kAJCLeftJoining ||
           jcPrev == kAJCDualJoining)
        {
            if(jcCur == kAJCDualJoining)
            {
                if(!(jcNext == kAJCJoinCausing  ||
                     jcNext == kAJCRightJoining ||
                     jcNext == kAJCDualJoining))
                {
                    pGlyphInfo[i].mScriptFlags = kAGEFFinal;
                    continue;
                }
            }
        }

        // R6
        if(!(jcPrev == kAJCJoinCausing ||
             jcPrev == kAJCLeftJoining ||
             jcPrev == kAJCDualJoining))
        {
            if(jcCur == kAJCDualJoining)
            {
                if(jcNext == kAJCJoinCausing  ||
                   jcNext == kAJCRightJoining ||
                   jcNext == kAJCDualJoining)
                {
                    pGlyphInfo[i].mScriptFlags = kAGEFInitial;
                    continue;
                }
            }
        }

        // R7
        pGlyphInfo[i].mScriptFlags = kAGEFIsolated;
    }
}

///////////////////////////////////////////////////////////////////////////////
// OTFLookupFlagMatch
//
inline bool OTFLookupFlagMatch(uint32_t glyphClass, uint32_t lookupFlag)
{
    // To do: We need to consider kOTFLookupFlagMarkAttachmentType as well.
    return ((lookupFlag & (1 << glyphClass)) == 0);
}

///////////////////////////////////////////////////////////////////////////////
// CompareGlyphIds
//
// This function compares a string of glyphs in the LineLayout to an input
// pGlyphIdArray. It needs to be able to skip over 'ignored' glyphs in 
// the LineLayout (based on lookupFlags). A typical case of ignoring glyphs
// would be if there was a marking character in the LineLayout which should
// be considered non-existant for the purposes of the comparison.
//
int32_t CompareGlyphIds(const LineLayout& lineLayout, eastl_size_t iGlyph, 
                        const GlyphId* pGlyphIdArray, eastl_size_t glyphIdCount, uint32_t lookupFlags)
{
    const GlyphId*       pBegin = &lineLayout.mGlyphArray[iGlyph];
    const GlyphId* const pEnd   = lineLayout.mGlyphArray.end();
    const GlyphId*       pCur   = pBegin;
    const GlyphInfo*     pGICur = &lineLayout.mGlyphInfoArray[iGlyph];
    eastl_size_t         i;

    for(i = 0; (i < glyphIdCount) && (pCur < pEnd); ++pCur, ++pGICur)
    {
        if(OTFLookupFlagMatch(pGICur->mOpenTypeLookupFlags, lookupFlags))
        {
            // Note that in this function we increment i only if the lineLayout glyph is used (not ignored).
            if(*pCur != pGlyphIdArray[i++])
                return -1; // There was a comparison mismatch. In practice, most of the time this function will exit this way.
        }
    }

    // If the lineLayout ran out of glyphs before pGlyphIdArray, return -1.
    if(i < glyphIdCount)
        return -1;

    // Return the number of glyphs in lineLayout that matched pGlyphIdArray/glyphIdCount.
    // Note that this result could be greater than glyphIdCount if there were ignored 
    // glyphs in the lineLayout.
    return (int32_t)(intptr_t)(pCur - pBegin);
}

///////////////////////////////////////////////////////////////////////////////
// SubstituteGlyphs1
//
// Replaces a single glyph in the lineLayout with one or more glyphs from pGlyphIdArray.
// Such a substitution is a "decomposition" and is not common but not unheard of either
// in complex scripts.
//
void SubstituteGlyphs1(LineLayout& lineLayout, eastl_size_t iGlyph, 
                        const GlyphId* pGlyphIdArray, eastl_size_t glyphIdCount)
{
    // Most commonly, glyphIdCount will be 2.
    EA_ASSERT(glyphIdCount > 0);

    if(glyphIdCount > 1)
    {
        // Need to save this because the insertion operation may resize the glyph info array.
        const GlyphInfo glyphInfoSaved = lineLayout.mGlyphInfoArray[iGlyph];

        lineLayout.mGlyphArray    .insert(lineLayout.mGlyphArray    .begin() + (iGlyph + 1), glyphIdCount - 1, GlyphId());
        lineLayout.mGlyphInfoArray.insert(lineLayout.mGlyphInfoArray.begin() + (iGlyph + 1), glyphIdCount - 1, glyphInfoSaved);

        for(eastl_size_t i = 0; i < glyphIdCount; i++)
        {
            lineLayout.mGlyphArray[i] = pGlyphIdArray[i];

            lineLayout.mGlyphInfoArray[i].mClusterSize      = (unsigned)glyphIdCount; // The new multiple glyphs form a glyph cluster of size 'glyphIdCount'.
            lineLayout.mGlyphInfoArray[i].mClusterPosition  = (unsigned)i;            // The position of this glyph within the cluster is 'i'.
            lineLayout.mGlyphInfoArray[i].mCharCount        = 1;                      // The new multiple glyphs refer to a single initial char/glyph.
            lineLayout.mGlyphInfoArray[i].mClusterBreakable = 0;                      // Since a single glyph is being represented by multiple, the set is indivisible.
        }
    }
    else
    {
        // Else there is a simple 1:1 glyph substitution. This usually won't happen, as such 
        // 1:1 substitutions are usually done directly via Gsub lookup type 1 and never call
        // a heavier function like this one. However, a font artist may in fact have set up 
        // a 1:1 substitution via Gsub lookup types other than type 1.
        lineLayout.mGlyphArray[iGlyph] = *pGlyphIdArray;
    }
}
    

///////////////////////////////////////////////////////////////////////////////
// SubstituteGlyphs2
//
// Replaces multiple glyphs in the lineLayout with one glyphId.
// Such a substitution is a "composition" and it is usually a ligature formation.
// Some languages (e.g. Arabic) have required ligatures, whereby you must implement
// the ligature and it is not optional or decorative like in Western languages.
//
void SubstituteGlyphs2(LineLayout& lineLayout, eastl_size_t iGlyph, eastl_size_t iGlyphCount, 
                        GlyphId glyphId, uint32_t /*lookupFlags*/)
{
    // To do: Need to skip glyphs in lineLayout that are ignored. Such glyphs
    // need to be preserved by copying them to the end of the replaced sequence.
    // This kind of ignoring operation makes writing a text editor maddening.

    // Most commonly, iGlyphCount will be 2.
    EA_ASSERT(iGlyphCount > 0);

    // Erase glyphs after iGlyph, leaving just a single glyph at position iGlyph.
    lineLayout.mGlyphArray    .erase(lineLayout.mGlyphArray    .begin() + (iGlyph + 1), lineLayout.mGlyphArray    .begin() + (iGlyph + iGlyphCount));
    lineLayout.mGlyphInfoArray.erase(lineLayout.mGlyphInfoArray.begin() + (iGlyph + 1), lineLayout.mGlyphInfoArray.begin() + (iGlyph + iGlyphCount));

    // Set the replacement glyph. This glyph replaces the set that was just erased.
    lineLayout.mGlyphArray[iGlyph] = glyphId;

    // Set the new glyph info.
    lineLayout.mGlyphInfoArray[iGlyph].mClusterSize      = 1;                       // This one glyph per multiple chars. In a way, mClusterSize might be thought of as being a fractional value. But we use 1.
    lineLayout.mGlyphInfoArray[iGlyph].mClusterPosition  = 0;                       // There is only one glyph here, so it must be position 0.
    lineLayout.mGlyphInfoArray[iGlyph].mCharCount        = (unsigned)iGlyphCount;   // This is the number of chars this glyph refers to.
    lineLayout.mGlyphInfoArray[iGlyph].mClusterBreakable = 1;                       // Since there are multiple chars that generated this glyph, we se it to be breakable.
}

///////////////////////////////////////////////////////////////////////////////
// DoGlyphSubstitution
//
// Fonts implement a substitution feature by not just having a single table 
// for all substitutions but by having multiple tables, with some of them 
// being in different formats. These tables are created directly by the 
// font artist and unfortunately are often more optimized for the artist's
// convenience than for processing efficiency. See the FontLab OpenType 
// window, for example, to see how artists create OpenType substitutions.
//
eastl_size_t DoGlyphSubstitution(LineLayout& lineLayout, eastl_size_t iGlyph, 
                                 const FeatureLookup& featureLookup, const OTFLookup& otfLookup, const OTF* /*pOTF*/)
{
    const eastl_size_t iGlyphSaved = iGlyph;
    const uint32_t     lookupFlags = otfLookup.mLookupFlags & (kOTFLookupFlagIgnoreBaseGlyphs | kOTFLookupFlagIgnoreLigatures | kOTFLookupFlagIgnoreMarks | kOTFLookupFlagMarkAttachmentType);
    GlyphInfo&         glyphInfo   = lineLayout.mGlyphInfoArray[iGlyph];

    if(((featureLookup.mGlyphFlags & glyphInfo.mScriptFlags) == 0) &&       // This is an Arabic glyph property check.
        OTFLookupFlagMatch(glyphInfo.mOpenTypeLookupFlags, lookupFlags))    // This is an OpenType glyph class check. This is separate because we use OTFLookupFlagMatch elsewhere. 
    {
        const uint32_t lookupType = otfLookup.mLookupType;

        // For each sub-table... (at most one should handle the given glyph)
        for(eastl_size_t i = 0; i < otfLookup.mSubTableOffsetCount; i++)
        {
            const OTFLookupSubTableGsub& gsub            = otfLookup.mSubTable.mpGsubArray[i];
            const GlyphId                glyphIdOriginal = lineLayout.mGlyphArray[iGlyph];
            const int32_t                iCoverage       = gsub.mCoverage.GetCoverageIndex(glyphIdOriginal);

            if(iCoverage >= 0) // If this sub-table handles the glyph...
            {
                switch (lookupType)
                {
                    case 1: // (single glyph converted to another glyph)
                    {
                        if(gsub.mFormat == 2)
                            lineLayout.mGlyphArray[iGlyph] = gsub.mLookup.mSingle2.mpSubstitutionArray[iCoverage];
                        else
                            lineLayout.mGlyphArray[iGlyph] = (GlyphId)(lineLayout.mGlyphArray[iGlyph] + gsub.mLookup.mSingle1.mDeltaGlyphId);
                        iGlyph++;
                        break;
                    }

                    case 2: // (single glyph expanded to multiple glyphs)
                    {
                        EA_ASSERT(gsub.mFormat == 1);

                        if(gsub.mFormat == 1)
                        {
                            const OTFSequence& s = gsub.mLookup.mMultiple1.mpSequenceArray[iCoverage];

                            // We insert (s.mSubstitutionCount) chars from (s.mpSubstitutionArray) into lineLayout at iGlyph.
                            SubstituteGlyphs1(lineLayout, iGlyph, s.mpSubstitutionArray, s.mSubstitutionCount);
                            iGlyph += s.mSubstitutionCount;
                        }
                        break;
                    }

                    case 4: // (multiple glyphs condensed to a single glyph)
                    {
                        EA_ASSERT(gsub.mFormat == 1);

                        if((gsub.mFormat == 1) && ((iGlyph + 1) < lineLayout.mGlyphArray.size()))
                        {
                            const OTFGsubLigature1& ligature1   = gsub.mLookup.mLigature1;
                            const OTFLigatureSet&   ligatureSet = ligature1.mpLigatureSetArray[iCoverage];

                            for(uint32_t j = 0; j < ligatureSet.mLigatureCount; j++)
                            {
                                // If the current glyph array matches ligature.mpComponentArray, 
                                // replace the glyphs in the glyph array with ligature.mGlyph.
                                const OTFLigature& ligature   = ligatureSet.mpLigatureArray[j];
                                const int32_t      matchCount = CompareGlyphIds(lineLayout, iGlyph + 1, ligature.mpComponentArray, ligature.mComponentCount - 1, lookupFlags);

                                if(matchCount >= 0)
                                {
                                    SubstituteGlyphs2(lineLayout, iGlyph, matchCount + 1, ligature.mGlyph, lookupFlags);
                                    iGlyph += 1;
                                    break;
                                }
                            }
                        }
                        break;
                    }

                    case 5: // (substitution of glyphs based on their context)
                    {
                        // Currently we handle only format 2. We'll do the others as-needed.
                        EA_ASSERT(gsub.mFormat == 2);

                        if(gsub.mFormat == 2)
                        {
                            // To do
                        }
                        break;
                    }

                    case 6: // (substitution of glyphs based on their context)
                    {
                        // Currently we handle only format 2. We'll do the others as-needed.
                        EA_ASSERT(gsub.mFormat == 2);

                        if(gsub.mFormat == 2)
                        {
                            // To do
                        }
                        break;
                    }

                    default:
                        continue;
                }

                break;
            }
        }
    }

    // If the glyph was not handled by the above logic, just skip the glyph.
    if(iGlyph == iGlyphSaved)
        ++iGlyph;

    return iGlyph;
}

///////////////////////////////////////////////////////////////////////////////
// DoGlyphSubstitution
//
void DoGlyphSubstitution(LineLayout& lineLayout, eastl_size_t iGlyphBegin, const FeatureLookupArray& featureLookupArray, const OTF* pOTF)
{
    // Glyph substitution is necessarily an O(n^3) operation. There is no way
    // around this and glyph substitution is mandatory for scripts such 
    // as Arabic and Devanagari. The only saving grace is that the n values
    // tend to be low (< 5).

    // For each feature...
    for(eastl_size_t f = 0, fEnd = featureLookupArray.size(); f < fEnd; f++) // 'f' refers to "feature".
    {
        const FeatureLookup& featureLookup = featureLookupArray[f];

        // For each feature's lookup...
        if(!featureLookup.mLookupPtrArray.empty()) // If the feature is implemented...
        {
            for(eastl_size_t i = 0, iEnd = featureLookup.mLookupPtrArray.size(); i < iEnd; i++)
            {
                const OTFLookup& otfLookup = *featureLookup.mLookupPtrArray[i];

                // For each glyph...
                for(eastl_size_t iGlyph = iGlyphBegin; iGlyph < lineLayout.mGlyphArray.size(); ) // Intentionally re-evaluate size every time through the loop, as it might change.
                    iGlyph = DoGlyphSubstitution(lineLayout, iGlyph, featureLookup, otfLookup, pOTF);
            }
        }
    }
}

///////////////////////////////////////////////////////////////////////////////
// CompleteLineLayoutArrays
//
void Typesetter::CompleteLineLayoutArrays(eastl_size_t iCharBegin, eastl_size_t iCharEnd, eastl_size_t iGlyphBegin)
{
    // Upon entry into this function, our mCharArray and mAnalysisInfoArray should
    // be in sync with each other. And mGlyphArray and mGlyphInfoArray should be in
    // sync with each other. But the other arrays haven't been updated yet.

    EA_ASSERT(mLineLayout.mAnalysisInfoArray.size() == mLineLayout.mCharArray.size());
    EA_ASSERT(mLineLayout.mGlyphArray.size()        == mLineLayout.mGlyphInfoArray.size());

    mLineLayout.mGlyphIndexArray.resize(iCharEnd);
    mLineLayout.mCharIndexArray.resize(mLineLayout.mGlyphInfoArray.size());
    mLineLayout.mGlyphLayoutInfoArray.resize(mLineLayout.mGlyphInfoArray.size());

    eastl_size_t iChar     = iCharBegin;
    eastl_size_t iGlyph    = iGlyphBegin;
    eastl_size_t iGlyphEnd = mLineLayout.mGlyphInfoArray.size();
    eastl_size_t i;

    while(iGlyph < iGlyphEnd)
    {
        GlyphInfo&       gi  = mLineLayout.mGlyphInfoArray[iGlyph];
        GlyphLayoutInfo& gli = mLineLayout.mGlyphLayoutInfoArray[iGlyph];
  
        // gi.mCharCount     // Multiple chars per glyph.
        // gi.mClusterSize   // Multiple glyphs per char.

        for(i = 0; i < gi.mCharCount; i++)
        {
            mLineLayout.mGlyphIndexArray[iChar + i] = (uint32_t)iGlyph;

            if(EA_LIKELY(mLineLayout.mCharArray[iChar + i] != kCharOBJ))
            {
                gli.mpFont         = mLineLayout.mAnalysisInfoArray[iChar + i].mpFont; // Note that gli.mpFont is a union of mpFont and mpObject.
                gi.mbGlyphIsObject = 0;
            }
            else
            {
                const Item* const pItem = GetScheduleItemFromCharIndex(iChar + i, true); // iChar is line-relative.
                gli.mpObject       = pItem->mObject.mpObjectPtr; // Note that gli.mpFont is a union of mpFont and mpObject.
                gi.mbGlyphIsObject = 1;
            }
        }

        for(i = 0; i < gi.mClusterSize; i++)
            mLineLayout.mCharIndexArray[iGlyph + i] = (uint32_t)iChar;

        iGlyph += gi.mClusterSize;
        iChar  += gi.mCharCount;
    }

    // The GlyphInfo data should match the char and glyph string lengths.
    EA_ASSERT((iChar == iCharEnd) && (iGlyph == iGlyphEnd));

    // Verify that the above code put the arrays in their expected sizes.
    // We maintain mCharArray and mGlyphIndexArray in parallel.
    // We maintain mGlyphArray, mGlyphInfoArray, mGlyphLayoutInfoArray, and mCharIndexArray in parallel.
    EA_ASSERT(mLineLayout.mGlyphIndexArray.size() == iCharEnd);
    EA_ASSERT(mLineLayout.mGlyphArray.size() == mLineLayout.mGlyphInfoArray.size());
    EA_ASSERT(mLineLayout.mGlyphArray.size() == mLineLayout.mGlyphLayoutInfoArray.size());
    EA_ASSERT(mLineLayout.mGlyphArray.size() == mLineLayout.mCharIndexArray.size());
}

///////////////////////////////////////////////////////////////////////////////
// SetupArabicGsubLookup
//
// To do: Find a way to cache this for a given OTF.
//
void SetupArabicGsubLookup(FeatureLookupArray& featureLookupArray, const OTF* pOTF)
{
    featureLookupArray.resize(10);

    featureLookupArray[0].mFeatureTag = kOTFTag_ccmp;
    featureLookupArray[0].mGlyphFlags = 0xffffffff;

    featureLookupArray[1].mFeatureTag = kOTFTag_isol;
    featureLookupArray[1].mGlyphFlags = kAGTFIsolated;

    featureLookupArray[2].mFeatureTag = kOTFTag_fina;
    featureLookupArray[2].mGlyphFlags = kAGTFFinal;

    featureLookupArray[3].mFeatureTag = kOTFTag_medi;
    featureLookupArray[3].mGlyphFlags = kAGTFMedial;

    featureLookupArray[4].mFeatureTag = kOTFTag_init;
    featureLookupArray[4].mGlyphFlags = kAGTFInitial;

    featureLookupArray[5].mFeatureTag = kOTFTag_rlig;
    featureLookupArray[5].mGlyphFlags = 0x00000000;

    featureLookupArray[6].mFeatureTag = kOTFTag_calt;
    featureLookupArray[6].mGlyphFlags = 0xffffffff;

    featureLookupArray[7].mFeatureTag = kOTFTag_liga;
    featureLookupArray[7].mGlyphFlags = 0x00000000;

    featureLookupArray[8].mFeatureTag = kOTFTag_cswh;
    featureLookupArray[8].mGlyphFlags = 0xffffffff;

    featureLookupArray[9].mFeatureTag = kOTFTag_mset;
    featureLookupArray[9].mGlyphFlags = 0xffffffff;

    pOTF->mGsub.BuildFeatureLookup(kOTFTag_arab, kOTFTag_0000, featureLookupArray);
}

// AppendArabicGlyphCluster
//
// This function differs from other versions of AppendXXXCluster in Typesetter 
// because this version updates only the GlyphArray and the GlyphInfoArray.
// It does this because it needs to perform substitutions on the glyphs before
// laying them out and making mappings between glyphs and the source Unicode chars.
//
void Typesetter::AppendArabicGlyphCluster(eastl_size_t iCharBegin, eastl_size_t charCount, 
                                          const Char* pCharCluster, eastl_size_t charClusterSize, 
                                          const GlyphId* pGlyphCluster, eastl_size_t glyphClusterSize, 
                                          int embeddingLevel, const OTF* pOTF)
{
    (void)charClusterSize; // Prevent compiler warnings.
    (void)iCharBegin;
    EA_ASSERT(charCount && charClusterSize && glyphClusterSize);

    for(eastl_size_t g = 0; g < glyphClusterSize; g++)
    {
        const GlyphId glyphId = pGlyphCluster[g];

        // Add a GlyphId entry. This will refer to the glyph provided by the Font.
        mLineLayout.mGlyphArray.push_back(glyphId);

        // Add a GlyphInfo entry. This will store logical information about the glyph.
        mLineLayout.mGlyphInfoArray.push_back();
        GlyphInfo& gi = mLineLayout.mGlyphInfoArray.back();

        gi.mGJC                 = kGJCNone;                          // We set mGJC to something else later if and when we do justification.
        gi.mClusterPosition     = (unsigned)g;                       // If we were to have multiple glyphs that are together visually, 
        gi.mClusterSize         = (unsigned)glyphClusterSize;        // we would revise mClusterPosition and mClusterSize. We would need to
        gi.mClusterBreakable    = 0;                                 // do this revision later, when we have all glyphs shaped for a line or paragraph.
        gi.mCharCount           = (unsigned)charCount;               // gi.mCharCount currently has only two bits of data.
        gi.mDirection           = embeddingLevel;                    // 
        gi.mbGlyphIsObject      = *pCharCluster != kCharOBJ;         //
        gi.mOpenTypeLookupFlags = (uint8_t)pOTF->mGdef.mGlyphClassDef.GetGlyphClass(glyphId);
    }
}

// ShapeArabic
//
void Typesetter::ShapeArabic(eastl_size_t iCharBegin, eastl_size_t iCharEnd)
{
    EA_ASSERT(iCharEnd <= mLineLayout.mCharArray.size());

    const OTF* const pOTF = mLineLayout.mAnalysisInfoArray[0].mpFont->GetOTF();

    // We more or less need to have OpenType font information in order to correctly display Arabic.
    if(pOTF && pOTF->IsScriptSupported("arab"))
    {
        const eastl_size_t iGlyphBegin = mLineLayout.GetGlyphIndexFromCharIndex(iCharBegin);

        for(eastl_size_t i = iCharBegin, charCount = 0; i < iCharEnd; i += charCount)
        {
            const AnalysisInfo* const pAnalysisInfo = &mLineLayout.mAnalysisInfoArray[i];

            Char         pCharCluster[kMaxArabicCharClusterSize];
            eastl_size_t charClusterSize = 0;

            charCount = GetGeneralCharCluster(i, iCharEnd, pCharCluster, charClusterSize);

            for(eastl_size_t c = 0, charsEaten = 0, glyphCount = 0, glyphCountPrev = 0; c < charClusterSize; c += charsEaten)
            {
                GlyphId pGlyphIdArray[kMaxArabicGlyphClusterSize];

                charsEaten = GetGlyphsForChar(pCharCluster + c, charClusterSize - c, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount);

                AppendArabicGlyphCluster(iCharBegin, charCount, pCharCluster + c, charsEaten, 
                                        pGlyphIdArray + glyphCountPrev, glyphCount - glyphCountPrev, 
                                        pAnalysisInfo->mnBidiLevel, pOTF);

                glyphCountPrev = glyphCount;
            }
        }

        // Do OpenType substitutions.
        FeatureLookupArray featureLookupArray;

        SetupArabicGsubLookup(featureLookupArray, pOTF);
        AssignArabicCharProperties(&mLineLayout.mCharArray[iCharBegin], iCharEnd - iCharBegin, &mLineLayout.mGlyphInfoArray[iGlyphBegin]);
        DoGlyphSubstitution(mLineLayout, iGlyphBegin, featureLookupArray, pOTF);
        CompleteLineLayoutArrays(iCharBegin, iCharEnd, iGlyphBegin);
        PlaceGeneralGlyphCluster(iCharBegin, iCharEnd - iCharBegin);
    }
    else
    {
        // Generic fallback. Arabic text will look wrong, but at least something will be displayed.
        ShapeGeneral(iCharBegin, iCharEnd);
    }
}

#undef U
#undef C
#undef D
#undef L
#undef R
#undef T

} // namespace Text

} // namespace EA

///////////////////////////////////////////////////////////////////////////////
// EATextShapeGeneral.cpp
//
// Written and maintained by Paul Pedriana.
//
///////////////////////////////////////////////////////////////////////////////

#include <EAText/EATextUnicode.h>
#include <EAText/EATextTypesetter.h>
#include <EASTL/algorithm.h>
#include EA_ASSERT_HEADER

namespace EA
{

namespace Text
{

const size_t kMaxGeneralCharClusterSize  = 32;
const size_t kMaxGeneralGlyphClusterSize = 32;

///////////////////////////////////////////////////////////////////////////////
// PlaceGeneralGlyphCluster
//
// Takes the char/glyph info in mLineLayout and writes the glyphLayoutInfo and
// updates the pen position.
//
void Typesetter::PlaceGeneralGlyphCluster(eastl_size_t iCharBegin, eastl_size_t charClusterSize)
{
    eastl_size_t iGlyphBegin;
    eastl_size_t iGlyphEnd;

    EA_ASSERT(iCharBegin < mLineLayout.mAnalysisInfoArray.size());
    const EA::Text::TextStyle* const pTextStyle = mLineLayout.mAnalysisInfoArray[iCharBegin].mpTextStyle;
    EA_ASSERT(pTextStyle);

    const float fLetterSpacing = pTextStyle->mfLetterSpacing;

    // To consider: As of this writing we don't have support for TextStyle::mfWordSpacing.
    // We aren't going to support it until users need it, but the support could be implemented
    // here or possibly in the ShapeText function. To implement mfWordSpacing requires that we
    // identify word break locations ahead of time with our WordBreakIterator. 

    mLineLayout.GetGlyphRangeFromCharRange(iCharBegin, iCharBegin + charClusterSize, iGlyphBegin, iGlyphEnd);

    #if (EATEXT_KERNING_SUPPORT > 0)
        GlyphId glyphIdPrev = 0;
    #endif

    for(eastl_size_t g = iGlyphBegin; g < iGlyphEnd; ++g)
    {
        const GlyphId    glyphId         = mLineLayout.mGlyphArray[g];
        GlyphInfo&       glyphInfo       = mLineLayout.mGlyphInfoArray[g];
        GlyphLayoutInfo& glyphLayoutInfo = mLineLayout.mGlyphLayoutInfoArray[g];
        GlyphMetrics     glyphMetrics;

        // Possibly do a kerning adjustment.
        #if (EATEXT_KERNING_SUPPORT > 0)
            if((g != iGlyphBegin) && (glyphInfo.mbGlyphIsObject == 0)) // If we are past the first char and we are working with a character and not an object...
            {
                Kerning kerning;

                if(glyphLayoutInfo.mpFont->GetKerning(glyphIdPrev, glyphId, kerning, glyphInfo.mDirection, true))
                    mfPenX += kerning.mfKernX; // Typically mfKernX will be a small (~1 pixel for a 10 pixel wide character) negative (move second char closer to first char) value.
            }
        #endif

        // If the character is a non-spacing mark (e.g. diacritical), then possibly 
        // we would modify the metrics of the base + mark to position the mark more 
        // appropriately. See the Unicode Standard 4.0, Section 3.6.D16.

        if(glyphInfo.mbGlyphIsObject == 0)
            glyphLayoutInfo.mpFont->GetGlyphMetrics(glyphId, glyphMetrics);
        else
            GetObjectMetrics(g, glyphMetrics);

        SetGlyphLayoutInfo(glyphLayoutInfo, mfPenX, glyphMetrics);

        if(glyphInfo.mClusterPosition == 0) // We want to implement letter spacing adjustments only for the base char of clusters.
        {
            glyphMetrics.mfHAdvanceX += fLetterSpacing;
            // To do: If this is a word break location, then apply TextStyle::mfWordSpacing here.
        }

        // We track max pen position because it allows us to do better kerning.
        mfPenX += glyphMetrics.mfHAdvanceX;
        if(mfPenX > mfPenXMax)
            mfPenXMax = mfPenX;
        mfPenX = mfPenXMax;

        #if (EATEXT_KERNING_SUPPORT > 0)
            glyphIdPrev = glyphId;
        #endif
    }
}

///////////////////////////////////////////////////////////////////////////////
// AppendGeneralGlyphCluster
//
// Appends a single cluster of chars, which is represented visually by a 
// single cluster of glyphs.
//
void Typesetter::AppendGeneralGlyphCluster(eastl_size_t iCharBegin, eastl_size_t charCount, 
                                            const Char* pCharCluster, eastl_size_t charClusterSize, 
                                            const GlyphId* pGlyphCluster, eastl_size_t glyphClusterSize, 
                                            int embeddingLevel)
{
    (void)charClusterSize;
    EA_ASSERT(charCount && charClusterSize && glyphClusterSize);

    // We maintain mCharArray and mGlyphIndexArray in parallel.
    // We maintain mGlyphArray, mGlyphInfoArray, mGlyphLayoutInfoArray, and mCharIndexArray in parallel.
    EA_ASSERT(mLineLayout.mGlyphIndexArray.size() == iCharBegin);
    EA_ASSERT(mLineLayout.mGlyphArray.size() == mLineLayout.mGlyphInfoArray.size());
    EA_ASSERT(mLineLayout.mGlyphArray.size() == mLineLayout.mGlyphLayoutInfoArray.size());
    EA_ASSERT(mLineLayout.mGlyphArray.size() == mLineLayout.mCharIndexArray.size());

    // We append the chars to our LineLayout information. It is assumed that the 
    // given N chars corresponds to the given N glyphs. Usually you will have a 
    // 1:1 correspondence between chars and glyphs and (charClusterSize == glyphClusterSize).
    // Even more often you will have (charClusterSize == glyphClusterSize == 1).
    const eastl_size_t glyphArrayIndexEnd = mLineLayout.mGlyphArray.size();

    // Map each char to the first glyph.
    while(mLineLayout.mGlyphIndexArray.size() < (iCharBegin + charCount))
        mLineLayout.mGlyphIndexArray.push_back(glyphArrayIndexEnd);

    for(eastl_size_t g = 0; g < glyphClusterSize; g++)
    {
        const GlyphId glyphId = pGlyphCluster[g];
        Font* const   pFont   = mLineLayout.mAnalysisInfoArray[iCharBegin].mpFont;

        // Add a GlyphId entry. This will refer to the glyph provided by the Font.
        mLineLayout.mGlyphArray.push_back(glyphId);

        // Add a GlyphInfo entry. This will store logical information about the glyph.
        mLineLayout.mGlyphInfoArray.push_back();
        GlyphInfo& gi = mLineLayout.mGlyphInfoArray.back();

        // Add a GlyphLayoutInfo entry. This will store rendering information about the glyph.
        mLineLayout.mGlyphLayoutInfoArray.push_back();
        GlyphLayoutInfo& gli = mLineLayout.mGlyphLayoutInfoArray.back();

        gi.mGJC              = kGJCNone;                          // We set mGJC to something else later if and when we do justification.
        gi.mClusterPosition  = (unsigned)g;                       // If we were to have multiple glyphs that are together visually, 
        gi.mClusterSize      = (unsigned)glyphClusterSize;        // we would revise mClusterPosition and mClusterSize. We would need to
        gi.mClusterBreakable = 0;                                 // do this revision later, when we have all glyphs shaped for a line or paragraph.
        gi.mCharCount        = (unsigned)charCount;               // gi.mCharCount currently has only two bits of data.
        gi.mDirection        = embeddingLevel;                    // 

        if(EA_LIKELY(*pCharCluster != kCharOBJ))
        {
            gli.mpFont = pFont; // Note that gli.mpFont is a union of mpFont and mpObject.
            gi.mbGlyphIsObject = 0;
        }
        else
        {
            const Item* const pItem = GetScheduleItemFromCharIndex(iCharBegin, true); // iCharBegin is line-relative.
            gli.mpObject = pItem->mObject.mpObjectPtr; // Note that gli.mpFont is a union of mpFont and mpObject.
            gi.mbGlyphIsObject = 1;
        }

        // Map each glyph to the first char - that identified by 'iCharBegin'.
        mLineLayout.mCharIndexArray.push_back(iCharBegin);

        // We maintain mCharArray and mGlyphIndexArray in parallel.
        // We maintain mGlyphArray, mGlyphInfoArray, mGlyphLayoutInfoArray, and mCharIndexArray in parallel.
        EA_ASSERT(mLineLayout.mGlyphIndexArray.size() == (iCharBegin + charCount));
        EA_ASSERT(mLineLayout.mGlyphArray.size() == mLineLayout.mGlyphInfoArray.size());
        EA_ASSERT(mLineLayout.mGlyphArray.size() == mLineLayout.mGlyphLayoutInfoArray.size());
        EA_ASSERT(mLineLayout.mGlyphArray.size() == mLineLayout.mCharIndexArray.size());
    }
}

///////////////////////////////////////////////////////////////////////////////
// AppendGeneralCharCluster
//
// charCount is the number of chars referred to in mLineLayout.mCharArray.
// clusterSize is the number of chars in pCharCluster, which itself was 
// generated from mLineLayout.mCharArray and 98% of the time is equivalent.
// The strings will be unequal in the case of character-level substitutions
// such as mirroring, password chars, control chars, etc.
//
// The return value is the number of glyphs generated from pCharCluster/clusterSize.
//
eastl_size_t Typesetter::AppendGeneralCharCluster(eastl_size_t iCharBegin, eastl_size_t charCount, 
                                                  const Char* pCharCluster, eastl_size_t clusterSize)
{
    // The 'iCharBegin' argument refers to the position of pCharCluster in mLineLayout.mCharArray. 
    // There is a possibility that pCharCluster doesn't point to mLineLayout.mCharArray[i],
    // as we may be doing some kind of implicit substitution. Thus we have pCharCluster 
    // as an explicit parameter.

    const AnalysisInfo* const pAnalysisInfo = &mLineLayout.mAnalysisInfoArray[iCharBegin];
    GlyphId                   pGlyphIdArray[kMaxGeneralGlyphClusterSize];
    eastl_size_t              glyphCount = 0;
    eastl_size_t              glyphCountPrev = 0;
    eastl_size_t              charsEaten = 0;

    EA_ASSERT(clusterSize && ((iCharBegin + charCount) <= mLineLayout.mCharArray.size()));
    #ifdef EA_DEBUG
        memset(pGlyphIdArray, 0, sizeof(pGlyphIdArray));
    #endif

    for(eastl_size_t i = 0; i < clusterSize; i += charsEaten)
    {
        // GetGlyphsForChar does a simple char -> glyph 1:1 conversion, through pAnalysisInfo->mpFont (mLineLayout.mAnalysisInfoArray[iCharBegin]). 
        charsEaten = GetGlyphsForChar(pCharCluster + i, clusterSize - i, pAnalysisInfo, 
                                        pGlyphIdArray + glyphCount, glyphCount);
        EA_ASSERT(charsEaten > 0);

        AppendGeneralGlyphCluster(iCharBegin, charCount, pCharCluster + i, charsEaten, 
                                  pGlyphIdArray + glyphCountPrev, glyphCount - glyphCountPrev, 
                                  pAnalysisInfo->mnBidiLevel);

        PlaceGeneralGlyphCluster(iCharBegin + i, charsEaten);

        glyphCountPrev = glyphCount;
    }

    // As it stands now, all chars must result in at least one glyph, though that 
    // one glyph could be a zero-width space character. Note that the render code
    // has the opportunity to remove such a "no-op" instruction from the display list.
    EA_ASSERT(glyphCount > 0);
    return glyphCount;
}

///////////////////////////////////////////////////////////////////////////////
// GetGeneralCharCluster
//
// We read just a single character cluster. For now in this general shaper we make 
// all clusters just a single char. Decoration chars are not yet recognized.
// However, when we do read decoration chars, charCount and cluster count would
// be incremented appropriately. It turns out that standalone Latin decoration 
// chars (e.g. 0x0300 Combining Grave Accent) are set to have negative x offsets
// and zero advance, so they don't need to be put into a char cluster in order 
// to work.
//
// The return value is the number of chars eaten; clusterSize is the number of 
// chars generated. In the large majority of cases, they will be equal.
//
eastl_size_t Typesetter::GetGeneralCharCluster(eastl_size_t iCharBegin, eastl_size_t iCharEnd, 
                                                Char* pCharCluster, eastl_size_t& clusterSize)
{
    (void)iCharEnd; // Prevent compiler warnings.
    EA_ASSERT((iCharBegin < iCharEnd) && (iCharEnd <= mLineLayout.mCharArray.size()));

    Char       c   = mLineLayout.mCharArray[iCharBegin];
    const bool bZW = IsCharZeroWidth(c);

    if(EA_UNLIKELY(mLayoutSettings.mTextStyleDefault.mPasswordMode == kPMPassword)) // If the text is password text...
    {
        // Possibly we should eat the current cluster instead of doing a
        // conversion of each Unicode code point to a password char.
        c = mPasswordChar;
    }
    else if(EA_UNLIKELY(c == kCharNBSP)) // If we have a non-breaking space character...
        c = kCharSpace;
    else if(EA_UNLIKELY(bZW && mLayoutSettings.mbDisplayZWG)) // If we have a zero-width glyph but we are supposed to display such glyphs...
        c = '_'; // Replace the ZW char with an actual char.
    else if(EA_UNLIKELY((c == kCharLF) || (c == kCharCR) || (c == kCharPSEP) || (c == kCharNEL) || (c == kCharLSEP))) // We always substitute newlines for ZWSpace.
        c = kCharZWSP;
    else if(EA_UNLIKELY(mLayoutSettings.mbHideControlCharacters && IsCharCategory(c, kCCFlagControlChar)))
        c = kCharZWNBSP;
    else if(EA_UNLIKELY(mLineLayout.mAnalysisInfoArray[iCharBegin].mnBidiLevel % 2)) // If we have a RTL bidi level...
        c = GetMirrorChar(c); // Most often, this will just return c.

    // As it stands now, we have a 1:1 mapping of input to output chars.
    clusterSize     = 1;
    pCharCluster[0] = c;

    return 1;
}

///////////////////////////////////////////////////////////////////////////////
// ShapeGeneral
//
// This function shapes general LTR (left to right) text. It should support
// a number of scripts reasonably well, including all modern Western scripts.
// This function expects text to be entirely LTR and will not work correctly
// if there is any RTL-ordered text in it.
//
// Runs are positioned in their own coordinate system. If multiple runs will
// be strung together on the same line, the runs will have to be offset.
//
// If you have any questions about this function, as Paul Pedriana. Some of the
// details are subtle and may not be immediately obvious.
//
void Typesetter::ShapeGeneral(eastl_size_t iCharBegin, eastl_size_t iCharEnd)
{
    Char pCharCluster[kMaxGeneralCharClusterSize];

    EA_ASSERT(iCharEnd <= mLineLayout.mCharArray.size());

    for(eastl_size_t i = iCharBegin, clusterSize, charCount; i < iCharEnd; i += charCount)
    {
        #ifdef EA_DEBUG
            memset(pCharCluster, 0, sizeof(pCharCluster));
        #endif

        charCount = GetGeneralCharCluster(i, iCharEnd, pCharCluster, clusterSize);
        AppendGeneralCharCluster(i, charCount, pCharCluster, clusterSize);
    }
}

} // namespace Text

} // namespace EA

///////////////////////////////////////////////////////////////////////////////
// EATextShapeHangul.cpp
//
// Written and maintained by Paul Pedriana.
//
///////////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
// We are concerned here with the composing of Hangul Jamo into predefined
// Hangul syllables. 
//
// See section 3.11, 4.4, 14.3, and 15.1 of the Unicode Standard version 3.0. 
///////////////////////////////////////////////////////////////////////////////

#include <EAText/internal/EATextScriptHangul.h>
#include <EAText/EATextUnicode.h>
#include <EAText/EATextTypesetter.h>
#include EA_ASSERT_HEADER

namespace EA
{

namespace Text
{

const size_t kMaxHangulCharClusterSize  = 32; // In reality, valid clusters are only as many as 3 chars.
const size_t kMaxHangulGlyphClusterSize = 32; // In reality, valid clusters are only as many as 3 glyphs unless there is some unusual stuff happening such as ligatures.

enum HangulClusterType
{
    kHangulClusterTypeNone,
    kHangulClusterTypeJamo,
    kHangulClusterTypeTone,
    kHangulClusterTypeUnicode
};

///////////////////////////////////////////////////////////////////////////////
// Macros
//
// In the macros below we use:
//    'c' to denote an arbitrary Unicode character.
//    's' to denote a Hangul syllable.
//    'j' to denote a Jamo syllable.
//    'l' to denote a Leading Jamo.
//    'v' to denote a Vowel Jamo.
//    't' to denote a Trailing Jamo.
// In each case the values are still all Unicode characters and don't have to be
// from the range that their name denotes. The latters merely help us understand
// what the characters are used as in the function.
//
// These macro names and values are taken directly from the Unicode Standard, 
// version 3.0, section 3.11.
//
#define IsS(s)                  (((unsigned)(s) - 0xAC00u) < (0xD7A4u - 0xAC00u))
#define IsJ(j)                  (((unsigned)(j) - 0x1100u) < (0x1200u - 0x1100u))
#define IsL(j)                  (((unsigned)(j) - 0x1100u) < (0x1160u - 0x1100u))
#define IsV(j)                  (((unsigned)(j) - 0x1160u) < (0x11A8u - 0x1160u)) // Note that we include 0x1160 (filler char).
#define IsT(j)                  (((unsigned)(j) - 0x11A8u) < (0x1200u - 0x11A8u))
#define IsTone(c)               (((unsigned)(c) - 0x302Eu) < (0x3030u - 0x302Eu)) // Two characters: 0x302E & 0x302F.
#define IsLSyllable(j)          (((unsigned)(j) - 0x1100u) < (0x1113u - 0x1100u))
#define IsVSyllable(j)          (((unsigned)(j) - 0x1161u) < (0x1176u - 0x1161u))
#define IsTSyllable(j)          (((unsigned)(j) - 0x11A8u) < (0x11C3u - 0x11A8u))
#define HasT(s)                 (((s) - 0xAC00u) % 28)
#define GetSyllableLVT(l, v, t) (0xAC00 + (((l) - 0x1100) * 21 + ((v) - 0x1161)) * 28 + ((t) - 0x11A7))
#define GetSyllableLV(l, v)     (0xAC00 + (((l) - 0x1100) * 21 + ((v) - 0x1161)) * 28)
#define GetL(s)                 (0x1100 + (((s) - 0xAC00u) / 588))
#define GetV(s)                 (0x1161 + (((s) - 0xAC00u) % 588) / 28)
#define GetT(s)                 (0x11A7 + (((s) - 0xAC00u) % 28))

///////////////////////////////////////////////////////////////////////////////
// AppendHangulCharCluster
//
eastl_size_t Typesetter::AppendHangulCharCluster(eastl_size_t iCharBegin, eastl_size_t charCount, 
                                                 const Char* pCharCluster, eastl_size_t clusterSize, int clusterType)
{
    // The 'iCharBegin' argument refers to the position of pCharCluster in mLineLayout.mCharArray. 
    // There is a possibility that pCharCluster doesn't point to mLineLayout.mCharArray[iCharBegin],
    // as we may be doing some kind of implicit substitution. Thus we have pCharCluster 
    // as an explicit parameter.

    const AnalysisInfo* const pAnalysisInfo = &mLineLayout.mAnalysisInfoArray[iCharBegin];
    GlyphId                   pGlyphIdArray[kMaxHangulGlyphClusterSize];
    eastl_size_t              glyphCount = 0;
    eastl_size_t              charsEaten = 0; // Number of chars read from pCharCluster.
    
    EA_ASSERT(clusterSize && ((iCharBegin + charCount) <= mLineLayout.mCharArray.size()));
    #ifdef EA_DEBUG
        memset(pGlyphIdArray, 0, sizeof(pGlyphIdArray));
    #endif

    switch(clusterType)
    {
        case kHangulClusterTypeJamo:
        {
            const Char cTone       = pCharCluster[clusterSize - 1];
            const bool bAppendTone = IsTone(cTone);
            int        syllableLength;
            Char       c;

            if(bAppendTone)
                --clusterSize; // Pretend it isn't there for now.

            if((clusterSize >= 3) && IsLSyllable(pCharCluster[0]) && IsVSyllable(pCharCluster[1]) && IsTSyllable(pCharCluster[2]))
                syllableLength = 3;
            else if((clusterSize >= 2) && IsLSyllable(pCharCluster[0]) && IsVSyllable(pCharCluster[1]))
                syllableLength = 2;
            else
                syllableLength = 0;

            if(syllableLength)
            {
                if(syllableLength == 3)
                    c = GetSyllableLVT(pCharCluster[0], pCharCluster[1], pCharCluster[2]);
                else
                    c = GetSyllableLV(pCharCluster[0], pCharCluster[1]);

                GetGlyphsForChar(&c, 1, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount);

                charsEaten += syllableLength;
            }

            // If there are any other chars to shape (usually there aren't), just append them.
            for(eastl_size_t i = charsEaten; i < clusterSize; i += charsEaten)
            {
                if((pCharCluster[i] != kJamoLFiller) &&  // Outright ignore filler chars.
                   (pCharCluster[i] != kJamoVFiller))
                {
                    // The font selection in use had better have the desired glyphs or 
                    // else we will be displaying a lot of square boxes on the screen.
                    charsEaten += GetGlyphsForChar(pCharCluster + i, clusterSize - i, pAnalysisInfo, 
                                                    pGlyphIdArray + glyphCount, glyphCount);
                }
                else
                    ++charsEaten;
            }

            EA_ASSERT(glyphCount > 0); // Do we have just a single Jamo filler char?
            if(glyphCount == 0)
            {
                const Char cHangulFiller = 0x3164; // 0x3164 is the Hangul filler char. It's just blank like a space char.

                charsEaten += GetGlyphsForChar(&cHangulFiller, 1, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount, EATEXT_CHAR("\x25CB _o"), 4);
            }

            if(bAppendTone)
            {
                charsEaten += GetGlyphsForChar(&cTone, 1, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount, 
                                                 (cTone == kHangulTone1) ? EATEXT_CHAR("\x00b7") : EATEXT_CHAR(":"), 1);
            }

            break;
        }

        case kHangulClusterTypeTone: // Standalone tone with no preceeding base glyph.
        {
            // We prepend a character which is a circle implemented with dotted lines. 
            // It is the Unicode standard for generic base character to be represented
            // by such a dotted circle. It is a defacto standard that we prepend such 
            // a character when none is provided. It makes the text look more sensible.
            const Char cDottedCircle = 0x25CC;

            for(eastl_size_t i = charsEaten; i < clusterSize; i += charsEaten) // clusterSize should usually (always?) be just one.
            {
                // Note that in practice we're going to need to put the tone to the 
                // left of the glyph, though here we stuff it afterwards. What we have
                // here won't do. Also, the tone chars ideally have a zero advance,
                // but the fallbacks definitely do not. 

                // We draw the tone, using fallback characters if the tone char isn't present.
                charsEaten += GetGlyphsForChar(pCharCluster + i, clusterSize - i, pAnalysisInfo, 
                                               pGlyphIdArray + glyphCount, glyphCount, 
                                               (pCharCluster[i] == kHangulTone1) ? EATEXT_CHAR("\x00b7") : EATEXT_CHAR(":"), 1);

                // Append a dotted-circle glyph, with a fallback of some other glyphs.
                GetGlyphsForChar(&cDottedCircle, 1, pAnalysisInfo, 
                                  pGlyphIdArray + glyphCount, glyphCount, EATEXT_CHAR("\x25CB _o"), 4);
            }

            break;
        }

        case kHangulClusterTypeUnicode:
        {
            // We just convert the Unicode Chars to glyphs.
            for(eastl_size_t i = charsEaten; i < clusterSize; i += charsEaten)
            {
                charsEaten += GetGlyphsForChar(pCharCluster + i, clusterSize - i, pAnalysisInfo, 
                                                pGlyphIdArray + glyphCount, glyphCount);
            }
            break;
        }

        default:
            EA_FAIL_MESSAGE("Typesetter::AppendHangulCharCluster: Unknown cluster type.");
            break;
    }

    // Assert that all of the passed in cluster was processed.
    EA_ASSERT(charsEaten == clusterSize);

    // We use the general glyph append function.
    AppendGeneralGlyphCluster(iCharBegin, charCount, pCharCluster, charsEaten, pGlyphIdArray, glyphCount, pAnalysisInfo->mnBidiLevel);

    // We use the general glyph placement function.
    PlaceGeneralGlyphCluster(iCharBegin, charsEaten);

    // As it stands now, all chars must result in at least one glyph, though that 
    // one glyph could be a zero-width space character. Note that the render code
    // has the opportunity to remove such a "no-op" instruction from the display list.
    EA_ASSERT(glyphCount > 0);
    return glyphCount;
}

///////////////////////////////////////////////////////////////////////////////
// GetHangulCharCluster
//
// The return value is the number of chars eaten; clusterSize is the number of 
// chars generated. In the large majority of cases, they will be equal.
//
eastl_size_t Typesetter::GetHangulCharCluster(eastl_size_t i, eastl_size_t iCharEnd, 
                                              Char* pCharCluster, eastl_size_t& clusterSize, int& clusterType)
{
    EA_ASSERT((i < iCharEnd) && (iCharEnd <= mLineLayout.mCharArray.size()));

    bool         bCompose  = false;  // To do: Make this configurable, perhaps part of LayoutSettings.
    eastl_size_t charCount = 0;

    if(!bCompose) // If we leave the characters as-is and don't convert Jamo to composed syllables...
    {
        clusterType     = kHangulClusterTypeUnicode;
        pCharCluster[0] = mLineLayout.mCharArray[i];
        clusterSize     = 1;
        charCount       = 1;
    }
    else
    {
        clusterSize = 0;
        clusterType = kHangulClusterTypeJamo; // This might change below.

        for(const Char* p = &mLineLayout.mCharArray[i], *pEnd = &mLineLayout.mCharArray[iCharEnd]; 
            (p < pEnd) && (clusterSize < kMaxHangulCharClusterSize); ++p, ++charCount)
        {
            const Char c = *p;
            const bool bIsAnyHangul = (IsS(c) || IsJ(c) || IsTone(c));

            if(clusterSize != 0) // If this is not the first char in the cluster...
            {
                const Char cPrev = p[-1];

                // If the current character cannot combine with the previous character...
                // To consider: This should be a table lookup instead of a bunch of comparisons.
                if(!bIsAnyHangul ||
                ( IsT(cPrev) && IsL(c)) ||
                ( IsV(cPrev) && IsL(c)) ||
                ( IsT(cPrev) && IsV(c)) ||
                (!IsL(cPrev) && IsS(c)) ||
                    IsTone(cPrev))
                {
                    // We have a completed syllable.
                    break;
                }
            }

            if(!bIsAnyHangul) // If not any kind of Hangul (syllable, jamo, tone)...
            {
                // We have non-Hangul Unicode (e.g. Latin or simply a space chars).
                pCharCluster[clusterSize++] = c;
                ++charCount;
                clusterType = kHangulClusterTypeUnicode;
                break;
            }
            else if(IsS(c)) // If the char is a Hangul syllable...
            {
                // We break the Hangul syllable down to its Jamo components. 
                // We'll put them back together again in the next step of 
                // the shaping pipeline.
                pCharCluster[clusterSize++] = GetL(c);
                pCharCluster[clusterSize++] = GetV(c);

                if(HasT(c))
                    pCharCluster[clusterSize++] = GetT(c);
            }
            else if((clusterSize == 0) && IsTone(c)) // If char is an initial Hangul tone...
            {
                // We have a standalone tone.
                pCharCluster[clusterSize++] = c;
                ++charCount;
                clusterType = kHangulClusterTypeTone;
                break;
            }
            else
                pCharCluster[clusterSize++] = c; // Else we are working with individual Jamo symbols...
        }
    }

    EA_ASSERT_MESSAGE(clusterType != kHangulClusterTypeNone, "Typesetter::GetHangulCharCluster: Unknown cluster type.");
    EA_ASSERT((charCount > 0) && (clusterSize > 0));

    return charCount;
}

///////////////////////////////////////////////////////////////////////////////
// ShapeHangul
//
// We convert Hangul Jamo components to Hangul (precomposed) syllables.
// We leave Hangul syllables as-is.
//
void Typesetter::ShapeHangul(eastl_size_t iCharBegin, eastl_size_t iCharEnd)
{
    Char pCharCluster[kMaxHangulCharClusterSize];
    int  clusterType = kHangulClusterTypeNone;

    EA_ASSERT(iCharEnd <= mLineLayout.mCharArray.size());

    for(eastl_size_t i = iCharBegin, clusterSize, charCount; i < iCharEnd; i += charCount)
    {
        #ifdef EA_DEBUG
            memset(pCharCluster, 0, sizeof(pCharCluster));
        #endif

        charCount = GetHangulCharCluster(i, iCharEnd, pCharCluster, clusterSize, clusterType);
        AppendHangulCharCluster(i, charCount, pCharCluster, clusterSize, clusterType);
    }
}

// Undefine defines in the case that this .cpp file is part of an 
// aggregated .cpp file build.
#undef IsS
#undef IsJ
#undef IsL
#undef IsV
#undef IsT
#undef IsTone
#undef IsLSyllable
#undef IsVSyllable
#undef IsTSyllable
#undef HasT
#undef GetSyllableLVT
#undef GetSyllableLV
#undef GetL
#undef GetV
#undef GetT

} // namespace Text

} // namespace EA

///////////////////////////////////////////////////////////////////////////////
// EATextShapeHebrew.cpp
//
// Written and maintained by Paul Pedriana.
//
///////////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
// This implementation is based on the Unicode Standard, plus some wisdon 
// regarding practical issues. If you want to understand Hebrew script, 
// there are plenty of sources on the Internet to get you started, such as 
// http://www.jewfaq.org/alephbet.htm. Hebrew is not very difficult to shape,
// though properly positioning glyphs without OpenType support can be 
// potentially problematic.
//
///////////////////////////////////////////////////////////////////////////////

#include <EAText/internal/EATextScriptHebrew.h>
#include <EAText/EATextUnicode.h>
#include <EAText/EATextTypesetter.h>
#include EA_ASSERT_HEADER

namespace EA
{

namespace Text
{

const size_t kMaxHebrewCharClusterSize  = 32; // In reality, valid clusters are only as many as 3 chars.
const size_t kMaxHebrewGlyphClusterSize = 32; // In reality, valid clusters are only as many as 3 glyphs unless there is some unusual stuff happening such as ligatures.

enum HebrewCharClass
{
    kHCCNone       = 0,  /// Unassigned Unicode code point (e.g. 0590).
    kHCCSpacing    = 1,  /// Regular Hebrew 'alefbetical' character (e.g. 05D0).
    kHCCNonSpacing = 2,  /// Diacritic character (e.g. 05C1).
    kHCCDagesh     = 3   /// Dagesh character (05BC), which is a special kind of non-spacing diacritic character. http://en.wikipedia.org/wiki/Dagesh
};

enum HebrewCharClassFlags
{
    kHCCFNone       = 0x01,  // 1 << kHCCNone
    kHCCFSpacing    = 0x02,  // 1 << kHCCSpacing
    kHCCFNonSpacing = 0x04,  // 1 << kHCCNonSpacing
    kHCCFDagesh     = 0x08   // 1 << kHCCDagesh
};

// We make some abbreviations so that the table below is more legible.
const uint8_t hcNo = kHCCNone;
const uint8_t hcSp = kHCCSpacing;
const uint8_t hcNS = kHCCNonSpacing;
const uint8_t hcDa = kHCCDagesh;

///////////////////////////////////////////////////////////////////////////////
// gHebrewCharClassTable
//
const uint8_t gHebrewCharClass[112] = 
{
    hcNo, hcNS, hcNS, hcNS, hcNS, hcNS, hcNS, hcNS, hcNS, hcNS, hcNS, hcNS, hcNS, hcNS, hcNS, hcNS, // 0x0590
    hcNS, hcNS, hcNo, hcNS, hcNS, hcNS, hcNS, hcNS, hcNS, hcNS, hcNS, hcNS, hcNS, hcNS, hcNS, hcNS, // 0x05A0
    hcNS, hcNS, hcNS, hcNS, hcNS, hcNS, hcNS, hcNS, hcNS, hcNS, hcNo, hcNS, hcDa, hcNS, hcSp, hcNS, // 0x05B0
    hcSp, hcNS, hcNS, hcSp, hcNS, hcNo, hcNo, hcNo, hcNo, hcNo, hcNo, hcNo, hcNo, hcNo, hcNo, hcNo, // 0x05C0
    hcSp, hcSp, hcSp, hcSp, hcSp, hcSp, hcSp, hcSp, hcSp, hcSp, hcSp, hcSp, hcSp, hcSp, hcSp, hcSp, // 0x05D0
    hcSp, hcSp, hcSp, hcSp, hcSp, hcSp, hcSp, hcSp, hcSp, hcSp, hcSp, hcNo, hcNo, hcNo, hcNo, hcNo, // 0x05E0
    hcSp, hcSp, hcSp, hcSp, hcSp, hcNo, hcNo, hcNo, hcNo, hcNo, hcNo, hcNo, hcNo, hcNo, hcNo, hcNo  // 0x05F0
};

///////////////////////////////////////////////////////////////////////////////
// gHebrewClusterTable
//
// Defines which classes of Hebrew characters can be part of a cluster.
// This is a map of HebrewCharClass to HebrewCharClass. The table refers
// to the pairing of char 1 with a succeeding char 2. Char 1 is represented
// by rows below, and char 2 is represented by columns.
// See the Unicode Standard, section 8.1.
//
const unsigned gHebrewClusterTable[4][4] = 
{
    { 0, 0, 0, 0 },
    { 0, 0, 1, 1 },  // kHCCSpacing / kHCCNonSpacing, kHCCSpacing / kHCCDagesh
    { 0, 0, 0, 0 },
    { 0, 0, 1, 0 }   // kHCCDagesh / kHCCSpacing
};

///////////////////////////////////////////////////////////////////////////////
// GetHebrewGlyphsForChars
//
// This is the Hebrew version of the general GetGlyphsForChar function, though
// it works on multiple chars. It merely does some possible filtering and then 
// calls GetGlyphsForChar.
//
eastl_size_t Typesetter::GetHebrewGlyphsForChars(const Char* pChar, eastl_size_t clusterSize, const AnalysisInfo* pAnalysisInfo, 
                                                  GlyphId* pGlyphIdArray, eastl_size_t& glyphCount)
{
    Char          charTemp[kMaxHebrewCharClusterSize];
    eastl_size_t  j, k;

    glyphCount = 0;

    // We don't convert non-final and final forms of letters based on the context.
    // We expect that the user has done that and if they want to use a non-final
    // character at the end of a word then we let them do so and we just display
    // that character. This refers to characters such as Kaf, Mem, Nun, and Pe.

    for(j = 0, k = 0; j < clusterSize; ++j, ++k)
    {
        const Char c = pChar[j];

        EA_ASSERT(IsCharHebrew(c));
        if((j == 0) && (gHebrewCharClass[c - 0x0590] == kHCCNonSpacing)) // If the first char is a decoration char...
        {
            // We prepend a character which is a circle implemented with dotted lines. 
            // It is the Unicode standard for generic base character to be represented
            // by such a dotted circle. It is a defacto standard that we add such a
            // character when none is provided. It makes the text look more sensible.
            charTemp[k++] = c;
            charTemp[k]   = 0x25CC; // If we can't use 0x25CC, we ought to try a space char.
        }
        else
            charTemp[k] = c;
    }

    for(j = 0; j < k; ) // Now 'k' is the new cluster size, though 99% of the time it will be equal to clusterSize.
    {
        j += GetGlyphsForChar(charTemp + j, k - j, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount, EATEXT_CHAR("\x25CB _o"), 4);
    }

    EA_ASSERT(glyphCount == clusterSize);
    return glyphCount;
}

///////////////////////////////////////////////////////////////////////////////
// AppendHebrewCharCluster
//
eastl_size_t Typesetter::AppendHebrewCharCluster(eastl_size_t iCharBegin, eastl_size_t charCount, 
                                                 const Char* pCharCluster, eastl_size_t clusterSize)
{
    // The 'iCharBegin' argument refers to the position of pCharCluster in mLineLayout.mCharArray. 
    // There is a possibility that pCharCluster doesn't point to mLineLayout.mCharArray[iCharBegin],
    // as we may be doing some kind of implicit substitution. Thus we have pCharCluster 
    // as an explicit parameter.

    const AnalysisInfo* const pAnalysisInfo = &mLineLayout.mAnalysisInfoArray[iCharBegin];
    GlyphId                   pGlyphIdArray[kMaxHebrewGlyphClusterSize];
    eastl_size_t              glyphCount = 0;
    eastl_size_t              glyphCountPrev = 0;
    eastl_size_t              charsEaten = 0;

    EA_ASSERT(clusterSize && ((iCharBegin + charCount) <= mLineLayout.mCharArray.size()));
    #ifdef EA_DEBUG
        memset(pGlyphIdArray, 0, sizeof(pGlyphIdArray));
    #endif

    for(eastl_size_t c = 0; c < clusterSize; c += charsEaten)
    {
        if(IsCharHebrew(*pCharCluster))
            charsEaten = GetHebrewGlyphsForChars(pCharCluster + c, clusterSize - c, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount);
        else
            charsEaten = GetGlyphsForChar(pCharCluster + c, clusterSize - c, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount);

        AppendGeneralGlyphCluster(iCharBegin, charCount, pCharCluster + c, charsEaten, 
                                  pGlyphIdArray + glyphCountPrev, glyphCount - glyphCountPrev, 
                                  pAnalysisInfo->mnBidiLevel);

        // Hebrew fonts have decorations that may need to be positionally adjusted.
        // We could do such adjustments with OpenType or with heuristics. The former
        // is more involved and slower but results in the best output. The latter
        // has the opposite characteristics. Right now we do general placement, but 
        // we ought to do some adjustments, such as the case whereby we have lone
        // diacritics that we added a 0x25CC char to.
        PlaceGeneralGlyphCluster(iCharBegin + c, charsEaten);

        glyphCountPrev = glyphCount;
    }

    // As it stands now, all chars must result in at least one glyph, though that 
    // one glyph could be a zero-width space character. Note that the render code
    // has the opportunity to remove such a "no-op" instruction from the display list.
    EA_ASSERT(glyphCount > 0);
    return glyphCount;
}

///////////////////////////////////////////////////////////////////////////////
// GetHebrewCharCluster
//
// We read a single character cluster. A cluster is defined by a set of 
// table-based combining rules whereby each character in the Hebrew block
// is given a category of 'none', 'spacing', 'non-spacing', or 'dagesh'.
//
// The return value is the number of chars eaten; clusterSize is the number of 
// chars generated. In the large majority of cases, they will be equal.
//
eastl_size_t Typesetter::GetHebrewCharCluster(eastl_size_t i, eastl_size_t iCharEnd, 
                                              Char* pCharCluster, eastl_size_t& clusterSize)
{
    EA_ASSERT((i < iCharEnd) && (iCharEnd <= mLineLayout.mCharArray.size()));

    clusterSize = 0;

    for(const Char* p = &mLineLayout.mCharArray[i], *pEnd = &mLineLayout.mCharArray[iCharEnd]; 
         (p < pEnd) && (clusterSize < kMaxHebrewCharClusterSize); ++p)
    {
        const Char c = *p;

        // If the character is non-Hebrew, it can't compose with Hebrew.
        // If the character is the first and it is a diacritic, it can't compose with succeeding Hebrew.
        const bool bCharIsHebrew = IsCharHebrew(c);

        if(!bCharIsHebrew || ((clusterSize == 0) && ((1 << gHebrewCharClass[c - 0x0590]) & (kHCCFNonSpacing | kHCCFDagesh))))
        {
            if(clusterSize == 0) // If this is the first char...
            {
                if(bCharIsHebrew)
                    pCharCluster[clusterSize++] = c;
                else
                    return GetGeneralCharCluster(i, iCharEnd, pCharCluster, clusterSize);
            }
            break;
        }
        else
        {
            if(clusterSize == 0)
                pCharCluster[clusterSize++] = c;
  
            EA_ASSERT(IsCharHebrew(*pCharCluster) && IsCharHebrew(c));

            const unsigned prevCharClass = gHebrewCharClass[*pCharCluster - 0x0590];
            const unsigned curCharClass  = gHebrewCharClass[c - 0x0590];

            EA_ASSERT((prevCharClass < 4) && (curCharClass < 4));

            if((clusterSize == 0) || gHebrewClusterTable[prevCharClass][curCharClass]) // If the char is the first char or can pair with the first char...
                pCharCluster[clusterSize++] = c;
            else
            {
                EA_ASSERT(clusterSize > 0);
                break;
            }
        }
    }

    EA_ASSERT(clusterSize > 0);
    return clusterSize; // We always have a 1:1 relationship between chars in the source and chars in the generated cluster.
}

///////////////////////////////////////////////////////////////////////////////
// ShapeHebrew
//
void Typesetter::ShapeHebrew(eastl_size_t iCharBegin, eastl_size_t iCharEnd)
{
    EA_ASSERT(iCharEnd <= mLineLayout.mCharArray.size());

    Char         pCharCluster[kMaxHebrewCharClusterSize];
    eastl_size_t clusterSize;
    eastl_size_t charCount;

    for(eastl_size_t i = iCharBegin; i < iCharEnd; i += charCount)
    {
        #ifdef EA_DEBUG
            memset(pCharCluster, 0, sizeof(pCharCluster));
        #endif

        charCount = GetHebrewCharCluster(i, iCharEnd, pCharCluster, clusterSize);
        AppendHebrewCharCluster(i, charCount, pCharCluster, clusterSize);
    }
}

} // namespace Text

} // namespace EA

///////////////////////////////////////////////////////////////////////////////
// EATextShapeIndic.cpp
//
// Written and maintained by Paul Pedriana.
//
///////////////////////////////////////////////////////////////////////////////

#include <EAText/EATextUnicode.h>
#include <EAText/EATextTypesetter.h>
#include EA_ASSERT_HEADER

namespace EA
{

namespace Text
{

void Typesetter::ShapeIndic(eastl_size_t iBegin, eastl_size_t iCharEnd)
{
    // To do: Complete this shaper.
    ShapeGeneral(iBegin, iCharEnd);
}

} // namespace Text

} // namespace EA

///////////////////////////////////////////////////////////////////////////////
// EATextScriptThai.cpp
//
// Written and maintained by Paul Pedriana.
//
///////////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
// The implementation here is strongly influenced by the document:
//     Thai Input and Output Methods
//     Translated from "Computer and Thai Language"
//     Translated by Chamrat Atsawaprecha
//     Feburary 12, 1992
//
// Modifications to accomodate the Unicode Standard 4.0 and modern layout
// issues have been made. Additionally, the TACTIS (Thai API Consortium/Thai
// Industrial Standard) is an influence, though mostly this influence is 
// referenced by the above-mentioned document.
//
// The variable names used here and the algorithms are taken more or less
// directly from the above-mentioned document.
//
///////////////////////////////////////////////////////////////////////////////

#include <EAText/EATextUnicode.h>
#include <EAText/EATextTypesetter.h>
#include <EAText/EATextScript.h>
#include <EAText/internal/EATextScriptThai.h>
#include EA_ASSERT_HEADER

namespace EA
{

namespace Text
{

const size_t kMaxThaiCharClusterSize  = 32; // In reality, valid clusters are only as many as 3 chars.
const size_t kMaxThaiGlyphClusterSize = 32; // In reality, valid clusters are only as many as 3 glyphs unless there is some unusual stuff happening such as ligatures.

// We make some abbreviations so that the table below is more legible.
const uint8_t tcCTRL    = kThaiCharClassCTRL;
const uint8_t tcNON     = kThaiCharClassNON;
const uint8_t tcCONS    = kThaiCharClassCONS;
const uint8_t tcLV      = kThaiCharClassLV;
const uint8_t tcFV1     = kThaiCharClassFV1;
const uint8_t tcFV2     = kThaiCharClassFV2;
const uint8_t tcFV3     = kThaiCharClassFV3;
const uint8_t tcAM      = kThaiCharClassAM;
const uint8_t tcBV1     = kThaiCharClassBV1;
const uint8_t tcBV2     = kThaiCharClassBV2;
const uint8_t tcBD      = kThaiCharClassBD;
const uint8_t tcTONE    = kThaiCharClassTONE;
const uint8_t tcAD1     = kThaiCharClassAD1;
const uint8_t tcAD2     = kThaiCharClassAD2;
const uint8_t tcAD3     = kThaiCharClassAD3;
const uint8_t tcAD4     = kThaiCharClassAD4;
const uint8_t tcAV1     = kThaiCharClassAV1;
const uint8_t tcAV2     = kThaiCharClassAV2;
const uint8_t tcAV3     = kThaiCharClassAV3;
const uint8_t tcBCON    = kThaiCharClassBCON;

///////////////////////////////////////////////////////////////////////////////
// gThaiCharClassTable
//
// Defines character classes for characters in Thai and Lao scripts.
// This is implemented as uint8_t instead of ThaiCharClass in order to 
// save memory used in case the compiler devotes more than 8 bits per entry.
//
const uint8_t gThaiCharClassTable[256] = 
{
    // Thai
     tcNON, tcCONS, tcCONS, tcCONS, tcCONS, tcCONS, tcCONS, tcCONS, tcCONS, tcCONS, tcCONS, tcCONS, tcCONS, tcCONS, tcCONS, tcCONS,  // 0x0E00
    tcCONS, tcCONS, tcCONS, tcCONS, tcCONS, tcCONS, tcCONS, tcCONS, tcCONS, tcCONS, tcCONS, tcCONS, tcCONS, tcCONS, tcCONS, tcCONS,  // 0x0E10
    tcCONS, tcCONS, tcCONS, tcCONS,  tcFV3, tcCONS,  tcFV3, tcCONS, tcCONS, tcCONS, tcCONS, tcCONS, tcCONS, tcCONS, tcCONS,  tcNON,  // 0x0E20
     tcFV1,  tcAV2,  tcFV1,   tcAM,  tcAV1,  tcAV3,  tcAV2,  tcAV3,  tcBV1,  tcBV2,   tcBD,  tcNON,  tcNON,  tcNON,  tcNON,  tcNON,  // 0x0E30
      tcLV,   tcLV,   tcLV,   tcLV,   tcLV,  tcFV2,  tcNON,  tcAD2, tcTONE, tcTONE, tcTONE, tcTONE,  tcAD1,  tcAD4,  tcAD3,  tcNON,  // 0x0E40
     tcNON,  tcNON,  tcNON,  tcNON,  tcNON,  tcNON,  tcNON,  tcNON,  tcNON,  tcNON,  tcNON,  tcNON,  tcNON,  tcNON,  tcNON, tcCTRL,  // 0x0E50
    tcCTRL, tcCTRL, tcCTRL, tcCTRL, tcCTRL, tcCTRL, tcCTRL, tcCTRL, tcCTRL, tcCTRL, tcCTRL, tcCTRL, tcCTRL, tcCTRL, tcCTRL, tcCTRL,  // 0x0E60
    tcCTRL, tcCTRL, tcCTRL, tcCTRL, tcCTRL, tcCTRL, tcCTRL, tcCTRL, tcCTRL, tcCTRL, tcCTRL, tcCTRL, tcCTRL, tcCTRL, tcCTRL, tcCTRL,  // 0x0E70
    
    // Lao
     tcNON, tcCONS, tcCONS,  tcNON, tcCONS,  tcNON,  tcNON, tcCONS, tcCONS,  tcNON, tcCONS,  tcNON,  tcNON, tcCONS,  tcNON,  tcNON,  // 0x0E80
     tcNON,  tcNON,  tcNON,  tcNON, tcCONS, tcCONS, tcCONS, tcCONS,  tcNON, tcCONS, tcCONS, tcCONS, tcCONS, tcCONS, tcCONS, tcCONS,  // 0x0E90
     tcNON, tcCONS, tcCONS, tcCONS,  tcNON, tcCONS,  tcNON, tcCONS,  tcNON,  tcNON, tcCONS, tcCONS,  tcNON, tcCONS, tcCONS,  tcNON,  // 0x0EA0
     tcFV1,  tcAV2,  tcFV1,   tcAM,  tcAV1,  tcAV3,  tcAV2,  tcAV3,  tcBV1,  tcBV2,  tcNON,  tcAV2, tcBCON,  tcFV3,  tcNON,  tcNON,  // 0x0EB0
      tcLV,   tcLV,   tcLV,   tcLV,   tcLV,  tcNON,  tcNON,  tcNON, tcTONE, tcTONE, tcTONE, tcTONE,  tcAD1,  tcAD4,  tcNON,  tcNON,  // 0x0EC0
     tcNON,  tcNON,  tcNON,  tcNON,  tcNON,  tcNON,  tcNON,  tcNON,  tcNON,  tcNON,  tcNON,  tcNON, tcCONS, tcCONS,  tcNON, tcCTRL,  // 0x0ED0
    tcCTRL, tcCTRL, tcCTRL, tcCTRL, tcCTRL, tcCTRL, tcCTRL, tcCTRL, tcCTRL, tcCTRL, tcCTRL, tcCTRL, tcCTRL, tcCTRL, tcCTRL, tcCTRL,  // 0x0EE0
    tcCTRL, tcCTRL, tcCTRL, tcCTRL, tcCTRL, tcCTRL, tcCTRL, tcCTRL, tcCTRL, tcCTRL, tcCTRL, tcCTRL, tcCTRL, tcCTRL, tcCTRL, tcCTRL   // 0x0EF0
};

///////////////////////////////////////////////////////////////////////////////
// ThaiCharLayoutFlags
//
// These are used to categorize characters for layout.
//
// See Section 4 of "Thai Input and Output Methods" for descriptions of 
// these classes.
//
enum ThaiCharLayoutFlag
{
    kThaiCharLayoutFlagNone = 0x0000,
    kThaiCharLayoutFlagNC   = 0x0001, // No-tail consonant
    kThaiCharLayoutFlagUC   = 0x0002, // Up-tail consonant
    kThaiCharLayoutFlagBC   = 0x0004, // Bot-tail consonant
    kThaiCharLayoutFlagSC   = 0x0008, // Split-tail consonant
    kThaiCharLayoutFlagAV   = 0x0010, // Above vowel
    kThaiCharLayoutFlagBV   = 0x0020, // Below vowel
    kThaiCharLayoutFlagTN   = 0x0040, // tfTN
    kThaiCharLayoutFlagAD   = 0x0080, // Above diacritic
    kThaiCharLayoutFlagBD   = 0x0100, // Below diacritic
    kThaiCharLayoutFlagAM   = 0x0200  // Sara Am
};

// We make some abbreviations so that the table below is more legible.
const uint16_t tfNo = kThaiCharLayoutFlagNone;
const uint16_t tfNC = kThaiCharLayoutFlagNC;
const uint16_t tfUC = kThaiCharLayoutFlagUC;
const uint16_t tfBC = kThaiCharLayoutFlagBC;
const uint16_t tfSC = kThaiCharLayoutFlagSC;
const uint16_t tfAV = kThaiCharLayoutFlagAV;
const uint16_t tfBV = kThaiCharLayoutFlagBV;
const uint16_t tfTN = kThaiCharLayoutFlagTN;
const uint16_t tfAD = kThaiCharLayoutFlagAD;
const uint16_t tfBD = kThaiCharLayoutFlagBD;
const uint16_t tfAM = kThaiCharLayoutFlagAM;

///////////////////////////////////////////////////////////////////////////////
// gThaiCharLayoutFlagsTable
//
// This is implemented as uint16_t instead of ThaiCharLayoutFlags in order to 
// save memory used in case the compiler devotes more than 16 bits per entry.
//
const uint16_t gThaiCharLayoutFlagsTable[256] = 
{
    // Thai
    tfNo, tfNC, tfNC, tfNC, tfNC, tfNC, tfNC, tfNC, tfNC, tfNC, tfNC, tfNC, tfNC, tfSC, tfBC, tfBC,  // 0x0E00
    tfSC, tfNC, tfNC, tfNC, tfNC, tfNC, tfNC, tfNC, tfNC, tfNC, tfNC, tfUC, tfNC, tfUC, tfNC, tfUC,  // 0x0E10
    tfNC, tfNC, tfNC, tfNC, tfNo, tfNC, tfNo, tfNC, tfNC, tfNC, tfNC, tfNC, tfUC, tfNC, tfNC, tfNo,  // 0x0E20
    tfNo, tfAV, tfNo, tfAM, tfAV, tfAV, tfAV, tfAV, tfBV, tfBV, tfBD, tfNo, tfNo, tfNo, tfNo, tfNo,  // 0x0E30
    tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfAD, tfTN, tfTN, tfTN, tfTN, tfAD, tfAD, tfAD, tfNo,  // 0x0E40
    tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo,  // 0x0E50
    tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo,  // 0x0E60
    tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo,  // 0x0E70
                                                                                                   
    // Lao                                                                                         
    tfNo, tfNC, tfNC, tfNo, tfNC, tfNo, tfNo, tfNC, tfNC, tfNo, tfNC, tfNo, tfNo, tfNC, tfNo, tfNo,  // 0x0E80
    tfNo, tfNo, tfNo, tfNo, tfNC, tfNC, tfNC, tfNC, tfNo, tfNC, tfNC, tfUC, tfNC, tfUC, tfNC, tfUC,  // 0x0E90
    tfNo, tfNC, tfUC, tfNC, tfNo, tfNC, tfNo, tfNC, tfNo, tfNo, tfNC, tfNC, tfNo, tfNC, tfNC, tfNo,  // 0x0EA0
    tfNo, tfAV, tfNo, tfAM, tfAV, tfAV, tfAV, tfAV, tfBV, tfBV, tfNo, tfAV, tfBD, tfNC, tfNo, tfNo,  // 0x0EB0
    tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfTN, tfTN, tfTN, tfTN, tfAD, tfAD, tfNo, tfNo,  // 0x0EC0
    tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNC, tfNC, tfNo, tfNo,  // 0x0ED0
    tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo,  // 0x0EE0
    tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo, tfNo   // 0x0EF0
};

///////////////////////////////////////////////////////////////////////////////
// gThaiCharPairingTable
//
// This is a table of ThaiCharClass/ThaiCharClass pairings and what their
// pairing means with respect to text editing and layout. The table refers
// to the pairing of char 1 with a succeeding char 2. Char 1 is represented
// by rows below, and char 2 is represented by columns.
//
// See Section 5.2 of "Thai Input and Output Methods" for descriptions of 
// these pairings and their meanings. Meanings are briefly described here:
//
//     ----------------------------------------------------------------------------------------------------
//     Value  Meaning                    Accept/Reject          Where to display if accepted
//                                  mode 0  mode 1  mode 2
//     ----------------------------------------------------------------------------------------------------
//     A      accept                accept  accept  accept      next display cell
//     C      accept (compose)      accept  accept  accept      same display cell as the leading character
//     S      strict mode reject    accept  accept  reject      next display cell
//     R      reject                accept  reject  reject      next display cell
//     X      accept (non-display)  accept  accept  accept      non-display
//
const char gThaiCharPairingTable[20][20] = 
{
   // CTRL NON  CONS LV   FV1  FV2  FV3  AM   BV1  BV2  BD   TONE AD1  AD2  AD3  AD4  AV1  AV2  AV3  BCON
    { 'X', 'A', 'A', 'A', 'A', 'A', 'A', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R' }, // CTRL
    { 'X', 'A', 'A', 'A', 'S', 'S', 'A', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R' }, // NON 
    { 'X', 'A', 'A', 'A', 'A', 'S', 'A', 'C', 'C', 'C', 'C', 'C', 'C', 'C', 'C', 'C', 'C', 'C', 'C', 'C' }, // CONS
    { 'X', 'S', 'A', 'S', 'S', 'S', 'S', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R' }, // LV  
    { 'X', 'A', 'A', 'A', 'A', 'S', 'A', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R' }, // FV1 
    { 'X', 'A', 'A', 'A', 'A', 'S', 'A', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R' }, // FV2 
    { 'X', 'A', 'A', 'A', 'S', 'A', 'S', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R' }, // FV3 
    { 'X', 'A', 'A', 'A', 'S', 'S', 'A', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R' }, // AM  
    { 'X', 'A', 'A', 'A', 'S', 'S', 'A', 'R', 'R', 'R', 'R', 'C', 'C', 'R', 'R', 'C', 'R', 'R', 'R', 'R' }, // BV1 
    { 'X', 'A', 'A', 'A', 'S', 'S', 'A', 'R', 'R', 'R', 'R', 'C', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R' }, // BV2 
    { 'X', 'A', 'A', 'A', 'S', 'S', 'A', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R' }, // BD  
    { 'X', 'A', 'A', 'A', 'A', 'A', 'A', 'C', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R' }, // TONE
    { 'X', 'A', 'A', 'A', 'S', 'S', 'A', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R' }, // AD1 
    { 'X', 'A', 'A', 'A', 'S', 'S', 'A', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R' }, // AD2 
    { 'X', 'A', 'A', 'A', 'S', 'S', 'A', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R' }, // AD3 
    { 'X', 'A', 'A', 'A', 'S', 'S', 'A', 'R', 'R', 'R', 'R', 'C', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R' }, // AD4 
    { 'X', 'A', 'A', 'A', 'S', 'S', 'A', 'R', 'R', 'R', 'R', 'C', 'C', 'R', 'R', 'C', 'R', 'R', 'R', 'R' }, // AV1 
    { 'X', 'A', 'A', 'A', 'S', 'S', 'A', 'R', 'R', 'R', 'R', 'C', 'R', 'R', 'R', 'R', 'R', 'R', 'R', 'R' }, // AV2 
    { 'X', 'A', 'A', 'A', 'S', 'S', 'A', 'R', 'R', 'R', 'R', 'C', 'R', 'C', 'R', 'R', 'R', 'R', 'R', 'R' }, // AV3 
    { 'X', 'A', 'A', 'A', 'A', 'S', 'A', 'C', 'C', 'C', 'R', 'C', 'R', 'R', 'R', 'C', 'C', 'C', 'C', 'R' }  // BCON
};

///////////////////////////////////////////////////////////////////////////////
// gThaiCharTable
//
// Thai is unusual in that its decoration characters have multiple representations
// in TrueType fonts. The Unicode standard specifies that there is a single 
// Mai Ek (0x0E48) character. However, a TrueType font will have multiple 
// representations of that character, with the extra representations residing
// in the 'private use' space around 0xF700. 
//
// Our ThaiCharAdjustment table is used to specify the alternative characters
// in this table.
//
// We stuff the alternate characters (0xF7__) into the unused upper 32 entries 
// of the Thai block. Lao doesn't need the same thing.
//
const Char gThaiCharTable[256] = 
{
    // Thai
    0x00A0, 0x0E01, 0x0E02, 0x0E03, 0x0E04, 0x0E05, 0x0E06, 0x0E07, 0x0E08, 0x0E09, 0x0E0A, 0x0E0B, 0x0E0C, 0x0E0D, 0x0E0E, 0x0E0F,  // 0x0E00
    0x0E10, 0x0E11, 0x0E12, 0x0E13, 0x0E14, 0x0E15, 0x0E16, 0x0E17, 0x0E18, 0x0E19, 0x0E1A, 0x0E1B, 0x0E1C, 0x0E1D, 0x0E1E, 0x0E1F,  // 0x0E10
    0x0E20, 0x0E21, 0x0E22, 0x0E23, 0x0E24, 0x0E25, 0x0E26, 0x0E27, 0x0E28, 0x0E29, 0x0E2A, 0x0E2B, 0x0E2C, 0x0E2D, 0x0E2E, 0x0E2F,  // 0x0E20
    0x0E30, 0x0E31, 0x0E32, 0x0E33, 0x0E34, 0x0E35, 0x0E36, 0x0E37, 0x0E38, 0x0E39, 0x0E3A,      0,      0,      0,      0, 0x0E3F,  // 0x0E30
    0x0E40, 0x0E41, 0x0E42, 0x0E43, 0x0E44, 0x0E45, 0x0E46, 0x0E47, 0x0E48, 0x0E49, 0x0E4A, 0x0E4B, 0x0E4C, 0x0E4D, 0x0E4E, 0x0E4F,  // 0x0E40
    0x0E50, 0x0E51, 0x0E52, 0x0E53, 0x0E54, 0x0E55, 0x0E56, 0x0E57, 0x0E58, 0x0E59, 0x0E5A, 0x0E5B, 0xF718, 0xF719, 0xF71A,      0,  // 0x0E50
    0xF700, 0xF701, 0xF702, 0xF703, 0xF704, 0x2026, 0xF705, 0xF706, 0xF707, 0xF708, 0xF709, 0xF70A, 0xF70B, 0xF70C, 0xF70D, 0xF70E,  // 0x0E60
    0xF70F, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014, 0xF710, 0xF711, 0xF712, 0xF713, 0xF714, 0xF715, 0xF716, 0xF717,  // 0x0E70
    
    // Lao
    0x0020, 0x0E81, 0x0E82,      0, 0x0E84,      0,      0, 0x0E87, 0x0E88,      0, 0x0E8A,      0,      0, 0x0E8D,      0,      0,  // 0x0E80
         0,      0,      0,      0, 0x0E94, 0x0E95, 0x0E96, 0x0E97,      0, 0x0E99, 0x0E9A, 0x0E9B, 0x0E9C, 0x0E9D, 0x0E9E, 0x0E9F,  // 0x0E90
         0, 0x0EA1, 0x0EA2, 0x0EA3,      0, 0x0EA5,      0, 0x0EA7,      0,      0, 0x0EAA, 0x0EAB,      0, 0x0EAD, 0x0EAE, 0x0EAF,  // 0x0EA0
    0x0EB0, 0x0EB1, 0x0EB2, 0x0EB3, 0x0EB4, 0x0EB5, 0x0EB6, 0x0EB7, 0x0EB8, 0x0EB9,      0, 0x0EBB, 0x0EBC, 0x0EBD,      0,      0,  // 0x0EB0
    0x0EC0, 0x0EC1, 0x0EC2, 0x0EC3, 0x0EC4,      0, 0x0EC6,      0, 0x0EC8, 0x0EC9, 0x0ECA, 0x0ECB, 0x0ECC, 0x0ECD,      0,      0,  // 0x0EC0
    0x0ED0, 0x0ED1, 0x0ED2, 0x0ED3, 0x0ED4, 0x0ED5, 0x0ED6, 0x0ED7, 0x0ED8, 0x0ED9,      0,      0, 0x0EDC, 0x0EDD,      0,      0   // 0x0ED0
};

///////////////////////////////////////////////////////////////////////////////
// ThaiCharAdjustment
//
// Thai is unusual in that its decoration characters have multiple representations
// in TrueType fonts. The Unicode standard specifies that there is a single 
// Mai Ek (0x0E48) character. However, a TrueType font will have multiple 
// representations of that character, with the extra representations residing
// in the 'private use' space around 0xF700. 
//
// ThaiCharAdjustment table is used to specify such alternative characters via 
// indexes into gThaiCharTable.
//
struct ThaiCharAdjustment
{
public:
    uint8_t mStart_TONE_AD;
    uint8_t mStart_AV;
    uint8_t mStart_BV_BD;
    uint8_t mStart_TailCutCons;

    uint8_t mShiftDown_TONE_AD[8];
    uint8_t mShiftDownLeft_TONE_AD[8];
    uint8_t mShiftLeft_TONE_AD[8];
    uint8_t mShiftLeft_AV[7];
    uint8_t mShiftDown_BV_BD[3];
    uint8_t mTailCutCons[4];

    uint8_t mAmComp[2];

public:
    uint8_t shiftdown_tone_ad(eastl_size_t i)     const { return mShiftDown_TONE_AD    [i - mStart_TONE_AD];     } 
    uint8_t shiftdownleft_tone_ad(eastl_size_t i) const { return mShiftDownLeft_TONE_AD[i - mStart_TONE_AD];     }
    uint8_t shiftleft_tone_ad(eastl_size_t i)     const { return mShiftLeft_TONE_AD    [i - mStart_TONE_AD];     }
    uint8_t shiftleft_av(eastl_size_t i)          const { return mShiftLeft_AV         [i - mStart_AV];          }
    uint8_t shiftdown_bv_bd(eastl_size_t i)       const { return mShiftDown_BV_BD      [i - mStart_BV_BD];       }
    uint8_t tailcutcons(eastl_size_t i)           const { return mTailCutCons          [i - mStart_TailCutCons]; }
};

static const ThaiCharAdjustment gThaiCharAdjustment = 
{
    0x47, 0x31, 0x38, 0x0D,
    { 0x47, 0x6B, 0x6C, 0x6D, 0x6E, 0x6F, 0x4D, 0x4E },
    { 0x7A, 0x66, 0x67, 0x68, 0x69, 0x6A, 0x79, 0x4E },
    { 0x7A, 0x7B, 0x7C, 0x7D, 0x7E, 0x7F, 0x79, 0x4E },
    { 0x78, 0xA0, 0xA0, 0x61, 0x62, 0x63, 0x64 },
    { 0x5C, 0x5D, 0x5E },
    { 0x70, 0xA0, 0xA0, 0x60 },
    { 0x4D, 0x32 }
};

static const ThaiCharAdjustment gLaoCharAdjustment = 
{
    0xC7, 0xB1, 0xB8, 0x8D,
    { 0xC7, 0xC8, 0xC9, 0xCA, 0xCB, 0xCC, 0xCD, 0xCE },
    { 0xC7, 0xC8, 0xC9, 0xCA, 0xCB, 0xCC, 0xCD, 0xCE },
    { 0xC7, 0xC8, 0xC9, 0xCA, 0xCB, 0xCC, 0xCD, 0xCE },
    { 0xB1, 0xA0, 0xA0, 0xB4, 0xB5, 0xB6, 0xB7 },
    { 0xB8, 0xB9, 0xA0 },
    { 0x8D, 0xA0, 0xA0, 0x90 },
    { 0xCD, 0xB2 }
};

inline eastl_size_t GetThaiTableIndex(Char c)
{
    return (c - 0x0E00);
}

inline bool IsCharThaiLao(Char c)
{
    return ((unsigned)c - 0x0E00u) < (0x0F00u - 0x0E00u); // Faster way of saying (c >= 0x0E00 && c < 0x0F00)
}

inline ThaiCharClass GetThaiCharClass(Char c)
{
    return (IsCharThaiLao(c) ? (ThaiCharClass)gThaiCharClassTable[c - 0x0E00] : kThaiCharClassNON);
}

inline bool IsThaiCharLayoutFlag(Char c, unsigned flags)
{
    // To consider: We can probably remove the IsCharThaiLao check if we can guarantee 
    // the input char is always Thai/Lao.
    // return (IsCharThaiLao(c) ? ((gThaiCharLayoutFlagsTable[c - 0x0E00] & flags) != 0) : false);

    EA_ASSERT(IsCharThaiLao(c));
    return ((gThaiCharLayoutFlagsTable[c - 0x0E00] & flags) != 0);
}

inline char GetThaiCharPairingResult(Char c0, Char c1)
{
    return gThaiCharPairingTable[GetThaiCharClass(c0)][GetThaiCharClass(c1)];
}

///////////////////////////////////////////////////////////////////////////////
// GetThaiGlyphs
//
eastl_size_t Typesetter::GetThaiGlyphs(eastl_size_t i, const Char* pChar, eastl_size_t clusterSize, GlyphId* pGlyphIdArray)
{
    // The 'i' argument refers to the position of pChar in mLineLayout.mCharArray. 
    // There is a possibility that pChar doesn't point to mLineLayout.mCharArray[i],
    // as we may be doing some kind of implicit substitution. Thus we have pChar 
    // as an explicit parameter.

    eastl_size_t glyphCount = 0;
    const AnalysisInfo* const pAnalysisInfo = &mLineLayout.mAnalysisInfoArray[i];
    const ThaiCharAdjustment* const pTable = IsCharThai(*pChar) ? &gThaiCharAdjustment : &gLaoCharAdjustment;

    switch (clusterSize)
    {
        case 1:
        {
            // Any kind of decoration character must be preceded by a base character.
            if(IsThaiCharLayoutFlag(pChar[0], tfAV | tfBV | tfTN | tfAD | tfBD | tfAM))
            {
                // We prepend a character which is a circle implemented with dotted lines. 
                // It is the Unicode standard for generic base character to be represented
                // by such a dotted circle. It is a defacto standard that we prepend such 
                // a character when none is provided. It makes the text look more sensible.
                const Char cDottedCircle = 0x25CC; // If we can't use 0x25CC, we ought to try a space char.
                GetGlyphsForChar(&cDottedCircle, 1, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount, EATEXT_CHAR("\x25CB _o"), 4);
            }

            GetGlyphsForChar(&gThaiCharTable[GetThaiTableIndex(pChar[0])], 1, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount);

            break;
        }

        case 2:
        {
            if(IsThaiCharLayoutFlag(pChar[0], tfNC | tfBC | tfSC) &&
               IsThaiCharLayoutFlag(pChar[1], tfAM))
            {
                GetGlyphsForChar(&gThaiCharTable[GetThaiTableIndex(pChar[0])], 1, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount);
                GetGlyphsForChar(&gThaiCharTable[pTable->mAmComp[0]],          1, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount);
                GetGlyphsForChar(&gThaiCharTable[pTable->mAmComp[1]],          1, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount);
            }
            else if(IsThaiCharLayoutFlag(pChar[0], tfUC) &&
                    IsThaiCharLayoutFlag(pChar[1], tfAM))
            {
                GetGlyphsForChar(&gThaiCharTable[GetThaiTableIndex(pChar[0])],                   1, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount);
                GetGlyphsForChar(&gThaiCharTable[pTable->shiftleft_tone_ad(pTable->mAmComp[0])], 1, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount);
                GetGlyphsForChar(&gThaiCharTable[pTable->mAmComp[1]],                            1, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount);
            }
            else if(IsThaiCharLayoutFlag(pChar[0], tfNC | tfBC | tfSC) &&
                    IsThaiCharLayoutFlag(pChar[1], tfAV))
            {
                GetGlyphsForChar(&gThaiCharTable[GetThaiTableIndex(pChar[0])], 1, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount);
                GetGlyphsForChar(&gThaiCharTable[GetThaiTableIndex(pChar[1])], 1, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount);
            }
            else if(IsThaiCharLayoutFlag(pChar[0], tfNC | tfBC | tfSC) &&
                    IsThaiCharLayoutFlag(pChar[1], tfAD | tfTN))
            {
                GetGlyphsForChar(&gThaiCharTable[GetThaiTableIndex(pChar[0])],                            1, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount);
                GetGlyphsForChar(&gThaiCharTable[pTable->shiftdown_tone_ad(GetThaiTableIndex(pChar[1]))], 1, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount);
            }
            else if(IsThaiCharLayoutFlag(pChar[0], tfUC) &&
                    IsThaiCharLayoutFlag(pChar[1], tfAV))
            {
                GetGlyphsForChar(&gThaiCharTable[GetThaiTableIndex(pChar[0])],                       1, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount);
                GetGlyphsForChar(&gThaiCharTable[pTable->shiftleft_av(GetThaiTableIndex(pChar[1]))], 1, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount);
            }
            else if(IsThaiCharLayoutFlag(pChar[0], tfUC) &&
                    IsThaiCharLayoutFlag(pChar[1], tfAD | tfTN))
            {
                GetGlyphsForChar(&gThaiCharTable[GetThaiTableIndex(pChar[0])],                                1, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount);
                GetGlyphsForChar(&gThaiCharTable[pTable->shiftdownleft_tone_ad(GetThaiTableIndex(pChar[1]))], 1, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount);
            }
            else if(IsThaiCharLayoutFlag(pChar[0], tfNC | tfUC) &&
                    IsThaiCharLayoutFlag(pChar[1], tfBV | tfBD))
            {
                GetGlyphsForChar(&gThaiCharTable[GetThaiTableIndex(pChar[0])], 1, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount);
                GetGlyphsForChar(&gThaiCharTable[GetThaiTableIndex(pChar[1])], 1, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount);
            }
            else if(IsThaiCharLayoutFlag(pChar[0], tfBC) &&
                    IsThaiCharLayoutFlag(pChar[1], tfBV | tfBD))
            {
                GetGlyphsForChar(&gThaiCharTable[GetThaiTableIndex(pChar[0])],                          1, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount);
                GetGlyphsForChar(&gThaiCharTable[pTable->shiftdown_bv_bd(GetThaiTableIndex(pChar[1]))], 1, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount);
            }
            else if(IsThaiCharLayoutFlag(pChar[0], tfSC) &&
                    IsThaiCharLayoutFlag(pChar[1], tfBV | tfBD))
            {
                GetGlyphsForChar(&gThaiCharTable[pTable->tailcutcons(GetThaiTableIndex(pChar[0]))], 1, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount);
                GetGlyphsForChar(&gThaiCharTable[GetThaiTableIndex(pChar[1])],                      1, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount);
            }
            else
            {
                // See comments above regarding char 0x25CC. 
                const Char cDottedCircle = 0x25CC; // If we can't use 0x25CC, we ought to try a space char.
                GetGlyphsForChar(&cDottedCircle,                               1, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount, EATEXT_CHAR("\x25CB _o"), 4);
                GetGlyphsForChar(&gThaiCharTable[GetThaiTableIndex(pChar[0])], 1, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount);
                GetGlyphsForChar(&gThaiCharTable[GetThaiTableIndex(pChar[1])], 1, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount);
            }

            break;
        }

        case 3:
        {
            if(IsThaiCharLayoutFlag(pChar[0], tfNC | tfBC | tfSC) &&
               IsThaiCharLayoutFlag(pChar[1], tfTN) &&
               IsThaiCharLayoutFlag(pChar[2], tfAM))
            {
                GetGlyphsForChar(&gThaiCharTable[GetThaiTableIndex(pChar[0])],  1, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount);
                GetGlyphsForChar(&gThaiCharTable[pTable->mAmComp[0]],           1, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount);
                GetGlyphsForChar(&gThaiCharTable[GetThaiTableIndex(pChar[1])],  1, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount);
                GetGlyphsForChar(&gThaiCharTable[pTable->mAmComp[1]],           1, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount);
            }
            else if(IsThaiCharLayoutFlag(pChar[0], tfUC) &&
                    IsThaiCharLayoutFlag(pChar[1], tfTN) &&
                    IsThaiCharLayoutFlag(pChar[2], tfAM))
            {
                GetGlyphsForChar(&gThaiCharTable[GetThaiTableIndex(pChar[0])],                            1, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount);
                GetGlyphsForChar(&gThaiCharTable[pTable->shiftleft_tone_ad(pTable->mAmComp[0])],          1, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount);
                GetGlyphsForChar(&gThaiCharTable[pTable->shiftleft_tone_ad(GetThaiTableIndex(pChar[1]))], 1, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount);
                GetGlyphsForChar(&gThaiCharTable[pTable->mAmComp[1]],                                     1, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount);
            }
            else if(IsThaiCharLayoutFlag(pChar[0], tfUC) &&
                    IsThaiCharLayoutFlag(pChar[1], tfAV) &&
                    IsThaiCharLayoutFlag(pChar[2], tfAD | tfTN))
            {
                GetGlyphsForChar(&gThaiCharTable[GetThaiTableIndex(pChar[0])],                            1, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount);
                GetGlyphsForChar(&gThaiCharTable[pTable->shiftleft_av(GetThaiTableIndex(pChar[1]))],      1, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount);
                GetGlyphsForChar(&gThaiCharTable[pTable->shiftleft_tone_ad(GetThaiTableIndex(pChar[2]))], 1, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount);
            }
            else if(IsThaiCharLayoutFlag(pChar[0], tfUC) &&
                    IsThaiCharLayoutFlag(pChar[1], tfBV) &&
                    IsThaiCharLayoutFlag(pChar[2], tfAD | tfTN))
            {
                GetGlyphsForChar(&gThaiCharTable[GetThaiTableIndex(pChar[0])],                                1, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount);
                GetGlyphsForChar(&gThaiCharTable[GetThaiTableIndex(pChar[1])],                                1, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount);
                GetGlyphsForChar(&gThaiCharTable[pTable->shiftdownleft_tone_ad(GetThaiTableIndex(pChar[2]))], 1, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount);
            }
            else if(IsThaiCharLayoutFlag(pChar[0], tfNC) &&
                    IsThaiCharLayoutFlag(pChar[1], tfBV) &&
                    IsThaiCharLayoutFlag(pChar[2], tfAD | tfTN))
            {
                GetGlyphsForChar(&gThaiCharTable[GetThaiTableIndex(pChar[0])],                            1, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount);
                GetGlyphsForChar(&gThaiCharTable[GetThaiTableIndex(pChar[1])],                            1, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount);
                GetGlyphsForChar(&gThaiCharTable[pTable->shiftdown_tone_ad(GetThaiTableIndex(pChar[2]))], 1, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount);
            }
            else if(IsThaiCharLayoutFlag(pChar[0], tfSC) &&
                    IsThaiCharLayoutFlag(pChar[1], tfBV) &&
                    IsThaiCharLayoutFlag(pChar[2], tfAD | tfTN))
            {
                GetGlyphsForChar(&gThaiCharTable[pTable->tailcutcons(GetThaiTableIndex(pChar[0]))],       1, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount);
                GetGlyphsForChar(&gThaiCharTable[GetThaiTableIndex(pChar[1])],                            1, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount);
                GetGlyphsForChar(&gThaiCharTable[pTable->shiftdown_tone_ad(GetThaiTableIndex(pChar[2]))], 1, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount);
            }
            else if(IsThaiCharLayoutFlag(pChar[0], tfBC) &&
                    IsThaiCharLayoutFlag(pChar[1], tfBV) &&
                    IsThaiCharLayoutFlag(pChar[2], tfAD | tfTN))
            {
                GetGlyphsForChar(&gThaiCharTable[GetThaiTableIndex(pChar[0])],                            1, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount);
                GetGlyphsForChar(&gThaiCharTable[pTable->shiftdown_bv_bd(GetThaiTableIndex(pChar[1]))],   1, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount);
                GetGlyphsForChar(&gThaiCharTable[pTable->shiftdown_tone_ad(GetThaiTableIndex(pChar[2]))], 1, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount);
            }
            else
            {
                for(eastl_size_t j = 0; j < 3; j++)
                    GetGlyphsForChar(&gThaiCharTable[GetThaiTableIndex(pChar[j])], 1, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount);
            }
        }
        break;

        case 4:
        default:
        {
            // Call ourselves recursively for the first three glyphs, then manually add on
            // any trailing glyphs without any selection/placement intelligence.
            glyphCount = GetThaiGlyphs(i, pChar, 3, pGlyphIdArray);

            for(eastl_size_t j = 3; j < clusterSize; j++)
                GetGlyphsForChar(&gThaiCharTable[GetThaiTableIndex(pChar[j])], 1, pAnalysisInfo, pGlyphIdArray + glyphCount, glyphCount);

            break;
        }
    }

    return glyphCount;
}

///////////////////////////////////////////////////////////////////////////////
// AppendThaiCharCluster
//
eastl_size_t Typesetter::AppendThaiCharCluster(eastl_size_t iCharBegin, eastl_size_t charCount, 
                                                 const Char* pCharCluster, eastl_size_t clusterSize)
{
    // The 'iCharBegin' argument refers to the position of pCharCluster in mLineLayout.mCharArray. 
    // There is a possibility that pCharCluster doesn't point to mLineLayout.mCharArray[iCharBegin],
    // as we may be doing some kind of implicit substitution. Thus we have pCharCluster 
    // as an explicit parameter.

    const AnalysisInfo* const pAnalysisInfo = &mLineLayout.mAnalysisInfoArray[iCharBegin];
    GlyphId                   pGlyphIdArray[kMaxThaiGlyphClusterSize];
    eastl_size_t              glyphCount = 0;

    EA_ASSERT(clusterSize && ((iCharBegin + clusterSize) <= mLineLayout.mCharArray.size()));

    if(IsCharThaiLao(*pCharCluster)) // If the cluster is using Thai or Lao script...
        glyphCount = GetThaiGlyphs(iCharBegin, pCharCluster, clusterSize, pGlyphIdArray);
    else
    {
        // In this case we choose glyphs as if doing general glyph shaping. 
        // We just convert the Unicode Chars to glyphs.
        for(eastl_size_t i = 0; i < clusterSize; )
            i += GetGlyphsForChar(pCharCluster + i, clusterSize - i, &mLineLayout.mAnalysisInfoArray[i], pGlyphIdArray + glyphCount, glyphCount);
    }

    AppendGeneralGlyphCluster(iCharBegin, charCount, pCharCluster, charCount, 
                                pGlyphIdArray, glyphCount, pAnalysisInfo->mnBidiLevel);

    PlaceGeneralGlyphCluster(iCharBegin, charCount);

    // As it stands now, all chars must result in at least one glyph, though that 
    // one glyph could be a zero-width space character. Note that the render code
    // has the opportunity to remove such a "no-op" instruction from the display list.
    EA_ASSERT(glyphCount > 0);
    return glyphCount;
}

///////////////////////////////////////////////////////////////////////////////
// GetThaiCharCluster
//
// The return value is the number of chars eaten; clusterSize is the number of 
// chars generated. In the large majority of cases, they will be equal.
//
eastl_size_t Typesetter::GetThaiCharCluster(eastl_size_t i, eastl_size_t iCharEnd, 
                                              Char* pCharCluster, eastl_size_t& clusterSize)
{
    EA_ASSERT((i < iCharEnd) && (iCharEnd <= mLineLayout.mCharArray.size()));

    Script clusterScript = kScriptUnknown;
    Char   cPrev = 0;

    clusterSize = 0;

    for(const Char* p = &mLineLayout.mCharArray[i], *pEnd = &mLineLayout.mCharArray[iCharEnd]; 
            (p < pEnd) && (clusterSize < kMaxThaiCharClusterSize); ++p)
    {
        const Char   c      = *p;
        const Script script = GetScriptFromChar(c);

        EA_ASSERT(script != kScriptUnknown);
        if(clusterScript == kScriptUnknown)
           clusterScript = script;

        if((script == clusterScript) && ((clusterSize == 0) || (GetThaiCharPairingResult(cPrev, c) == 'C'))) // If this is the first char of the cluster or is a composed char with the previous char(s)...
        {
            pCharCluster[clusterSize++] = c;
            cPrev = c;
        }
        else
            break;
    }

    EA_ASSERT(clusterSize > 0);
    return clusterSize;
}

///////////////////////////////////////////////////////////////////////////////
// ShapeThai
//
// Thai is one of the most complicated of the scripts to shape. It involves
// a number of glyph substitution scenarios that can be dealt only by 
// table-based approaches.
//
void Typesetter::ShapeThai(eastl_size_t iCharBegin, eastl_size_t iCharEnd)
{
    EA_ASSERT(iCharEnd <= mLineLayout.mCharArray.size());

    Char         pCharCluster[kMaxThaiCharClusterSize];
    eastl_size_t clusterSize;
    eastl_size_t charCount;

    for(eastl_size_t i = iCharBegin; i < iCharEnd; i += charCount)
    {
        #ifdef EA_DEBUG
            memset(pCharCluster, 0, sizeof(pCharCluster));
        #endif

        charCount = GetThaiCharCluster(i, iCharEnd, pCharCluster, clusterSize);
        AppendThaiCharCluster(i, charCount, pCharCluster, clusterSize);
    }
}

} // namespace Text

} // namespace EA

///////////////////////////////////////////////////////////////////////////////
// EATextSquish.cpp
//
// By Sumedha Kshirsagar, Paul Pedriana
///////////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
// To do: Replace with an optimized DXT encoder.
//
///////////////////////////////////////////////////////////////////////////////

   
#include <EAText/internal/EATextSquish.h>
#include <EASTL/algorithm.h>
#include <math.h>

#ifndef FLT_EPSILON
    #define FLT_EPSILON 1.192092896e-07f // smallest such that 1.0+FLT_EPSILON != 1.0
#endif
#ifndef FLT_MAX
    #define FLT_MAX     3.402823466e+38f // max floating point value
#endif

namespace EATextSquish
{

class Vec3
{
public:
    typedef Vec3 const& Arg;

    Vec3()
    {}

    explicit Vec3( float a )
    {
        m_x = a;
        m_y = a;
        m_z = a;
    }

    Vec3( float a, float b, float c )
    {
        m_x = a;
        m_y = b;
        m_z = c;
    }
    
    float X() const { return m_x; }
    float Y() const { return m_y; }
    float Z() const { return m_z; }
    
    Vec3 operator-() const
    {
        return Vec3( -m_x, -m_y, -m_z );
    }
    
    Vec3& operator+=( Arg v )
    {
        m_x += v.m_x;
        m_y += v.m_y;
        m_z += v.m_z;
        return *this;
    }
    
    Vec3& operator-=( Arg v )
    {
        m_x -= v.m_x;
        m_y -= v.m_y;
        m_z -= v.m_z;
        return *this;
    }
    
    Vec3& operator*=( Arg v )
    {
        m_x *= v.m_x;
        m_y *= v.m_y;
        m_z *= v.m_z;
        return *this;
    }
    
    Vec3& operator*=( float s )
    {
        m_x *= s;
        m_y *= s;
        m_z *= s;
        return *this;
    }
    
    Vec3& operator/=( Arg v )
    {
        m_x /= v.m_x;
        m_y /= v.m_y;
        m_z /= v.m_z;
        return *this;
    }
    
    Vec3& operator/=( float s )
    {
        float t = 1.0f/s;
        m_x *= t;
        m_y *= t;
        m_z *= t;
        return *this;
    }
    
    friend Vec3 operator+( Arg left, Arg right )
    {
        Vec3 copy( left );
        return copy += right;
    }
    
    friend Vec3 operator-( Arg left, Arg right )
    {
        Vec3 copy( left );
        return copy -= right;
    }
    
    friend Vec3 operator*( Arg left, Arg right )
    {
        Vec3 copy( left );
        return copy *= right;
    }
    
    friend Vec3 operator*( Arg left, float right )
    {
        Vec3 copy( left );
        return copy *= right;
    }
    
    friend Vec3 operator*( float left, Arg right )
    {
        Vec3 copy( right );
        return copy *= left;
    }
    
    friend Vec3 operator/( Arg left, Arg right )
    {
        Vec3 copy( left );
        return copy /= right;
    }
    
    friend Vec3 operator/( Arg left, float right )
    {
        Vec3 copy( left );
        return copy /= right;
    }
    
    friend float Dot( Arg left, Arg right )
    {
        return left.m_x*right.m_x + left.m_y*right.m_y + left.m_z*right.m_z;
    }
    
    friend Vec3 Min( Arg left, Arg right )
    {
        return Vec3(
            eastl::min_alt( left.m_x, right.m_x ), 
            eastl::min_alt( left.m_y, right.m_y ), 
            eastl::min_alt( left.m_z, right.m_z )
        );
    }

    friend Vec3 Max( Arg left, Arg right )
    {
        return Vec3(
            eastl::max_alt( left.m_x, right.m_x ), 
            eastl::max_alt( left.m_y, right.m_y ), 
            eastl::max_alt( left.m_z, right.m_z )
        );
    }

    friend Vec3 Floor( Arg v )
    {
        return Vec3(
            (float)floor( v.m_x ), 
            (float)floor( v.m_y ), 
            (float)floor( v.m_z )
        );
    }

private:
    float m_x;
    float m_y;
    float m_z;
};

class Sym3x3
{
public:
    Sym3x3()
    {}

    Sym3x3( float a )
    {
        for( int i = 0; i < 6; ++i )
            m_x[i] = a;
    }

    float operator[]( int index ) const
    {
        return m_x[index];
    }

    float& operator[]( int index )
    {
        return m_x[index];
    }

private:
    float m_x[6];
};

class ColorSet
{
public:
    ColorSet( const uint8_t* pARGB, uint32_t nSourceStride, uint32_t nImageSize);

    int          GetCount() const { return m_count; }
    const Vec3*  GetPoints() const { return m_points; }
    const float* GetWeights() const { return m_weights; }
    bool         IsTransparent() const { return m_transparent; }

    void RemapIndices( const uint8_t* source, uint8_t* target ) const;

private:
    int     m_count;
    Vec3    m_points[16];
    float   m_weights[16];
    int     m_remap[16];
    bool    m_transparent;
};

class ColourFit
{
public:
    ColourFit( const ColorSet* colours);
    virtual ~ColourFit() { }

    void Compress( void* block );

protected:
    virtual void Compress4( void* block ) = 0;

    const ColorSet* m_colours;
    int m_flags;
};

class ClusterFit : public ColourFit
{
public:
    ClusterFit( ColorSet const* colours);

    virtual void Compress4( void* block );

private:
    void  Reorder( Vec3::Arg principle );
    float SolveLeastSquares( Vec3& start, Vec3& end ) const;

    Vec3    m_principle;
    Vec3    m_weighted[16];
    Vec3    m_unweighted[16];
    float   m_weights[16];
    Vec3    m_metric;
    float   m_alpha[16];
    float   m_beta[16];
    Vec3    m_xxsum;
    float   m_besterror;
    int     m_order[16];
};

struct SourceBlock
{
    uint8_t start;
    uint8_t end;
    uint8_t error;
};

struct SingleColourLookup
{
    SourceBlock sources[4];
};

class SingleColourFit : public ColourFit
{
public:
    SingleColourFit( ColorSet const* colours);

    virtual void Compress4( void* block ); 
   
private:
    void ComputeEndPoints( int count, SingleColourLookup const* const* lookups );
    
    uint8_t m_colour[3];
    Vec3    m_start;
    Vec3    m_end;
    uint8_t m_index;
    int     m_error;
    int     m_besterror;
};

Sym3x3 ComputeWeightedCovariance( int n, Vec3 const* points, float const* weights );
Vec3 ComputePrincipleComponent( Sym3x3 const& matrix );

    #if   defined(EA_SYSTEM_BIG_ENDIAN)
    #else
    #endif
    #if   defined(EA_SYSTEM_BIG_ENDIAN)
    #else
    #endif

Sym3x3 ComputeWeightedCovariance( int n, Vec3 const* points, float const* weights );

Vec3 ComputePrincipleComponent( Sym3x3 const& matrix );

#include "internal/SingleColorLookup.inl"

    #if defined(EA_SYSTEM_BIG_ENDIAN)
    #else
    #endif

void Compress(const uint8_t* pSourceARGB, void* pDestination, uint32_t nSourceStride, uint32_t nImageSize);

} // namespace EATextSquish

///////////////////////////////////////////////////////////////////////////////
// EATextStream.cpp
//
// Written and maintained by Paul Pedriana.
//
///////////////////////////////////////////////////////////////////////////////

#include <EAText/internal/EATextStream.h>
#include <EAText/internal/EATextCoreAllocatorNew.h>
#include <coreallocator/icoreallocator_interface.h>
#include <coreallocator/icoreallocatormacros.h>

namespace EA
{

namespace IO
{

} // namespace Text

} // namespace EA

namespace EA
{
namespace Text
{

bool Layout::TextPositionToDisplayPosition(uint32_t nTextPosition, bool bTrueIfLeadingFalseIfTrailing, const uint32_t* pGlyphIndexArray, uint32_t nGlyphIndexArraySize, const GlyphAttributes* pGlyphAttributesArray, uint32_t nGlyphAttributesArraySize, Point& ptDisplayPosition)
{
	if (bTrueIfLeadingFalseIfTrailing)
		nTextPosition++;
	if (nTextPosition < nGlyphIndexArraySize)
	{
		const GlyphAttributes& ga = pGlyphAttributesArray[pGlyphIndexArray[nTextPosition]];
		ptDisplayPosition.mX = ga.mfPenX;
		ptDisplayPosition.mY = ga.mfPenY;
	}
	else
	{
		const GlyphAttributes& ga = pGlyphAttributesArray[pGlyphIndexArray[nGlyphIndexArraySize - 1]];
		ptDisplayPosition.mX = ga.mfPenX + ga.mfAdvance;
		ptDisplayPosition.mY = ga.mfPenY;
	}
	return nTextPosition < nGlyphIndexArraySize;
}

bool Layout::DisplayPositionToTextPosition(const Point& ptDisplayPosition, const uint32_t* pTextIndexArray, uint32_t nTextIndexArraySize, GlyphAttributes* pGlyphAttributesArray, uint32_t nGlyphAttributesArraySize, uint32_t& nTextPosition, bool& bTrueIfLeadingFalseIfTrailing)
{
	for (uint32_t i = 0; i < nGlyphAttributesArraySize; i++)
	{
		const float fDelta = pGlyphAttributesArray[i].mfPenX - ptDisplayPosition.mX;
		if (fDelta > 0)
		{
			if (i == 0)
			{
				bTrueIfLeadingFalseIfTrailing = true;
				nTextPosition = 0;
			}
			else if (fDelta < ptDisplayPosition.mX - pGlyphAttributesArray[i - 1].mfPenX)
			{
				bTrueIfLeadingFalseIfTrailing = true;
				nTextPosition = pTextIndexArray[i];
			}
			else
			{
				bTrueIfLeadingFalseIfTrailing = false;
				nTextPosition = pTextIndexArray[i];
			}
		}
	}
	return true;
}

float Typesetter::GetTextWidth(index_t iCharBegin)
{
	if (!iCharBegin)
		return 0;
	index_t iGlyph = mLineLayout.GetGlyphIndexFromCharIndex(iCharBegin);
	const GlyphLayoutInfo& gli = mLineLayout.mGlyphLayoutInfoArray[iGlyph - (iGlyph != 0)];
	return gli.mfPenX + gli.mfAdvance;
}

void Typesetter::NextLine(bool bAddLineSpace)
{
	Validate();
	mLineLayout.mCharScheduleIndex = mLineEnd.GetCharIndex();
	mLineState = IsScheduleEmpty() ? kLineStateComplete : kLineStatePartial;
	mLineBegin = mLineEnd;
	mAnalysisEnd = mLineEnd;
	mbEllipsize = false;
	mBidiRunInfoArray.clear();
	mfPenX = 0;
	mfPenXMax = 0;
	if (bAddLineSpace)
	{
		const float fLineSpace = mLayoutSettings.mTextStyleDefault.mfLineSpace;
		if (fLineSpace > 0)
			mfLayoutPenY += mLayoutSettings.mfYScale * fLineSpace;
		else
			mfLayoutPenY += (ceilf(mLineLayout.mLineMetrics.mfBaseline) - floorf(mLineLayout.mLineMetrics.mfDescent)) * mLayoutSettings.mfYScale;
	}
	mLineLayout.NewLine();
	Validate();
}

} // namespace Text
} // namespace EA

namespace EA
{
namespace Text
{

bool BmpFont::Open(IO::IStream* pStreamArray[], uint32_t streamCount)
{
	#if EATEXT_THREAD_SAFETY_ENABLED
		EA::Thread::AutoFutex autoMutex(mMutex);
	#endif

	EA_ASSERT((streamCount >= 1) && pStreamArray[0] && (pStreamArray[0]->GetAccessFlags() & IO::kAccessFlagRead));

	bool bReturnValue;

	if(!mBmpGlyphMetricsMap.empty()) // If already opened...
		bReturnValue = true;
	else
	{
		bReturnValue = false;

		if(pStreamArray[0])
		{
			bReturnValue = ReadBmpFontInfo(pStreamArray[0]);
			EA_ASSERT(bReturnValue);

			if(bReturnValue)
			{
				for(uint32_t i = 1; i < streamCount; i++) // Streams (1 to N) refer to i textures (0 to N-1).
				{
					if(!ReadBmpTexture(pStreamArray[i], i - 1))
					{
						EA_FAIL_MESSAGE("BmpFont::Open: ReadBmpTexture failed.");
						bReturnValue = false;
						break;
					}
				}
			}

			// Do some load-time validation.
			#ifdef EA_ASSERT_ENABLED
				for(BmpGlyphMetricsMap::const_iterator it = mBmpGlyphMetricsMap.begin(); it != mBmpGlyphMetricsMap.end(); ++it)
				{
					const BmpGlyphMetricsMap::value_type& value = *it;
				  //const GlyphId glyphId = value.first;
					const BmpGlyphMetrics& bmpGlyphMetrics = value.second;

					EA_ASSERT(bmpGlyphMetrics.mnTextureIndex < mTextureInfoArray.size());

					if(bmpGlyphMetrics.mnTextureIndex < mTextureInfoArray.size())
					{
						const BmpTextureInfo* pBmpTextureInfo = mTextureInfoArray[0];

						EA_ASSERT((bmpGlyphMetrics.mnPositionX < pBmpTextureInfo->mnSize) &&  
								  (bmpGlyphMetrics.mnPositionY < pBmpTextureInfo->mnSize));
					}
				}
			#endif
		}

		if(bReturnValue)
		{
			// Add a kGlyphIdZeroWidth glyph.
			BmpGlyphMetrics bgm;
			memset(&bgm, 0, sizeof(bgm));
			mBmpGlyphMetricsMap.insert(BmpGlyphMetricsMap::value_type(kGlyphIdZeroWidth, bgm));

			SetupSupportedScriptSet();
			RegisterGlyphMetrics();
		}

		if(!bReturnValue)
			Close();
	}

	EA_ASSERT(bReturnValue);
	return bReturnValue;
}

bool BmpFont::Close()
{
	#if EATEXT_THREAD_SAFETY_ENABLED
		EA::Thread::AutoFutex autoMutex(mMutex);
	#endif

	mFontDescription.mFamily[0] = 0;

	mBmpGlyphMetricsMap.clear();
	mKerningMap.clear();
	mCharGlyphMap.clear();

	for(TextureInfoArray::iterator it = mTextureInfoArray.begin(); it != mTextureInfoArray.end(); ++it)
	{
		BmpTextureInfo* const pTI = *it;

		if(pTI)
			pTI->Release();
	}

	mTextureInfoArray.clear();

	return true;
}

void BmpFont::SetBmpTextureInfo(uint32_t textureIndex, BmpTextureInfo* pBmpTextureInfo)
{
	#if EATEXT_THREAD_SAFETY_ENABLED
		EA::Thread::AutoFutex autoMutex(mMutex);
	#endif

	EA_ASSERT(pBmpTextureInfo && (textureIndex < 1000)); // Sanity checks.

	if(textureIndex >= mTextureInfoArray.size())
	{
		// Note that this will result in one or more NULL pointers being created within 
		// mTextureInfoArray, though the last of them will be set directly below.
		mTextureInfoArray.resize(textureIndex + 1);
	}

	pBmpTextureInfo->AddRef();

	if(mTextureInfoArray[textureIndex])
		mTextureInfoArray[textureIndex]->Release();

	// To consider: We should probably call mpGlyphCache->RemoveTextureInfo if 
	//    pBmpTextureInfo is replacing a texture with a new one.
	mTextureInfoArray[textureIndex] = pBmpTextureInfo;

	if(mpGlyphCache)
	{
		// The GlyphCache will ignore this add if pBmpTextureInfo was already added.
		mpGlyphCache->AddTextureInfo(pBmpTextureInfo, true);
	}
}

void BmpFont::SetBmpTexture(uint32_t textureIndex, uintptr_t texture, uint32_t format)
{
	#if EATEXT_THREAD_SAFETY_ENABLED
		EA::Thread::AutoFutex autoMutex(mMutex);
	#endif

	EA_ASSERT((textureIndex < mTextureInfoArray.size()) && mTextureInfoArray[textureIndex]); // Sanity checks.

	BmpTextureInfo* const pBmpTextureInfo = mTextureInfoArray[textureIndex];

	pBmpTextureInfo->mTexture = texture;
	pBmpTextureInfo->mFormat  = format;

	if(mpGlyphCache)
	{
		// The GlyphCache will ignore this add if pBmpTextureInfo was already added.
		mpGlyphCache->AddTextureInfo(pBmpTextureInfo, true);
	}
}

int GlyphCache::Shutdown()
{
	int result = 0;

	EA_ASSERT(mnInitCount > 0);
	if(mnInitCount > 0)
	{
		result = --mnInitCount;

		if(result == 0) // If this is the last Shutdown...
		{
			mGlyphTextureMap.clear();

			for(eastl_size_t i = 0; i < mTextureInfoArray.size(); i++)
			{
				TextureInfo* const pTextureInfo = mTextureInfoArray[i];

				if(pTextureInfo)
				{
					DestroyTexture(pTextureInfo);
					pTextureInfo->Release();
				}
			}

			mTextureInfoArray.clear();
		}

	}
	else
		result = 0;

	return result;
}

bool GlyphCache::ClearTexture(TextureInfo* pTextureInfo)
{
	#if EATEXT_THREAD_SAFETY_ENABLED
		EA::Thread::AutoFutex autoMutex(mMutex);
	#endif

    // To consider: Do this clear in debug builds only.
    ClearTextureInternal(pTextureInfo);

    // Remove all glyph info that corresponds to the given texture.
    for(GlyphTextureMap::iterator it(mGlyphTextureMap.begin()); it != mGlyphTextureMap.end();)
    {
        const GlyphTextureInfo& gti = (*it).second;

        if(gti.mpTextureInfo == pTextureInfo)
        {
            GlyphTextureMap::iterator itSaved = it++;
            mGlyphTextureMap.erase(itSaved);
        }
        else
            ++it;
    }

    // Clear the texture position allocation information.
    pTextureInfo->mnOpenAreaX     = 0; // We will set adjust it below.
    pTextureInfo->mnOpenAreaY     = 0; 
    pTextureInfo->mnOpenAreaLineH = 0;

    for(uint32_t i = 0; i < pTextureInfo->mnColumnCount; i++)
    {
        pTextureInfo->mnOpenAreaX        = (pTextureInfo->mnOpenAreaX + pTextureInfo->mnColumnWidths[i]);
        pTextureInfo->mnColumnHeights[i] = 0;
    }

    // Mark the texture as having been changed. Any future references that 
    // refer to a previous generation number will be known to be invalid.
    pTextureInfo->mnGeneration++;

    return true;
}

bool GlyphCache::WriteTextureArea(TextureInfo* pTextureInfo, uint32_t nDestPositionX, uint32_t nDestPositionY,
								  const void* pSourceData, uint32_t nSourceSizeX, uint32_t nSourceSizeY,    
								  uint32_t nSourceStride, uint32_t nSourceFormat)
{
	#if EATEXT_THREAD_SAFETY_ENABLED
		EA::Thread::AutoFutex autoMutex(mMutex);
	#endif

	EA_ASSERT_MESSAGE(pTextureInfo->mpData != NULL, "GlyphCache::WriteTextureArea: Texture is not locked.");

	if(pTextureInfo->mpData) // If locked...
	{
		#ifdef EA_DEBUG
			if(mbDebugBitmapEnable)
			{
				const size_t dirPathLength = strlen(mDebugBitmapDirectory);

				if(dirPathLength && (dirPathLength < EAArrayCount(mDebugBitmapDirectory)))
				{
					mDebugBitmapCounter++;

					EA::StdC::Sprintf(mDebugBitmapDirectory + dirPathLength, "glyph%d.ppm", (int)mDebugBitmapCounter);
					WritePPMFile(mDebugBitmapDirectory, nSourceFormat, pSourceData, nSourceSizeX, nSourceSizeY, nSourceStride);

					EA::StdC::Sprintf(mDebugBitmapDirectory + dirPathLength, "cache%d.ppm", (int)mDebugBitmapCounter);
				  //WritePPMFile(mDebugBitmapDirectory, nSourceFormat, pTextureInfo->mpData, pTextureInfo->mnSize, pTextureInfo->mnSize, (uint32_t)pTextureInfo->mnStride);
					WritePPMFile(mDebugBitmapDirectory, pTextureInfo->mFormat, pTextureInfo->mpData, pTextureInfo->mnSize, pTextureInfo->mnSize, (uint32_t)pTextureInfo->mnStride);

					mDebugBitmapDirectory[dirPathLength] = 0;
				}
			}
		#endif

		WriteTextureArea(pTextureInfo->mpData, nDestPositionX, nDestPositionY, 
						 (uint32_t)pTextureInfo->mnStride, pTextureInfo->mFormat,
						 pSourceData, nSourceSizeX, nSourceSizeY, nSourceStride, nSourceFormat);
		return true;
	}

	return false;
}

void GlyphCache::WriteTextureArea(void* pDest, uint32_t nDestPositionX, uint32_t nDestPositionY, 
                                  uint32_t nDestStride, uint32_t nDestFormat, 
                                  const void* pSourceData, uint32_t nSourceSizeX, uint32_t nSourceSizeY,
                                  uint32_t nSourceStride, uint32_t nSourceFormat)
{
    // To do: Make a generic plug-in blitting system. This would allow 
    // users to use somewhat arbitrary destination texture formats.
    // We started some work on this with EATextBlit already. This may 
    // not be as important these days, as video cards are fairly flexible.

    #if EATEXT_THREAD_SAFETY_ENABLED
        EA::Thread::AutoFutex autoMutex(mMutex);
    #endif

    if(nDestFormat == kTextureFormatDXT3)
    {
        // DXT1: http://msdn.microsoft.com/en-us/library/bb147243(VS.85).aspx
        // DXT3 (based on DXT1): http://msdn.microsoft.com/en-us/library/bb206238.aspx

        if((nSourceFormat == kTextureFormatARGB) || (nSourceFormat == kTextureFormatRGBA))
        {
            TextureIterator dstRow(pDest, nDestStride);
            dstRow.Offset(nDestPositionX * 4, nDestPositionY / 4);

            for(uint32_t y = 0; y < nSourceSizeY; y += 4, ++dstRow) // For each band of four rows...
            {
                uint8_t*       pDestination = (uint8_t*)dstRow; // Pointer to the current 128 bit (16 byte) output block.
                const uint32_t blockHeight  = eastl::min_alt<uint32_t>(nSourceSizeY - y, 4); 

                for(uint32_t x = 0; x < nSourceSizeX; x += 4, pDestination += 16) // For band of four columns...
                {
                    uint32_t* const pSource     = (uint32_t*)pSourceData + (y * (nSourceStride / 4)) + x; // We need to use (sourceStride / 4) here instead of nSourceSizeX.
                    uint32_t*       pSourceTemp = pSource;
                    uint8_t*        pRowAlpha   = (uint8_t*)pDestination;

                    // Write the alpha values the current 4x4 block (pSource/pDestination).
                    for(uint32_t row = 0; row < blockHeight; ++row, pSourceTemp += (nSourceStride / 4), pRowAlpha += 2)
                    {
                        // The DXT documentation doesn't make this clear, but we need to write four nibbles 
                        // in order of source 3, source 2, source 1, source 0. On a big endian system we can
                        // do this by writing two bytes (uint16_t): first a byte for source 3 and 2, then a 
                        // byte for source 1 and 0. On a little endian system, a uint16_t is byte-swapped, 
                        // so we need to write first a byte for source 1 and 0, then a byte for source 3 and 2.
                        if(nSourceFormat == kTextureFormatARGB)
                        {
                            #if   defined(EA_SYSTEM_BIG_ENDIAN)
                                pRowAlpha[0] = (uint8_t)(((pSourceTemp[3] >> 24) & 0xf0) | (pSourceTemp[2] >> 28));
                                pRowAlpha[1] = (uint8_t)(((pSourceTemp[1] >> 24) & 0xf0) | (pSourceTemp[0] >> 28));
                            #else
                                pRowAlpha[0] = (uint8_t)(((pSourceTemp[1] >> 24) & 0xf0) | (pSourceTemp[0] >> 28));
                                pRowAlpha[1] = (uint8_t)(((pSourceTemp[3] >> 24) & 0xf0) | (pSourceTemp[2] >> 28));
                            #endif
                        }
                        else  // else RGBA
                        {
                            #if   defined(EA_SYSTEM_BIG_ENDIAN)
                                pRowAlpha[0] = (uint8_t)(((pSourceTemp[3] >> 0) & 0xf0) | ((pSourceTemp[2] >> 4) & 0x0f));
                                pRowAlpha[1] = (uint8_t)(((pSourceTemp[1] >> 0) & 0xf0) | ((pSourceTemp[0] >> 4) & 0x0f));
                            #else
                                pRowAlpha[0] = (uint8_t)(((pSourceTemp[1] >> 0) & 0xf0) | ((pSourceTemp[0] >> 4) & 0x0f));
                                pRowAlpha[1] = (uint8_t)(((pSourceTemp[3] >> 0) & 0xf0) | ((pSourceTemp[2] >> 4) & 0x0f));
                            #endif
                        }
                    }
        
                    // Compress the current 4x4 block (pSource/pDestination).
                    EATextSquish::Compress((uint8_t*)pSource, pDestination, nSourceStride, nSourceSizeY * nSourceStride);
                }
            }
        }
        else // (nSourceFormat == Font::kBFMonochrome) || (nSourceFormat == Font::kBFGrayscale)
        {
            EA_ASSERT((nDestPositionX & 3) == 0); // Make sure we are on 4 texel alignment.
            EA_ASSERT((nSourceFormat == Font::kBFMonochrome) || (nSourceFormat == Font::kBFGrayscale));

            TextureIterator dstRow(pDest, nDestStride);

            int y      = nDestPositionY;
            int yLimit = y + nSourceSizeY;

            // We implement a DXT3 texture write.
            int xtiles = nSourceSizeX / 4;
            int xextra = nSourceSizeX % 4 ;

            // DXT3 maps 4 pixels to a tile row
            dstRow.Offset(nDestPositionX * 4, nDestPositionY >> 2);

            while(y < yLimit)
            {
                // set 'dst' to a line within the 4x4 tile
                uint16_t* dst = (uint16_t*)dstRow + (y & 3);

                const uint8_t* src2 = (const uint8_t*)pSourceData;
                uint32_t nSourceMask = 0x80; // Binary 10000000

                // load whole tiles
                if(nSourceFormat == Font::kBFMonochrome)
                {
                    for(int xt = 0; xt < xtiles; ++xt)
                    {
                        uint32_t alphaMask = 0;

                        for(int i = 0, v = 0x000f; i < 4; i++, v <<= 4, nSourceMask >>= 1)
                        {
                            if(*src2 & nSourceMask)
                                alphaMask += v;
                        }

                        if(nSourceMask == 0)
                        {
                            src2++;
                            nSourceMask = 0x80;
                        }

                            *dst = (uint16_t)alphaMask;

                        dst += 8;
                    }
                }
                else
                {
                    for(int xt = 0; xt < xtiles; ++xt)
                    {
                        // We take the 4 MSBs of alpha from each of the 4 pixels, 
                        // and pack them into the lower 16 bits of 'alphaMask'
                        uint32_t alphaMask = (((uint32_t)src2[3] & 0xf0) << 8) + 
                                             (((uint32_t)src2[2] & 0xf0) << 4) + 
                                              ((uint32_t)src2[1] & 0xf0) + 
                                              ((uint32_t)src2[0] >> 4);
                        src2 += 4;

                            *dst = (uint16_t)alphaMask;

                        dst += 8;
                    }
                }
     
                // load partial tile
                if(xextra) // xextra will be a value between 0 and 3.
                {
                    uint32_t alphaMask = 0;

                    if(nSourceFormat == Font::kBFMonochrome)
                    {
                        for(int i = 0, v = 0x000f; i < xextra; i++, v <<= 4, nSourceMask >>= 1)
                        {
                            if(*src2 & nSourceMask)
                                alphaMask += v;
                        }
                    } 
                    else
                    {
                        for(int x2 = xextra - 1; x2 >= 0; --x2)
                            alphaMask = (alphaMask << 4) + (src2[x2] >> 4);
                    }

                        *dst = (uint16_t)alphaMask;
                }

                // Check if we're crossing a tile boundary vertically.
                if((++y & 3) == 0)
                    ++dstRow;

                pSourceData = (const uint8_t*)pSourceData + nSourceStride;
            }
        }
    }
    else if((nDestFormat == kTextureFormatARGB) || (nDestFormat == kTextureFormatRGBA) || (nDestFormat == kTextureFormatABGR))
    {
        if(nSourceFormat == Font::kBFGrayscale)
        {
            // We blit the source to the destination by setting up pointers and     
            // walking the source and destination in memory. This requires more
            // lines of C++ code than using array operators, but is a little faster.

            const uint8_t* pSource8Begin  = (const uint8_t*)pSourceData;
            const uint8_t* pSource8End    = pSource8Begin + (nSourceSizeY * nSourceStride);
            uint32_t*      pDest32Begin   = (uint32_t*)pDest + (nDestPositionY * nDestStride / sizeof(uint32_t)) + nDestPositionX;

            while(pSource8Begin < pSource8End)
            {
                const uint8_t* pSource8Row    = pSource8Begin;
                const uint8_t* pSource8RowEnd = pSource8Begin + nSourceSizeX;
                uint32_t*      pDest32Row     = pDest32Begin;

                if(nDestFormat == kTextureFormatARGB || nDestFormat == kTextureFormatABGR)
                {
                    while(pSource8Row < pSource8RowEnd)
                    {
                        #if EATEXT_PS3_RGBA_COMPAT  // Treat ARGB as RGBA. This is for backward compatibility for before we had kTextureFormatRGBA 
                           *pDest32Row = (uint32_t)(0xffffff00 + (*pSource8Row << 0));
                        #else
                           *pDest32Row = (uint32_t)(0x00ffffff + (*pSource8Row << 24));
                        #endif
                        pSource8Row++;
                        pDest32Row++;
                    }
                }
                else // RGBA
                {
                    while(pSource8Row < pSource8RowEnd)
                    {
                        *pDest32Row = (uint32_t)(0xffffff00 + (*pSource8Row << 0));
                        pSource8Row++;
                        pDest32Row++;
                    }
                }

                pSource8Begin = pSource8Begin + nSourceStride;
                pDest32Begin  = (uint32_t*)((uint8_t*)pDest32Begin + nDestStride);
            }
        }
        else if(nSourceFormat == Font::kBFMonochrome)
        {
            const uint8_t* pSource8Begin  = (const uint8_t*)pSourceData;
            const uint8_t* pSource8End    = pSource8Begin + (nSourceSizeY * nSourceStride);
            uint32_t*      pDest32Begin   = (uint32_t*)pDest + (nDestPositionY * nDestStride / sizeof(uint32_t)) + nDestPositionX;

            while(pSource8Begin < pSource8End)
            {
                uint32_t              nSourceMask   = 0x00000080;
                const uint8_t*        pSource8Row   = pSource8Begin;
                uint32_t*             pDest32Row    = pDest32Begin;
                const uint32_t* const pDest32RowEnd = pDest32Begin + nSourceSizeX;

                while(pDest32Row < pDest32RowEnd)
                {
                    if(*pSource8Row & nSourceMask) // To consider: Make a branchless version of this logic.
                        *pDest32Row = 0xffffffff;
                    else
                    {
                        #if EATEXT_PS3_RGBA_COMPAT  // If RGBA instead of ARGB...
                            *pDest32Row = 0xffffff00;
                        #else
                            *pDest32Row = 0x00ffffff;
                        #endif
                    }

                    nSourceMask >>= 1;

                    if(nSourceMask == 0)
                    {
                        pSource8Row++;
                        nSourceMask = 0x00000080;
                    }

                    pDest32Row++;
                }

                pSource8Begin = pSource8Begin + nSourceStride;
                pDest32Begin  = (uint32_t*)((uint8_t*)pDest32Begin + nDestStride);
            }
        }
        else if(nSourceFormat == Font::kBFARGB)
        {
            // We blit the source to the destination by setting up pointers and     
            // walking the source and destination in memory. This requires more
            // lines of C++ code than using array operators, but is a little faster.
            const uint32_t* pSource32Begin = (const uint32_t*)pSourceData;
            const uint32_t* pSource32End   = pSource32Begin + (nSourceSizeY * nSourceStride / sizeof(uint32_t));
            uint32_t*       pDest32Begin   = (uint32_t*)pDest + (nDestPositionY * nDestStride / sizeof(uint32_t)) + nDestPositionX;

            if(nDestFormat == kTextureFormatARGB)
            {
                while(pSource32Begin < pSource32End)  // For each row...
                {
                    #if EATEXT_PS3_RGBA_COMPAT  // If RGBA instead of ARGB...
                        // Copy ARGB to RGBA
                        const uint32_t* pSource32       = pSource32Begin;
                        const uint32_t* pSource32RowEnd = pSource32Begin + nSourceSizeX; 
                        uint32_t*       pDest32         = pDest32Begin;

                        while(pSource32 < pSource32RowEnd)
                        {
                            const uint32_t color = *pSource32++;
                            *pDest32++ = ((color & 0x00ff0000) << 8) | ((color & 0x0000ff00) << 8) | ((color & 0x000000ff) << 8) | ((color & 0xff000000) >> 24);
                        }
                    #else
                        memcpy(pDest32Begin, pSource32Begin, nSourceSizeX * sizeof(uint32_t)); // Copy ARGB to ARGB
                    #endif

                    pSource32Begin = pSource32Begin + (nSourceStride / sizeof(uint32_t));
                    pDest32Begin   = pDest32Begin   + (nDestStride   / sizeof(uint32_t));
                }
            }
            else if(nDestFormat == kTextureFormatABGR)
            {
                while(pSource32Begin < pSource32End)  // For each row...
                {
                    // Copy ARGB to ABGR
                    const uint32_t* pSource32       = pSource32Begin;
                    const uint32_t* pSource32RowEnd = pSource32Begin + nSourceSizeX; 
                    uint32_t*       pDest32         = pDest32Begin;

                    while(pSource32 < pSource32RowEnd)
                    {
                        const uint32_t color = *pSource32++;
                        *pDest32++ = ((color & 0xff00ff00) | ((color & 0x00ff0000) >> 16) | ((color & 0x000000ff) << 16));
                    }

                    pSource32Begin = pSource32Begin + (nSourceStride / sizeof(uint32_t));
                    pDest32Begin   = pDest32Begin   + (nDestStride   / sizeof(uint32_t));
                }
            }
            else // RGBA
            {
                while(pSource32Begin < pSource32End)  // For each row...
                {
                    // Copy ARGB to RGBA
                    const uint32_t* pSource32       = pSource32Begin;
                    const uint32_t* pSource32RowEnd = pSource32Begin + nSourceSizeX; 
                    uint32_t*       pDest32         = pDest32Begin;

                    while(pSource32 < pSource32RowEnd)
                    {
                        const uint32_t color = *pSource32++;
                        *pDest32++ = ((color & 0x00ff0000) << 8) | ((color & 0x0000ff00) << 8) | ((color & 0x000000ff) << 8) | ((color & 0xff000000) >> 24);
                    }

                    pSource32Begin = pSource32Begin + (nSourceStride / sizeof(uint32_t));
                    pDest32Begin   = pDest32Begin   + (nDestStride   / sizeof(uint32_t));
                }
            }
        }
        else
        {
            // We can implement this when we need it fairly easily.
            EA_FAIL_MESSAGE("GlyphCache::WriteTextureArea: Unsupported source texture format.");
        }
    }
    else if(nDestFormat == kTextureFormat8Bpp)
    {
        if(nSourceFormat == Font::kBFGrayscale)
        {
            // We have 8 bit to 8 bit, so we just memcpy each row.
            const uint8_t* pSource8Begin  = (const uint8_t*)pSourceData;
            const uint8_t* pSource8End    = pSource8Begin + (nSourceSizeY * nSourceStride);
            uint8_t*       pDest8Begin    = (uint8_t*)pDest + (nDestPositionY * nDestStride / sizeof(uint8_t)) + nDestPositionX;

            while(pSource8Begin < pSource8End)
            {
                memcpy(pDest8Begin, pSource8Begin, nSourceSizeX);

                pSource8Begin = pSource8Begin + nSourceStride;
                pDest8Begin   = (uint8_t*)((uint8_t*)pDest8Begin + nDestStride);
            }
        }
        else if(nSourceFormat == Font::kBFMonochrome)
        {
            const uint8_t* pSource8Begin  = (const uint8_t*)pSourceData;
            const uint8_t* pSource8End    = pSource8Begin + (nSourceSizeY * nSourceStride);
            uint8_t*       pDest8Begin    = (uint8_t*)pDest + (nDestPositionY * nDestStride / sizeof(uint8_t)) + nDestPositionX;

            while(pSource8Begin < pSource8End)
            {
                uint32_t             nSourceMask  = 0x00000080;
                const uint8_t*       pSource8Row  = pSource8Begin;
                uint8_t*             pDest8Row    = pDest8Begin;
                const uint8_t* const pDest8RowEnd = pDest8Begin + nSourceSizeX;

                while(pDest8Row < pDest8RowEnd)
                {
                    if(*pSource8Row & nSourceMask) // To consider: Make a branchless version of this logic.
                        *pDest8Row = 0xff;
                    else
                        *pDest8Row = 0x00;

                    nSourceMask >>= 1;

                    if(nSourceMask == 0)
                    {
                        pSource8Row++;
                        nSourceMask = 0x00000080;
                    }

                    pDest8Row++;
                }

                pSource8Begin = pSource8Begin + nSourceStride;
                pDest8Begin   = (uint8_t*)((uint8_t*)pDest8Begin + nDestStride);
            }
        }
        else
        {
            // We can implement this when we need it fairly easily.
            EA_FAIL_MESSAGE("GlyphCache::WriteTextureArea: Unsupported source texture format.");
        }
    }
    else
    {
        // We can implement this when we need it fairly easily.
        EA_FAIL_MESSAGE("GlyphCache::WriteTextureArea: Unsupported destination texture format.");
    }
}

FontServer::FaceSource::FaceSource(Allocator::ICoreAllocator* pCoreAllocator)
  : mpStream(NULL),
    mFontType(kFontTypeUnknown),
    mFontDescription(),
    mnFaceIndex(0),
    mFontList(EA::Allocator::EASTLICoreAllocator(EATEXT_ALLOC_PREFIX "FontServer/FaceMap/FaceSource/FontList", pCoreAllocator ? pCoreAllocator : EA::Text::GetAllocator())),
    mpFaceData(NULL)
{
}

FontServer::FaceSource::FaceSource(const FaceSource& fs)
  : mFontList(const_cast<FontList&>(fs.mFontList).get_overflow_allocator())
{
	mpStream = NULL;
	mpFaceData = NULL;

	operator=(fs);
}

FontServer::Face::Face(Allocator::ICoreAllocator* pCoreAllocator)
  : mFaceSourceList(EA::Allocator::EASTLICoreAllocator(EATEXT_ALLOC_PREFIX "FontServer/FaceMap", pCoreAllocator ? pCoreAllocator : EA::Text::GetAllocator()))
{
	memset(mFamily, 0, sizeof(mFamily));
}

void FontServer::SetAllocator(Allocator::ICoreAllocator* pCoreAllocator)
{
	mpCoreAllocator = pCoreAllocator;
	mFaceMap.get_overflow_allocator().set_allocator(pCoreAllocator);
	mFaceArray.get_overflow_allocator().set_allocator(pCoreAllocator);
	mEffectDataList.get_allocator().set_allocator(pCoreAllocator);
	#if EATEXT_FAMILY_SUBSTITUTION_ENABLED
		mFamilySubstitutionMap.get_overflow_allocator().set_allocator(pCoreAllocator);
	#endif
}

bool FontServer::AddFont(Font* pFont, FontDescription* pFontDescription)
{
	#if EATEXT_THREAD_SAFETY_ENABLED
		EA::Thread::AutoFutex autoMutex(mMutex);
	#endif

	FontDescription fd;

	if(pFont && pFont->GetFontDescription(fd))  // We assume that a 'true' return value from GetFontDescription means that the font is OK.
	{
		FaceSource faceSource(mpCoreAllocator);

		faceSource.mpStream         = pFont->GetStream();
		faceSource.mFontType        = pFont->GetFontType();
		faceSource.mFontDescription = fd;
		faceSource.mnFaceIndex      = 0;

		if(faceSource.mpStream)
			faceSource.mpStream->AddRef(); // AddRef it for FaceSource, which will release it in its dtor.

		pFont->AddRef(); // AddRef it for our usage of it. We will Release it when we are eventually done with it.
		faceSource.mFontList.push_back(pFont);

		return AddFaceSource(faceSource, pFontDescription);
	}

	return false;
}

uint32_t FontServer::EnumerateFonts(FontDescription* pFontDescriptionArray, uint32_t nCount)
{
	#if EATEXT_THREAD_SAFETY_ENABLED
		EA::Thread::AutoFutex autoMutex(mMutex);
	#endif

	uint32_t nDescriptionCount = 0;
	uint32_t nCountWritten = 0;

	for(FaceMap::const_iterator itFM = mFaceMap.begin(); itFM != mFaceMap.end(); ++itFM)
	{
		const FaceMap::value_type& fmPair = *itFM; // Create an alias so it is easier to read.
		const Face& face = fmPair.second;

		for(FaceSourceList::const_iterator itFS = face.mFaceSourceList.begin(); itFS != face.mFaceSourceList.end(); ++itFS)
		{
			const FaceSource& faceSource = *itFS;

			if(nCountWritten < nCount)
				pFontDescriptionArray[nCountWritten++] = faceSource.mFontDescription;
			nDescriptionCount++;
		}
	}

	return nDescriptionCount;
}

uint32_t FontServer::RemoveFace(const Char* pFamilyName)
{
	#if EATEXT_THREAD_SAFETY_ENABLED
		EA::Thread::AutoFutex autoMutex(mMutex);
	#endif

	uint32_t count = 0;

	for(FaceMap::iterator it = mFaceMap.begin(); it != mFaceMap.end(); ) // For each face family we manage (e.g. Arial)...
	{
		const Face& face = (*it).second;

		if(EA::StdC::Stricmp(face.mFamily, pFamilyName) == 0) // If this face matches the user-specified face by name...
		{
			// Here we iterate each Font associated with the given Face and clear if from the GlyphCache.
			// Usually there are at most about five Fonts to deal with, and rarely are there more than ten or so.

			if(mpGlyphCacheDefault)
			{
				for(FaceSourceList::const_iterator itFSL = face.mFaceSourceList.begin(), itFSLEnd = face.mFaceSourceList.end();// For each specific face we manage (e.g. Arial Bold)...
					itFSL != itFSLEnd;
					++itFSL)
				{
					const FaceSource& faceSource = *itFSL;

					for(FontList::const_iterator itFL = faceSource.mFontList.begin(), itFLEnd = faceSource.mFontList.end(); // For each existing Font we are managing for the given face (e.g. Font of Arial 12)...
						itFL != itFLEnd;
						++itFL)
					{
						const Font* pFont = *itFL;
					
						mpGlyphCacheDefault->RemoveTextureInfo(pFont);
					}
				}
			}

			it = mFaceMap.erase(it);
			count++;
		}
		else
			++it;
	}

	return count;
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


bool PolygonFont::RenderGlyphBitmap(const GlyphBitmap** pGlyphBitmap, GlyphId glyphId, 
										uint32_t /*renderFlags*/, float /*fXFraction*/, float /*fYFraction*/)
{
	#if EATEXT_THREAD_SAFETY_ENABLED
		EA::Thread::AutoFutex autoMutex(mMutex);
	#endif

	PolygonGlyphMap::const_iterator it = mPolygonGlyphMap.find(glyphId);

	if(it != mPolygonGlyphMap.end()) // If we have this glyph...
	{
		const PolygonGlyphPtr& polygonGlyphPtr = (*it).second;

		// Copy the GlyphMetrics to the structure that will be returned to the caller.
		GetGlyphMetrics(glyphId, mGlyphBitmap.mGlyphMetrics);

		mGlyphBitmap.mnWidth       = (uint32_t)mGlyphBitmap.mGlyphMetrics.mfSizeX;
		mGlyphBitmap.mnHeight      = (uint32_t)mGlyphBitmap.mGlyphMetrics.mfSizeY;
		mGlyphBitmap.mBitmapFormat = kBFNone;
		mGlyphBitmap.mpData        = &polygonGlyphPtr;

		*pGlyphBitmap = &mGlyphBitmap;

		return true;
	}

	return false;
}


void BmpFont::RegisterGlyphMetrics()
{
	// This is an internal function, so we assume the mutex is locked.
	#if EATEXT_THREAD_SAFETY_ENABLED
		EA_ASSERT(mMutex.HasLock());
	#endif

	// To consider: Enable this assert. The problem is that previous versions of 
	// this class didn't really require mpGlyphCache to be valid at this point.
	// EA_ASSERT(mpGlyphCache);

	if(mpGlyphCache)
	{
		// Write mBmpGlyphMetricsMap to mpGlyphCache.
		//
		// To consider: This copying of data to the glyph cache results in data 
		//    that is more or less replicated between BmpFont and GlyphCache. 
		//    It would be better if we could store this in one place and give 
		//    the other a way to retrieve it. GlyphCache is a generic server
		//    which works with multiple font types, so it can't just hard-code
		//    a knowledge of BmpFont in it. Well maybe we can.

		for(BmpGlyphMetricsMap::const_iterator it = mBmpGlyphMetricsMap.begin(), itEnd = mBmpGlyphMetricsMap.end(); it != itEnd; ++it)
		{
			const BmpGlyphMetricsMap::value_type entry = *it;
			const BmpGlyphMetrics& bmpGM               = entry.second;
				  BmpTextureInfo*  pBmpTextureInfo     = mTextureInfoArray[(eastl_size_t)bmpGM.mnTextureIndex];

			const GlyphTextureInfo glyphTextureInfo = 
			{
				pBmpTextureInfo,
			   (bmpGM.mnPositionX + bmpGM.mfHBearingX) * pBmpTextureInfo->mfSizeInverse,
			   (bmpGM.mnPositionY - bmpGM.mfHBearingY) * pBmpTextureInfo->mfSizeInverse,
			   (bmpGM.mnPositionX + bmpGM.mfHBearingX + bmpGM.mfSizeX) * pBmpTextureInfo->mfSizeInverse,
			   (bmpGM.mnPositionY - bmpGM.mfHBearingY + bmpGM.mfSizeY) * pBmpTextureInfo->mfSizeInverse
			};

			mpGlyphCache->SetGlyphTextureInfo(this, entry.first, glyphTextureInfo);
		}
	}
}


void Layout::JustifyGlyphs(const TextRun* pTextRunArray, uint32_t nTextRunArraySize, uint32_t nTextStartIndex, uint32_t nTextSize, uint32_t* pGlyphIndexArray,
							GlyphAttributes* pGlyphAttributesArray, uint32_t nGlyphDisplayEntryArrayCapacity, uint32_t* /*pTextIndexArray*/,
							float fSizeChange, bool bSizeChangeIsRelative)
{
	// We don't yet support the insertion of new glyphs in order to implement justification.
	// Such insertion would be used in Arabic script to implement inter-glyph extenders called kashidas.
	// Such insertion would also result in inserting entries into pGlyphAttributesArray and modifying
	// pGlyphIndexArray and pTextIndexArray.

	// Find out if this script allows stretching of text lines by increasing 
	// inter-character space in addition to inter-word space. We are interested
	// in the ScriptProperties::mbCharacterJustify value.
	ScriptProperties scriptProperties;
	GetScriptProperties(mLayoutSettings.mScript, &scriptProperties, true);

	// Move the text iterator to the position of the glyph start index.
	TextRunIterator it(pTextRunArray, (uint32_t)nTextRunArraySize, (uint32_t)nTextStartIndex);
	EA_ASSERT(*it != kCharInvalid);

	// If we want to stretch the text out by a percentage, then we need to know 
	// what the space usage is of the given text. Then we calculate the absolute 
	// space usage increase. Then we distribute the space increase amongst the eligible
	// glyphs in an appropriate way, such as by increasing their advance widths.
	const uint32_t kEligibleTextIndexArrayCapacity = 256;
	uint32_t       pEligibleTextIndexArray[kEligibleTextIndexArrayCapacity];
	uint32_t       nEligibleTextIndexArraySize = 0;

	// Walk down the text and find eligible stretching candidates.
	// For now we just do a dumb pick which doesn't take into account character context.
	// Character context is important because, for example, we don't want to stretch
	// space characters (which ought to be no-break space) that are between numerical digits. 
	for(uint32_t i = nTextStartIndex, iEnd = nTextStartIndex + nTextSize; i < iEnd; ++i)
	{
		const Char c = *it;
		++it;

		if(c == ' ') // To do: Fix this to use a proper set of Unicode space characters (and not tabs). 
		{
			if(nEligibleTextIndexArraySize < kEligibleTextIndexArrayCapacity)
				pEligibleTextIndexArray[nEligibleTextIndexArraySize++] = i;
		}
	}

	// Calculate the absolute size change if not already absolute.
	if(bSizeChangeIsRelative) // If the size change is a relative value and not an absolute value...
	{
		// Now find the space usage of the input glyphs.
		float fSpace = 0.f;
		const uint32_t nGlyphStartIndex = pGlyphIndexArray[nTextStartIndex];
		const uint32_t nGlyphEndIndex   = pGlyphIndexArray[nTextStartIndex + nTextSize - 1] + 1; // We do the '-1/+1' here because otherwise we could run off the array bounds.

		(void)nGlyphDisplayEntryArrayCapacity;
		EA_ASSERT(nGlyphEndIndex <= nGlyphDisplayEntryArrayCapacity);

		for(uint32_t nGlyphIndex = nGlyphStartIndex; nGlyphIndex < nGlyphEndIndex; ++nGlyphIndex)
		{
			const float fAdvance = pGlyphAttributesArray[nGlyphIndex].mfAdvance;
			if(fAdvance > 0)
				fSpace += fAdvance;
		}

		fSizeChange = (fSpace * fSizeChange) - fSpace; // If input fSizeChange is 1.0 (relative), fSizeChange will become 0 (absolute).
	}

	// Now distribute the size change across the eligible glyphs.
	const float fSizeChangePerGlyph = fSizeChange / nEligibleTextIndexArraySize;

	for(uint32_t j = 0; j < nEligibleTextIndexArraySize; ++j)
	{
		const uint32_t nTextIndex  = pEligibleTextIndexArray[j];
		const uint32_t nGlyphIndex = pGlyphIndexArray[nTextIndex];
		pGlyphAttributesArray[nGlyphIndex].mfAdvance += fSizeChangePerGlyph;
	}
}


uint32_t Layout::LayoutSimple(const Char* pText, uint32_t nTextSize, float x, float y, Font* pFont, 
							GlyphDisplayEntry* pGlyphDisplayEntryArray)
{
	if(!pFont && !mLayoutSettings.mFontSelection.empty())
		pFont = *mLayoutSettings.mFontSelection.begin();

	EA_ASSERT(pFont);

	if(mLayoutSettings.mbCellTopPosition)
	{
		FontMetrics fontMetrics;
		pFont->GetFontMetrics(fontMetrics);
		y += (fontMetrics.mfBaseline * mLayoutSettings.mfYScale);
	}

	GlyphMetrics glyphMetrics;

	pFont->GetGlyphIds(pText, nTextSize, &pGlyphDisplayEntryArray->mGlyphId, true, sizeof(GlyphDisplayEntry));

	for(const Char* const pTextEnd = pText + nTextSize; pText < pTextEnd; pText++, pGlyphDisplayEntryArray++, x += glyphMetrics.mfHAdvanceX)
	{
		pGlyphDisplayEntryArray->mpFont = pFont;

		pFont->GetGlyphMetrics(pGlyphDisplayEntryArray->mGlyphId, glyphMetrics);

		pGlyphDisplayEntryArray->mfPenX    = x;
		pGlyphDisplayEntryArray->mfPenY    = y;
		pGlyphDisplayEntryArray->mfX1      = x +  glyphMetrics.mfHBearingX;
		pGlyphDisplayEntryArray->mfY1      = y - (glyphMetrics.mfHBearingY * mLayoutSettings.mfYScale);
		pGlyphDisplayEntryArray->mfX2      = pGlyphDisplayEntryArray->mfX1 + glyphMetrics.mfSizeX;
		pGlyphDisplayEntryArray->mfY2      = pGlyphDisplayEntryArray->mfY1 + (glyphMetrics.mfSizeY * mLayoutSettings.mfYScale);
		pGlyphDisplayEntryArray->mfAdvance = glyphMetrics.mfHAdvanceX;
		memset(&pGlyphDisplayEntryArray->mGLA, 0, sizeof(pGlyphDisplayEntryArray->mGLA)); // This is just a couple bytes.
	}

	return nTextSize;
}


uint32_t Layout::LayoutSimple(const char* pText, uint32_t nTextSize, float x, float y, Font* pFont, 
							GlyphDisplayEntry* pGlyphDisplayEntryArray)
{
	if(!pFont && !mLayoutSettings.mFontSelection.empty())
		pFont = *mLayoutSettings.mFontSelection.begin();

	EA_ASSERT(pFont);

	if(mLayoutSettings.mbCellTopPosition)
	{
		FontMetrics fontMetrics;
		pFont->GetFontMetrics(fontMetrics);
		y += (fontMetrics.mfBaseline * mLayoutSettings.mfYScale);
	}

	GlyphMetrics glyphMetrics;

	for(const char* const pTextEnd = pText + nTextSize; pText < pTextEnd; pText++, pGlyphDisplayEntryArray++, x += glyphMetrics.mfHAdvanceX)
	{
		const Char c = (uint8_t)*pText;
		pFont->GetGlyphIds(&c, 1, &pGlyphDisplayEntryArray->mGlyphId, true);

		pGlyphDisplayEntryArray->mpFont = pFont;

		pFont->GetGlyphMetrics(pGlyphDisplayEntryArray->mGlyphId, glyphMetrics);

		pGlyphDisplayEntryArray->mfPenX    = x;
		pGlyphDisplayEntryArray->mfPenY    = y;
		pGlyphDisplayEntryArray->mfX1      = x +  glyphMetrics.mfHBearingX;
		pGlyphDisplayEntryArray->mfY1      = y - (glyphMetrics.mfHBearingY * mLayoutSettings.mfYScale);
		pGlyphDisplayEntryArray->mfX2      = pGlyphDisplayEntryArray->mfX1 + glyphMetrics.mfSizeX;
		pGlyphDisplayEntryArray->mfY2      = pGlyphDisplayEntryArray->mfY1 + (glyphMetrics.mfSizeY * mLayoutSettings.mfYScale);
		pGlyphDisplayEntryArray->mfAdvance = glyphMetrics.mfHAdvanceX;
		memset(&pGlyphDisplayEntryArray->mGLA, 0, sizeof(pGlyphDisplayEntryArray->mGLA)); // This is just a couple bytes.
	}

	return nTextSize;
}


uint32_t Layout::ShapeGlyphs(const TextRun* pTextRunArray, uint32_t nTextRunArraySize, uint32_t* pGlyphIndexArray,
							const Analysis* /*pAnalysisArray*/, uint32_t /*nAnalysisArraySize*/, 
							GlyphAttributes* pGlyphAttributesArray, uint32_t nGlyphDisplayEntryArrayCapacity, 
							uint32_t* pTextIndexArray)
{
	// There always must be at least one because we need space at the end of even an empty layout for an extra pGlyphIndexArray and pTextIndexArray entry.
	EA_ASSERT(nGlyphDisplayEntryArrayCapacity > 0);

	// For the time being, we support only Latin script and assume all text is Latin or equivalent.
	// Once we get up and running we will fill out this function to be proper.
	uint32_t          nGlyphCount = 0;
	TextRunIterator it(pTextRunArray, (uint32_t)nTextRunArraySize);

	if(!it.Empty())
	{
		Font*        pFont;
		GlyphMetrics glyphMetrics;

		// For now we just always pick one font for all glyphs and assume it works.
		// To do: Have an EATEXT_ config option that enables per-glyph font selection.
		//        Possibly have it be a runtime option instead of compile-time. 
		//        This allows fully mixed-language text to be drawn properly.
		EA_ASSERT(!mLayoutSettings.mFontSelection.empty());
		pFont = *mLayoutSettings.mFontSelection.begin();
		EA_ASSERT(pFont != NULL);

		do{
			Char c = *it;

			// Write the glyph attributes.
			if(nGlyphCount < (nGlyphDisplayEntryArrayCapacity - 1)) // -1 because we need space at the end for an extra pGlyphIndexArray and pTextIndexArray entry.
			{
				GlyphAttributes& ga = pGlyphAttributesArray[nGlyphCount];

				// Possibly substitute password mode.
				// To consider: Provide an EATEXT_ config option that enables/disables password mode.
				if(mLayoutSettings.mTextStyleDefault.mPasswordMode == kPMPassword)
					c = kCharPASS; // Normally, the password char is Unicode 0x25CF (9679)

				// To do: Check the Unicode value that is generating this glyph and if it is a 
				//        zero-width glyph then give the glyph an empty entry. We probably don't 
				//        want to skip the glyph altogether. Take into consideration mLayoutSettings.mbDisplayZWG.
				//        const Char kCharZWSP    = 0x200B;    /// 8203       Zero-Width Space
				//        const Char kCharZWNJ    = 0x200C;    /// 8204       Zero-Width Non-Joiner
				//        const Char kCharZWJ     = 0x200D;    /// 8205       Zero-Width Joiner
				//        const Char kCharZWNBSP  = 0xFEFF;    /// 65279      Zero-Width No-Break Space. Same as kCharBOM. Use kCharWJoin instead.
				//        const Char kCharWJoin   = 0x2060;    /// 8288       Word Joiner, acts the same as Zero-Width No-Break Space

				pFont->GetGlyphIds(&c, 1, &ga.mGlyphId, true); // 'true' here means to always return a valid glyph, possibly the replacement glyph.
				pFont->GetGlyphMetrics(ga.mGlyphId, glyphMetrics);

				ga.mfPenX = 0;
				ga.mfPenY = 0;
				ga.mfX1   =  glyphMetrics.mfHBearingX;
				ga.mfY1   =  glyphMetrics.mfHBearingY * -mLayoutSettings.mfYScale;

				#if EATEXT_VERTICAL_ENABLED
					if(mLayoutSettings.mTextStyleDefault.mOrientation == kOrientationHorizontal)
					{
						ga.mfX2      =  glyphMetrics.mfHBearingX + glyphMetrics.mfSizeX;
						ga.mfY2      = (glyphMetrics.mfHBearingY - glyphMetrics.mfSizeY) * -mLayoutSettings.mfYScale;
						ga.mfAdvance =  glyphMetrics.mfHAdvanceX;
					}
					else // kOrientationVertical
					{
						ga.mfX2      =  glyphMetrics.mfVBearingX + glyphMetrics.mfSizeX;
						ga.mfY2      = (glyphMetrics.mfVBearingY + glyphMetrics.mfSizeY) * -mLayoutSettings.mfYScale;
						ga.mfAdvance =  glyphMetrics.mfVAdvanceY;
					}
				#else
					// Treat as kOrientationHorizontal.
					ga.mfX2      =  glyphMetrics.mfHBearingX + glyphMetrics.mfSizeX;
					ga.mfY2      = (glyphMetrics.mfHBearingY - glyphMetrics.mfSizeY) * -mLayoutSettings.mfYScale;
					ga.mfAdvance =  glyphMetrics.mfHAdvanceX;
				#endif

				ga.mpFont = pFont;
				ga.mGLA.mGJC = kGJCNone;          // To do: fix this.
				ga.mGLA.mClusterPosition = 0;     // To do: fix this.
				ga.mGLA.mClusterSize = 1;         // To do: fix this.
				ga.mGLA.mbDiacritic = 0;          // To do: fix this.
				ga.mGLA.mbInvisible = (c == ' '); // To do: fix this.
				ga.mGLA.mbZeroWidth = 0;          // To do: fix this.

				*pGlyphIndexArray++ = nGlyphCount;
				if(pTextIndexArray)
					*pTextIndexArray++  = nGlyphCount;
			}

			++nGlyphCount;
			++it;
		} while(*it != kCharInvalid);

		#if (EATEXT_KERNING_SUPPORT > 0)
			Kerning kerning;

			// Apply kerning. It seems that this is best done as a post-processing pass, 
			// due to the volatile nature of glyph selection as we shape above.
			// To do: Convert this to (slightly faster) pointer iterator instead of array index iterator.
			uint32_t i = 0, iEnd = eastl::min_alt(nGlyphCount, nGlyphDisplayEntryArrayCapacity) - 1;

			while(i < iEnd)
			{
				if(pFont->GetKerning(pGlyphAttributesArray[i].mGlyphId, pGlyphAttributesArray[i + 1].mGlyphId, kerning, 0, true))
					pGlyphAttributesArray[i].mfAdvance += kerning.mfKernX;
				i++;
			}
		#endif
	}

	// Write a final entry for each index array which tells you how to match their ends.
	*pGlyphIndexArray = nGlyphCount;
	if(pTextIndexArray && (nGlyphCount < nGlyphDisplayEntryArrayCapacity))
		*pTextIndexArray = nGlyphCount;

	return nGlyphCount;
}


void Typesetter::OrderGlyphs()
{
	#if EATEXT_BIDI_SUPPORTED
		// The Unicode standard suggests an multi-pass algorithm in section 3.4 L2  
		// which involves repeated scans over the glyphs which reverse segments of them,
		// including the glyphs within the segments. We do things a little differently.
		// You very much want to read the examples in section L2 to understand what
		// it is that bidi reordering needs to do.

		if(mbNonGeneralScriptPresent) // We can't have RTL text unless we have non-general script, so this is a quick check that for all non-RTL locales will almost always evaluate to false.
		{
			// We dynamically calculate bidi presence. We can alternatively cache this value
			// when we do shaping.
			bool bBidiPresent = false;

			for(eastl_size_t i = 0, iEnd = mBidiRunInfoArray.size(); i < iEnd; ++i) // Usually iEnd is a value <= 3.
			{
				if(mBidiRunInfoArray[i].mnBidiLevel % 2)
				{
					bBidiPresent = true;
					break;
				}
			}

			if(bBidiPresent)
			{
				// Steps:
				//    - Re-order the runs. 
				//    - Move the glyphs referred to by the run to visually where the run is.
				//    - Reverse the glyphs in runs with an even (RTL) embedding level.

				RunInfoArray bidiRunInfoArrayNew; 
				ReorderBidiRunInfoArray(bidiRunInfoArrayNew);

				float fRunStartPos = mLineLayout.mGlyphLayoutInfoArray[0].mfPenX;

				for(eastl_size_t i = 0, iEnd = bidiRunInfoArrayNew.size(); i < iEnd; i++)
				{
					const RunInfo& runInfo = bidiRunInfoArrayNew[i];

					if(runInfo.mnCharEnd > runInfo.mnCharBegin) // If the run is non-empty...
					{
						const eastl_size_t  iGlyphBegin = mLineLayout.GetGlyphIndexFromCharIndex(runInfo.mnCharBegin);
						GlyphLayoutInfo&    gliBegin    = mLineLayout.mGlyphLayoutInfoArray[iGlyphBegin];
						const float         fGlyphMin   = (gliBegin.mfAdvance > 0) ? gliBegin.mfPenX : (gliBegin.mfPenX + gliBegin.mfAdvance);
						const float         fOffset     = fRunStartPos - gliBegin.mfPenX;

						// What's the best way to get the width of the run? Last glyph advance or next run pen X?
						// It turns out that they ought to always be equal, since run changes will not be linked
						// by kerned glyphs. However, 'next run pen x' would be the more correct solution.
						const eastl_size_t iGlyphEnd  = mLineLayout.GetGlyphIndexFromCharIndex(runInfo.mnCharEnd);
						GlyphLayoutInfo&   gliLast    = mLineLayout.mGlyphLayoutInfoArray[iGlyphEnd - 1];    // This isn't correct, though it will work most of the time. We need to go back and find the base char of clusters.
						const float        fGlyphMax  = (gliLast.mfAdvance > 0) ? (gliLast.mfPenX + gliLast.mfAdvance) : gliLast.mfPenX;
						const float        fRunWidth  = (fGlyphMax - fGlyphMin);

						// EA_ASSERT(gliLast.mfAdvance != 0.f); // This will fail, and we need to fix the problem. See a couple lines above.

						mLineLayout.OffsetSegment(fOffset, 0, iGlyphBegin, iGlyphEnd);

						// Reverse the glyphs in RTL runs.
						if(runInfo.mnBidiLevel % 2) // If the run is RTL...
							ReverseGlyphs(&gliBegin, &gliLast + 1, fRunStartPos, fRunStartPos + fRunWidth);

						fRunStartPos += fRunWidth;
					}
				}
			}
		}
	#endif
}


void Typesetter::SubstituteEllipsis()
{
    // EA_ASSERT(mLineState == kLineStateFull); Disabled, as the calling function hasn't set kLineStateFull yet when calling us.

    if(mLineLayout.mLineMetrics.mfSpace > mfLayoutSpace)
    {
        eastl_size_t i, size;

        // 0. Assert pre-conditions.
        EA_ASSERT(!mLineLayout.mAnalysisInfoArray.empty());
        Validate();

        // 1. Find the ellipsis glyph and get its metrics.
        Char            c = kCharEllipsis;
        GlyphId         glyphIdArray[4]; // We should need only one, but we are putting some future-proof into this.
        eastl_size_t    glyphIdCount = 0;
        GlyphMetrics    glyphMetrics;
        GlyphInfo       glyphInfo;
        GlyphLayoutInfo glyphLayoutInfo;
        AnalysisInfo*   pAnalysisInfo = &mLineLayout.mAnalysisInfoArray[0]; // We currently use the font used for the first glyph in our line.

        glyphLayoutInfo.mpFont = pAnalysisInfo->mpFont;
        GetGlyphsForChar(&c, 1, pAnalysisInfo, glyphIdArray, glyphIdCount, EATEXT_CHAR("_"), 1); // An alternative would be the multi-glyph sequence of "...". However, a large majority of modern fonts have true ellipsis. Also, "..." is "bad typography" and we want to discourage it.
        glyphLayoutInfo.mpFont->GetGlyphMetrics(glyphIdArray[0], glyphMetrics);
        SetGlyphLayoutInfo(glyphLayoutInfo, 0, glyphMetrics);
        glyphInfo.mGJC              = kGJCNone;
        glyphInfo.mbGlyphIsObject   = 0;
        glyphInfo.mClusterPosition  = 0;
        glyphInfo.mClusterSize      = 1;
        glyphInfo.mClusterBreakable = 0;
        glyphInfo.mCharCount        = 1;
        glyphInfo.mDirection        = kDirectionLTR; // This value may change below.
        glyphInfo.mOpenTypeLookupFlags = 0;
        glyphInfo.mScriptFlags = 0;

        // 2. Find the last glyph on the line that begins a cluster and whose prev char xpen + advance + ellipsis advance < layout width.
        eastl_size_t ellipsisGlyphIndex = 0;
        float fEllipsisPenX = 0;
        const float fPenMin = mfLayoutSpace - glyphLayoutInfo.mfAdvance;

        for(i = mLineLayout.mGlyphLayoutInfoArray.size() - 1, size = mLineLayout.mGlyphLayoutInfoArray.size(); i < size; i--) // eastl__size_t is unsigned and doesn't go negative.
        {
            if((mLineLayout.mGlyphInfoArray[i].mClusterPosition == 0) &&
               (mLineLayout.mGlyphLayoutInfoArray[i].mfPenX <= fPenMin)) // If we are on a cluster boundary...
            {
                ellipsisGlyphIndex = i;
                fEllipsisPenX      = mLineLayout.mGlyphLayoutInfoArray[i].mfPenX;
                break;
            }
        }

        // 3. Replace this last glyph with the ellipsis glyph and its info and metrics. Leave GlyphInfo::mDirection as-is, though.
        glyphInfo.mDirection = mLineLayout.mGlyphInfoArray[ellipsisGlyphIndex].mDirection;
        glyphLayoutInfo.mfPenX += fEllipsisPenX;
        glyphLayoutInfo.mfX1   += fEllipsisPenX;
        glyphLayoutInfo.mfX2   += fEllipsisPenX;
        mLineLayout.mGlyphArray[ellipsisGlyphIndex]           = glyphIdArray[0];
        mLineLayout.mGlyphInfoArray[ellipsisGlyphIndex]       = glyphInfo;
        mLineLayout.mGlyphLayoutInfoArray[ellipsisGlyphIndex] = glyphLayoutInfo;

        // 4. Chop GlyphArray, GlyphInfoArray, GlyphLayoutInfo, and CharIndexArray array to the position of the ellipsis glyph.
        mLineLayout.mGlyphArray          .resize(ellipsisGlyphIndex + 1);
        mLineLayout.mGlyphInfoArray      .resize(ellipsisGlyphIndex + 1);
        mLineLayout.mGlyphLayoutInfoArray.resize(ellipsisGlyphIndex + 1);
        mLineLayout.mCharIndexArray      .resize(ellipsisGlyphIndex + 1);

        // 5. Set all the replaced entries of GlyphIndexArray to refer to the ellipsis glyph index.
        for(i = mLineLayout.mGlyphIndexArray.size() - 1, size = mLineLayout.mGlyphIndexArray.size(); i < size; i--) // eastl__size_t is unsigned and doesn't go negative.
        {
            if(mLineLayout.mGlyphIndexArray[i] > (uint32_t)ellipsisGlyphIndex)
               mLineLayout.mGlyphIndexArray[i] = (uint32_t)ellipsisGlyphIndex;
            else
                break;
        }
    }
}


void Bezier2D::Set(const Point* pControlPointArray)
{
	memcpy(mControlPoints, pControlPointArray, sizeof(mControlPoints));
	mCurveLength = 0.f;

	float fDistanceMin = 1000000.f;
	float fDistanceMax = 0.f;
	Point pt0;
	Point pt1;

	GetPoint(0.f, pt0);

	// Sample the distance along the curve. Note that we move in increments  
	// that are power-of-two divisions of 1.0. 0.015625 is 1.0/64.0.
	// To do: Make the constants here configurable.

	for(float t = 0.015625f; t < 1.010f; t += 0.015625f, pt0 = pt1)
	{
		GetPoint(t, pt1);

		const float fDistance = Bezier::GetDistance(pt0, pt1);

		mCurveLength += fDistance;

		if(fDistance < fDistanceMin)
			fDistanceMin = fDistance;
		if(fDistance > fDistanceMax)
			fDistanceMax = fDistance;
	}

	// This calculation doesn't work well at all. We really need to find  
	// something that works better. This can't be very hard to do.
	mbLinearMovement = ((fabsf(fDistanceMin - fDistanceMax) / fDistanceMin) < 0.5f);
}


void Bezier2D::GetPoint(float t, Point& pt)
{
	const float tm1  = 1 - t;
	const float tm13 = tm1 * tm1 * tm1;
	const float t3   = t * t * t;
	const float a    = 3 * t * tm1 * tm1;
	const float b    = 3 * t * t * tm1;

	pt.mX = ((tm13 * mControlPoints[0].mX) + (a * mControlPoints[1].mX) + (b * mControlPoints[2].mX) + (t3 * mControlPoints[3].mX));
	pt.mY = ((tm13 * mControlPoints[0].mY) + (a * mControlPoints[1].mY) + (b * mControlPoints[2].mY) + (t3 * mControlPoints[3].mY));
}


index_t LineLayout::GetTextPositionFromDisplayPosition(float xPosition, float /*yPosition*/, 
													   bool bRequireGlyphHit, PickType pickType, 
													   GlyphSide& glyphSide, Direction layoutDirection) const
{
	// We walk the string linearly from beginning to end. 
	// Usually these strings are only 10 to 50 characters in length.
	// We need to deal with RTL text.
	// We need to deal with clusters that are breakable, such as ligatures and some complex script glyphs.

	index_t iChar = kIndexInvalid;

	// These variables serve to help us deduce an answer when the 
	// input xPosition is outside the range of the glyphs in the lineLayout.
	Span span = { FLT_MAX, -FLT_MAX };

	// Test each glyph in turn.
	for(index_t iGlyph = 0, iGlyphEnd = mGlyphLayoutInfoArray.size(); iGlyph < iGlyphEnd; ++iGlyph)
	{
		// To do: We need to deal with grapheme clusters. If fRelativeLogicalPosition > 0.5 then
		// we want to use the end side of the last glyph in the grapheme cluster. I think the easiest
		// way to deal with this is to get the grapheme cluster here and make a union of its individual
		// glyphs' bounding boxes and test against that.

		const GlyphLayoutInfo* const pGlyphLayoutInfo = &mGlyphLayoutInfoArray[iGlyph];

		float       fRelativeLogicalPosition = -1.f;
		const float fPositionBegin           = pGlyphLayoutInfo->mfPenX;
		const float fPositionEnd             = pGlyphLayoutInfo->mfPenX + pGlyphLayoutInfo->mfAdvance;

		if(fPositionBegin < fPositionEnd) // If the glyph is LTR...
		{
			//bTextIsLTR = true;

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
			//bTextIsLTR = false;

			if(fPositionEnd < span.mfBegin)
				span.mfBegin = fPositionEnd;

			if(fPositionBegin > span.mfEnd)
				span.mfEnd = fPositionBegin;

			if((xPosition >= fPositionEnd) && (xPosition < fPositionBegin))
			{
				// We subtract 1.f from this because we want the logical position of the text as opposed to
				// the visual position of the text. Thus if xPosition is at the right side of the glyph
				// in RTL text, we want fRelativeLogicalPosition to be 0.0 for that glyph and not 1.0.
				fRelativeLogicalPosition = (1.f - ((xPosition - fPositionEnd) / (fPositionBegin - fPositionEnd)));
				glyphSide = ((fRelativeLogicalPosition < 0.5f) ? kGlyphSideBefore : kGlyphSideAfter);
			}
		}

		if(fRelativeLogicalPosition != -1.f) // If a hit was achieved above...
		{
			// To do: We need to deal with the possibility that the char is a ligature.
			// If so, then we want to use fRelativeLogicalPosition to tell which char we 
			// want to return to the user.

			if((pickType == kPickTypeInsertion) && (glyphSide == kGlyphSideAfter))
			{
				glyphSide = kGlyphSideBefore;
				++iGlyph;
				EA_ASSERT(iGlyph <= mGlyphLayoutInfoArray.size());
			}

			iChar = GetCharIndexFromGlyphIndex(iGlyph);
			return iChar;
		}
	}

	if(!bRequireGlyphHit) // If the user 
	{
		// In this case either our glyph array was empty or xPosition was to the left or to the right of
		// our glyphs. So we have a little logic to figure out what we should return. What we return is
		// going to be based on xPosition and on the base paragraph directionality (LTR or RTL). If the 
		// base direction is RTL, then an xPosition to the right of the line refers to the beginning of 
		// the line's text, and thus we return a char index of zero.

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
			EA_ASSERT((xPosition + 1.f) > span.mfEnd); // +1 to deal with roundoff errors.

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


uint32_t Layout::LayoutTextLine(const Char* pText, uint32_t nTextSize, 
								float x, float y, 
								const TextStyle* pTextStyle,
								GlyphDisplayEntry* pGlyphDisplayEntryArray, uint32_t nGlyphDisplayEntryArrayCapacity,
								LayoutMetrics* pLayoutMetrics)
{
	#if EATEXT_THREAD_SAFETY_ENABLED
		EA::Thread::AutoFutex autoMutex(gLayoutScratchpad.mMutex);
	#endif

	uint32_t        nGlyphCountTotal = 0;
	LayoutMetrics   layoutMetrics;

	if(!pTextStyle)
		pTextStyle = &mLayoutSettings.mTextStyleDefault;

	if(nTextSize)
	{
		// EA_ASSERT(mLayoutSettings.mFontSelection.mpFontArray[0]); Possibly enable this assert.
		if(mLayoutSettings.mFontSelection.empty())
			SetLayoutFonts(pTextStyle);

		EA_ASSERT_MESSAGE(!mLayoutSettings.mFontSelection.empty(), "Layout::LayoutTextLine: No fonts to work with.");

		const TextRun textRun(pText, (uint32_t)nTextSize);
		AnalysisArray& analysisArray = GetLayoutLineAnalysisArray();
		analysisArray.clear();

		// We generally must analyze the entire paragraph, as reordering could move glyphs positions around.
		AnalyzeText(&textRun, 1, analysisArray, NULL);
		EA_ASSERT(!analysisArray.empty());

		if(nGlyphDisplayEntryArrayCapacity > LayoutScratchpad::kBufferSize)  // We are using own own buffer for shaping, at it has a max size.
			nGlyphDisplayEntryArrayCapacity = LayoutScratchpad::kBufferSize; // So even if the user passes in more, we are stuck with this max size.

		// Shape all glyphs on the line.
		const uint32_t nGlyphCount = ShapeGlyphs(&textRun, 1, gLayoutScratchpad.mGlyphIndexArray, &analysisArray.front(), (uint32_t)analysisArray.size(),
											   gLayoutScratchpad.mGlyphAttributesArray, nGlyphDisplayEntryArrayCapacity, NULL);

		GetBaselineAndDescent(gLayoutScratchpad.mGlyphAttributesArray, eastl::min_alt(nGlyphCount, nGlyphDisplayEntryArrayCapacity), &layoutMetrics);

		if(nGlyphCount <= nGlyphDisplayEntryArrayCapacity)
		{
			if(mLayoutSettings.mbCellTopPosition)
				y += (layoutMetrics.mfBaseline * mLayoutSettings.mfYScale);

			// If there are more than one analysis, do ordering. Actually, ordering is needed only if there are differing directions.
			if(analysisArray.size() > 1)
				OrderText(&analysisArray.front(), (uint32_t)analysisArray.size(), &analysisArray.front());

			// Create a high level display list.
			nGlyphCountTotal = PlaceGlyphs(&analysisArray.front(), (uint32_t)analysisArray.size(), gLayoutScratchpad.mGlyphIndexArray,
										   gLayoutScratchpad.mGlyphAttributesArray, LayoutScratchpad::kBufferSize, x, y, pGlyphDisplayEntryArray);
		}
	}
	else
	{
		layoutMetrics.mfBaseline = 1; // We use a small number instead of zero in order to help prevent divide by zero errors a user might forget to deal with.
		layoutMetrics.mfDescent  = 0;
	}

	if(pLayoutMetrics)
	{
		pLayoutMetrics->mfBaseline  = layoutMetrics.mfBaseline;
		pLayoutMetrics->mfDescent   = layoutMetrics.mfDescent;
		pLayoutMetrics->mnSize      = nTextSize;
		pLayoutMetrics->mnLineCount = 1;

		// To do: This supports horizontal text only. Fix this to deal with vertical as well.
		if(nGlyphCountTotal)
			pLayoutMetrics->mfSpace = ((pGlyphDisplayEntryArray[nGlyphCountTotal - 1].mfPenX + gLayoutScratchpad.mGlyphAttributesArray[nGlyphCountTotal - 1].mfAdvance)) - x;
		else
			pLayoutMetrics->mfSpace = 0;

		// We make an assumption that the glyph generation above is consistent with our space identification here.
		uint32_t nVisibleSize = nTextSize;

		while(nVisibleSize > 0)
		{
			if(!IsSpace(pText[nVisibleSize - 1], kSTAll, false))
				break;
			--nVisibleSize;
		}

		pLayoutMetrics->mnVisibleSize  = nVisibleSize;
		pLayoutMetrics->mfVisibleSpace = 0;

		// What we do here is convert the text index to a glyph index, and then get the width up to the point of that glyph.
		const uint32_t nGlyphCountVisible = nVisibleSize ? gLayoutScratchpad.mGlyphIndexArray[nVisibleSize - 1] + 1 : 0;

		if(nGlyphCountVisible > 0)
		{
			#if EATEXT_VERTICAL_ENABLED
				if(pTextStyle->mOrientation == kOrientationHorizontal)
					pLayoutMetrics->mfVisibleSpace = ((pGlyphDisplayEntryArray[nGlyphCountVisible - 1].mfPenX + gLayoutScratchpad.mGlyphAttributesArray[nGlyphCountVisible - 1].mfAdvance)) - x;
				else
					pLayoutMetrics->mfVisibleSpace = ((pGlyphDisplayEntryArray[nGlyphCountVisible - 1].mfPenY + gLayoutScratchpad.mGlyphAttributesArray[nGlyphCountVisible - 1].mfAdvance)) - y;
			#else
				pLayoutMetrics->mfVisibleSpace = ((pGlyphDisplayEntryArray[nGlyphCountVisible - 1].mfPenX + gLayoutScratchpad.mGlyphAttributesArray[nGlyphCountVisible - 1].mfAdvance)) - x;
			#endif
		}
	}

	return nGlyphCountTotal;
}


uint32_t Layout::LineBreakText(const TextRun* pTextRunArray, uint32_t nTextRunArraySize, uint32_t nTextStartIndex, uint32_t nTextSize, const uint32_t* pGlyphIndexArray,
							 AnalysisArray* pAnalysisArray, 
							 const GlyphAttributes* pGlyphArray, const uint32_t* pTextIndexArray,
							 float fSpace, uint32_t* pTextLineEndArray, uint32_t nTextLineEndArraySize, float* pTextLineSpaceArray)
{
	uint32_t          nLineCount = 0;
	uint32_t          nTextIndex = nTextStartIndex;
	TextRunIterator it(pTextRunArray, (uint32_t)nTextRunArraySize, (uint32_t)nTextStartIndex);
	TextRunIterator itPrev(it);

	if(fSpace < 0.1f)
		fSpace = 0.1f; // Set the space to at least some tiny amount.

	// Make it so that nTextSize is not the size of the block of text to line break but instead is now the end index in that block.
	nTextSize = nTextStartIndex + nTextSize;

	EA_ASSERT(pTextLineEndArray && nTextLineEndArraySize);

	// Run a loop, once for each line.
	while((nTextIndex < nTextSize) && (nLineCount < nTextLineEndArraySize)) // While input isn't exhausted and output isn't exhausted...
	{
		// 'it' points to the current text, which should be the same as the text at position pTextIndexArray[nGlyphIndex].
		// EA_ASSERT(it == 'text at position pTextIndexArray[nGlyphIndex]');

		float  fCurrentSpace = 0.f;
		float  fNewSpace = 0.f;
		uint32_t nCurrentWordTextSize = 0;
		uint32_t nCurrentWordTextEndIndex = 0;
		uint32_t nCurrentWordGlyphBeginIndex = 0;
		uint32_t nCurrentWordGlyphEndIndex = 0;
		Char   cWordEnd = 0;

		EA_ASSERT(it.GetPosition() == nTextIndex);

		while((nTextIndex < nTextSize) && (fCurrentSpace <= fSpace) && !IsCharNewline(cWordEnd)) //  While input isn't exhausted and there is still space on the first line and we haven't hit a foreced newline...
		{
			itPrev = it; // Save the position of the beginning of the word, as the iterator will be incremented on the next loop.

			// At this point we have a pointer to text and a pointer to corresponding glyphs.
			// We need to calculate break opportunities based on text but need to calculate space based on glyphs.
			// We find one word of text and find the corresponding word in terms of glyphs.
			nCurrentWordTextSize        = GetWord(it, cWordEnd);
			nCurrentWordTextEndIndex    = nTextIndex + nCurrentWordTextSize;
			nCurrentWordGlyphBeginIndex = pGlyphIndexArray[nTextIndex];
			nCurrentWordGlyphEndIndex   = pGlyphIndexArray[nCurrentWordTextEndIndex];

			fNewSpace = fCurrentSpace;
			for(uint32_t i = nCurrentWordGlyphBeginIndex; i < nCurrentWordGlyphEndIndex; i++)
			{
				const float fAdvance = pGlyphArray[i].mfAdvance;

				if(fAdvance > 0.f) // Ignore characters that go backwards, as they would screw up the advance calculation.
				{
					fNewSpace += fAdvance;

					if(fNewSpace > fSpace) // If the new word doesn't fit...
						goto SpaceEnd; // C++ doesn't have a way to exit multiple loops, so it's most efficient for us to use goto.
				}
			}

			fCurrentSpace = fNewSpace;
			nTextIndex    = nCurrentWordTextEndIndex;
			EA_ASSERT(it.GetPosition() == nTextIndex);
		}

		SpaceEnd:
		// At this point 'itPrev' points to the previous word begin and 'it' points to the next word begin.
		// For empty input text, 'itPrev' and 'it' will be equal. But this shouldn't happen because we only execute this code if the text is non-empty.
		EA_ASSERT((nTextIndex == nTextStartIndex) || !(it == itPrev));

		if(nTextIndex == nTextStartIndex) // If nothing fit in the space...
		{
			switch(mLayoutSettings.mTextStyleDefault.mTextWrap)
			{
				case kTWSoft:
				case kTWWrap:
				case kTWNone:
				default: // Fall through to kTWHard, as that's the safest mode.
				case kTWHard:
				case kTWInherit:
				{
					// What we do here is just place the first word as if it was able to fit.
					// Leave 'it' where it is.
					fCurrentSpace += fNewSpace;
					nTextIndex     = nCurrentWordTextEndIndex;
					EA_ASSERT(it.GetPosition() == nTextIndex);
					break;
				}

				case kTWEmergency:  // Since nLength > 0 and nCurrentGlyphCount == 0, there must be a long initial word or a small nWidth.
				{
					it = itPrev; // Go back to the beginning.
					EA_ASSERT(it.GetPosition() == nTextIndex);

					// Here we simply start grabbing chars until we hit the right side of the space.
					fCurrentSpace = 0.f;

					for(uint32_t i = pGlyphIndexArray[nTextIndex]; (nTextIndex < nTextSize) && (fCurrentSpace < fSpace); i++)
					{
						const float fAdvance = pGlyphArray[i].mfAdvance;

						if(fAdvance > 0.f) // Ignore characters that go backwards, as they would screw up the advance calculation.
						{
							fCurrentSpace += fAdvance;

							if(fCurrentSpace < fSpace)
							{
								while(nTextIndex <= pTextIndexArray[i]) // There can be 0, 1, or more iterations of this loop.
								{
									++nTextIndex;
									++it;
								}
							}
						}
					}
					EA_ASSERT(it.GetPosition() == nTextIndex);
					break;
				}
			}
		}     // Note: We need to be very careful about this fNewSpace > fSpace expression.
		else if((nTextIndex < nTextSize) && ((fNewSpace > fSpace) || !IsCharNewline(cWordEnd))) // Else the line has glyphs on it but we ran out of space before all glyphs could fit on the line.
		{
			it = itPrev; // Go to the beginning of the previous word, which should be the first word for the next line.
			EA_ASSERT(it.GetPosition() == nTextIndex);
		}

		// Any space characters after the end of the width are invisible and should 
		// be included as part of the fitting characters. But we only allow at most
		// one of them. 
		const Char cCurrent = *it;
		if((cCurrent == ' ') && (cWordEnd != ' ') && (nTextIndex < nTextSize)) // To do: fix this to check for whitespace and also possibly make the text index check redundant so it can be removed.
		{
			++it;          // We know that 'it' points to a single standalone (i.e. non-clustered) Char, so a simple increment is OK here.
			++nTextIndex;
		}

		EA_ASSERT(fCurrentSpace > 0.f);
		if(fCurrentSpace < 0.1f)
			fCurrentSpace = 0.1f;

		if(nTextIndex > nTextStartIndex) // If any text was fitted into the space...
		{
			if(pTextLineSpaceArray)
				pTextLineSpaceArray[nLineCount] = fCurrentSpace;
			pTextLineEndArray[nLineCount] = nTextStartIndex = nTextIndex; // Prepare to fit a new line of text.
			nLineCount++;

			// Possibly split an AnalysisArray entry here if an entry is found to straddle a line.
			// The reason we would want to split the AnalysisArray is that reordering of text must
			// be done via the Analysis information and must be done independently for each line.
			// Thus, an Analysis must not cross two lines. So if we find such an Analysis, we split 
			// it so that the first part of it is on one line and the second is on the next line.
			if(pAnalysisArray)
			{
				for(AnalysisArray::iterator itAA = pAnalysisArray->begin(); itAA != pAnalysisArray->end(); ++itAA) // This is a linear search, but in practice there are rarely more three Analysis items, so this will not be slow.
				{
					Analysis& analysis = *itAA;

					if((nTextStartIndex >= analysis.mnPosition) && (nTextStartIndex < (analysis.mnPosition + analysis.mnLength))) // If the line start is in this Analysis.
					{
						if(nTextStartIndex > analysis.mnPosition) // If the line start is somewhere in *the middle* of the Analysis...
						{
							// We split the analysis 
							Analysis analysisNew(analysis);
							analysisNew.mnLength = nTextStartIndex - analysis.mnPosition;
							analysis.mnPosition  = nTextStartIndex;
							analysis.mnLength   -= analysisNew.mnLength;
							pAnalysisArray->insert(itAA, analysisNew);
						}

						break;
					}
				}
			}
		}
		else
			break; // The first time any text doesn't fit, then no more text can ever fit.
	}

	return nLineCount;
}


uint32_t Layout::LayoutTextParagraph(const Char* pText, uint32_t nTextSize, 
								   float fRectLeft, float fRectTop, float fRectRight, float fRectBottom, 
								   const TextStyle* pTextStyle,
								   GlyphDisplayEntry* pGlyphDisplayEntryArray, uint32_t nGlyphDisplayEntryArrayCapacity,
								   LayoutMetrics* pLayoutMetrics)
{
	#if EATEXT_THREAD_SAFETY_ENABLED
		EA::Thread::AutoFutex autoMutex(gLayoutScratchpad.mMutex);
	#endif

	uint32_t        nGlyphCountTotal = 0;
	LayoutMetrics   layoutMetrics;
	uint32_t        nLineCount;

	if(!pTextStyle)
		pTextStyle = &mLayoutSettings.mTextStyleDefault;

	nLineCount = 0;
	layoutMetrics.mfBaseline = 1; // We use a small number instead of zero in order to help prevent divide by zero errors a user might forget to deal with.
	layoutMetrics.mfDescent  = 0;

	if(nTextSize)
	{
		// EA_ASSERT(mLayoutSettings.mFontSelection.mpFontArray[0]); Possibly enable this assert.
		if(mLayoutSettings.mFontSelection.empty())
			SetLayoutFonts(pTextStyle);

		EA_ASSERT_MESSAGE(!mLayoutSettings.mFontSelection.empty(), "Layout::LayoutTextParagraph: No fonts to work with.");

		const TextRun textRun(pText, (uint32_t)nTextSize);
		AnalysisArray& analysisArray = GetParagraphAnalysisArray();
		analysisArray.clear();

		// We generally must analyze the entire paragraph, as reordering could move glyphs positions around.
		AnalyzeText(&textRun, 1, analysisArray, NULL);
		EA_ASSERT(!analysisArray.empty());

		if(nGlyphDisplayEntryArrayCapacity > LayoutScratchpad::kBufferSize)  // We are using own own buffer for shaping, at it has a max size.
			nGlyphDisplayEntryArrayCapacity = LayoutScratchpad::kBufferSize; // So even if the user passes in more, we are stuck with this max size.

		// We shape all glyphs in the paragraph, even if they don't fit within the paragraph rectangle.
		// It may be feasible to do some guessing about what text will fit within the area and only 
		// shape those glyphs. On the other hand, most of the time the entire paragraph fits.
		uint32_t nGlyphCount = ShapeGlyphs(&textRun, 1, gLayoutScratchpad.mGlyphIndexArray, &analysisArray.front(), (uint32_t)analysisArray.size(),
											gLayoutScratchpad.mGlyphAttributesArray, nGlyphDisplayEntryArrayCapacity, gLayoutScratchpad.mTextIndexArray);

		if(nGlyphCount <= nGlyphDisplayEntryArrayCapacity)
		{
			// Note that we calculate the baseline and descent here for the entire paragraph instead of 
			// on a line by line basis. This results in all paragraph lines being the same distance apart.
			// For some uses this is undesirable. For the time being the only resolution is to write your
			// own layout. An HTML display would want per-line metrics, but an HTML display would always
			// write its own layout.
			GetBaselineAndDescent(gLayoutScratchpad.mGlyphAttributesArray, nGlyphCount, &layoutMetrics); // To do: Have ShapeGlyphs tell us where the last different font is, so GetBaselineAndDescent can be fast.
			const float fLineHeight    = (layoutMetrics.mfBaseline - layoutMetrics.mfDescent); // This is always going to be a positive value.
			const float fLineIncrement = fLineHeight * mLayoutSettings.mfYScale; // Could be a positive or negative value.

			// Calculate all line breaks. This will tell us how many lines there are so we can know 
			// how to position the paragraph vertically. 
			uint32_t pTextLineEndArray[256];
			float  pTextLineSpaceArray[256];

			nLineCount = LineBreakText(&textRun, 1, 0, nTextSize, gLayoutScratchpad.mGlyphIndexArray, &analysisArray, gLayoutScratchpad.mGlyphAttributesArray, gLayoutScratchpad.mTextIndexArray,
										fRectRight - fRectLeft, pTextLineEndArray, 256, pTextLineSpaceArray);

			// Calculate the paragraph vertical position.
			float yBegin;

			switch(pTextStyle->mVAlignment)
			{
				case kVABottom:
					yBegin = fRectBottom - ((nLineCount * fLineHeight) * mLayoutSettings.mfYScale);
					break;
				case kVACenter:{ // mLayoutSettings.mfYScale
					const float fRectangleHeight = fRectBottom - fRectTop;
					const float fParagraphHeight = (int)nLineCount * fLineHeight;
					yBegin = fRectTop + (((fRectangleHeight - fParagraphHeight) * 0.5f) * mLayoutSettings.mfYScale);
					break;
				}
				case kVATop:
				case kVAInherit:
				default:
					yBegin = fRectTop;
					break;
			}

			yBegin += (layoutMetrics.mfBaseline * mLayoutSettings.mfYScale); // Move layout position from top of cell to baseline.

			// Place the glyphs for each line.
			uint32_t nAnalysisBegin = 0;
			uint32_t nAnalysisEnd = 0;
			uint32_t nAnalysisSize = (uint32_t)analysisArray.size();
			float    y = yBegin;
			float    x;

			for(uint32_t i = 0; i < nLineCount; i++)
			{
				// Find the span of analyses that are within this line. The analyses should fit perfectly.
				while((nAnalysisEnd < nAnalysisSize) && ((analysisArray[nAnalysisEnd].mnPosition + analysisArray[nAnalysisEnd].mnLength) <= pTextLineEndArray[i]))
					nAnalysisEnd++;

				// If there is more than one analysis, do ordering. Actually, ordering is needed only if there are differing directions.
				if((nAnalysisEnd - nAnalysisBegin) > 1)
					OrderText(&analysisArray[nAnalysisBegin], nAnalysisEnd - nAnalysisBegin, &analysisArray[nAnalysisBegin]);

				// Create a high level display list.
				switch(pTextStyle->mHAlignment){
					case kHARight:
						// Note: we don't currently deal with whitespace at the end of the line. It would be proper to do so.
						// We can solve this by finding trailing whitespace here or we can solve it by adding an extra parameter
						// to the LineBreakText function which returns visible line space as well as line space.
						x = fRectRight - pTextLineSpaceArray[i];
						break;
					case kHACenter:
						x = fRectLeft + (((fRectRight - fRectLeft) - pTextLineSpaceArray[i]) * 0.5f);
						break;
					case kHAJustify:
					case kHALeft:
					case kHAInherit:
					default:
						x = fRectLeft;
						break;
				}

				if(pTextStyle->mHAlignment == kHAJustify) // If justifying text...
				{
					const uint32_t nTextIndexBegin = analysisArray[nAnalysisBegin].mnPosition;
					const uint32_t nTextIndexEnd   = analysisArray[nAnalysisEnd - 1].mnPosition + analysisArray[nAnalysisEnd - 1].mnLength;

					JustifyGlyphs(&textRun, 1, nTextIndexBegin, nTextIndexEnd - nTextIndexBegin, gLayoutScratchpad.mGlyphIndexArray,
								   gLayoutScratchpad.mGlyphAttributesArray, nGlyphDisplayEntryArrayCapacity, 
								   gLayoutScratchpad.mTextIndexArray, ((fRectRight - fRectLeft) - pTextLineSpaceArray[i]), false);
				}

				nGlyphCount = PlaceGlyphs(&analysisArray[nAnalysisBegin], nAnalysisEnd - nAnalysisBegin, gLayoutScratchpad.mGlyphIndexArray,
										  gLayoutScratchpad.mGlyphAttributesArray, nGlyphDisplayEntryArrayCapacity, 
										  x, y, pGlyphDisplayEntryArray + nGlyphCountTotal);

				// Reset data for the next line.
				nGlyphCountTotal += nGlyphCount;
				nAnalysisBegin    = nAnalysisEnd;
				y                += fLineIncrement;
			}
		}
	}

	if(pLayoutMetrics)
	{
		pLayoutMetrics->mnSize         = nTextSize; // To do: Fix this, as using nTextSize here is incorrect when space ran out.
		pLayoutMetrics->mfSpace        = (int)nLineCount * (layoutMetrics.mfBaseline - layoutMetrics.mfDescent);
		pLayoutMetrics->mnVisibleSize  = nTextSize; // To do: Fix this, as it is not taking into account trailing space. For paragraph layout, you usually shouldn't care about this parameter.
		pLayoutMetrics->mfVisibleSpace = pLayoutMetrics->mfSpace;
		pLayoutMetrics->mfBaseline     = layoutMetrics.mfBaseline;
		pLayoutMetrics->mfDescent      = layoutMetrics.mfDescent;
		pLayoutMetrics->mnLineCount    = nLineCount;
	}

	return nGlyphCountTotal;
}


EATEXT_API uint32_t CreateInstructionList(const char* pInstructionString, EA::Text::EIWord* pInstructionList, uint32_t /*instructionListCapacity*/, int32_t* pErrorLine)
{
	using namespace EA::Text;

	const char* pInstructionStringEnd = pInstructionString + strlen(pInstructionString);
	const char* pLineNext(pInstructionString);
	const char* pLine;
	const char* pLineEnd;
	const int   kMaxCommandCount = 6;
	const int   kMaxCommandSize = 32;
	char        pCommand[kMaxCommandCount][kMaxCommandSize];
	int         nCommandCount;
	uint32_t    instructionCount = 0;
	int32_t     nCurrentLine = 1;   // We'll use 1-based counting for the text lines.
	int32_t     nErrorLine = -1;

	do{
		pLine    = pLineNext;
		pLineEnd = EA::StdC::GetTextLine(pLine, pInstructionStringEnd, &pLineNext);

		// Read the instruction name into pCommand.
		memset(pCommand, 0, sizeof(pCommand));

		for(nCommandCount = 0; (nCommandCount < kMaxCommandCount) && EA::StdC::SplitTokenSeparated(pLine, pLineEnd - pLine, (char8_t)' ', &pCommand[nCommandCount][0], kMaxCommandSize, &pLine); ++nCommandCount)
		{
			// Do nothing; just loop.
		}

		if(nCommandCount)
		{
			if(EA::StdC::Stricmp(pCommand[0], "SetExpansion") == 0)
			{
				if(nCommandCount < 3)
					nErrorLine = nCurrentLine;
				pInstructionList[instructionCount++].mU32 = kEISetExpansion;
				pInstructionList[instructionCount++].mU32 = EA::StdC::AtoU32(pCommand[1]);
				pInstructionList[instructionCount++].mU32 = EA::StdC::AtoU32(pCommand[2]);
			}
			else if(EA::StdC::Stricmp(pCommand[0], "SetGlyphMinAlpha") == 0)
			{
				if(nCommandCount < 2)
					nErrorLine = nCurrentLine;
				pInstructionList[instructionCount++].mU32 = kEISetGlyphMinAlpha;
				pInstructionList[instructionCount++].mU32 = EA::StdC::AtoU32(pCommand[1]);
			}
			else if(EA::StdC::Stricmp(pCommand[0], "SetGlyphColor") == 0)
			{
				if(nCommandCount < 2)
					nErrorLine = nCurrentLine;
				pInstructionList[instructionCount++].mU32 = kEISetGlyphColor;
				pInstructionList[instructionCount++].mU32 = EA::StdC::StrtoU32(pCommand[1], NULL, 16);
			}
			else if(EA::StdC::Stricmp(pCommand[0], "SetGlyphOffset") == 0)
			{
				if(nCommandCount < 3)
					nErrorLine = nCurrentLine;
				pInstructionList[instructionCount++].mU32 = kEISetGlyphOffset;
				pInstructionList[instructionCount++].mI32 = EA::StdC::AtoI32(pCommand[1]);
				pInstructionList[instructionCount++].mI32 = EA::StdC::AtoI32(pCommand[2]);
			}
			else if(EA::StdC::Stricmp(pCommand[0], "SetGlyphHSpace") == 0)
			{
				if(nCommandCount < 3)
					nErrorLine = nCurrentLine;
				pInstructionList[instructionCount++].mU32 = kEISetGlyphHSpace;
				pInstructionList[instructionCount++].mI32 = EA::StdC::AtoI32(pCommand[1]);
				pInstructionList[instructionCount++].mI32 = EA::StdC::AtoI32(pCommand[2]);
			}
			else if(EA::StdC::Stricmp(pCommand[0], "SetGlyphVSpace") == 0)
			{
				if(nCommandCount < 3)
					nErrorLine = nCurrentLine;
				pInstructionList[instructionCount++].mU32 = kEISetGlyphVSpace;
				pInstructionList[instructionCount++].mI32 = EA::StdC::AtoI32(pCommand[1]);
				pInstructionList[instructionCount++].mI32 = EA::StdC::AtoI32(pCommand[2]);
			}
			else if(EA::StdC::Stricmp(pCommand[0], "SetGlyphSmooth") == 0)
			{
				if(nCommandCount < 2)
					nErrorLine = nCurrentLine;
				pInstructionList[instructionCount++].mU32  = kEISetGlyphSmooth;
				pInstructionList[instructionCount++].mBool = EA::StdC::AtoU32(pCommand[1]) ? 1 : 0;
			}
			else if(EA::StdC::Stricmp(pCommand[0], "SetGlyphBrush") == 0)
			{
				if(nCommandCount < 5)
					nErrorLine = nCurrentLine;
				pInstructionList[instructionCount++].mU32 = kEISetGlyphBrush;
				pInstructionList[instructionCount++].mU32 = EA::StdC::AtoU32(pCommand[1]);
				pInstructionList[instructionCount++].mU32 = EA::StdC::AtoU32(pCommand[2]);
				pInstructionList[instructionCount++].mF32 = (float)EA::StdC::Atof(pCommand[3]);
				pInstructionList[instructionCount++].mF32 = (float)EA::StdC::Atof(pCommand[4]);
			}
			else if(EA::StdC::Stricmp(pCommand[0], "SetTargetImage") == 0)
			{
				if(nCommandCount < 2)
					nErrorLine = nCurrentLine;
				pInstructionList[instructionCount++].mU32 = kEISetTargetImage;
				pInstructionList[instructionCount++].mU32 = EA::StdC::AtoU32(pCommand[1]);
			}
			else if(EA::StdC::Stricmp(pCommand[0], "SetTargetMask") == 0)
			{
				if(nCommandCount < 2)
					nErrorLine = nCurrentLine;
				pInstructionList[instructionCount++].mU32 = kEISetTargetMask;
				pInstructionList[instructionCount++].mU32 = EA::StdC::AtoU32(pCommand[1]);
			}
			else if(EA::StdC::Stricmp(pCommand[0], "DrawGlyphSmearOutline") == 0)
			{
				if(nCommandCount < 1)
					nErrorLine = nCurrentLine;
				pInstructionList[instructionCount++].mU32 = kEIDrawGlyphSmearOutline;
			}
			else if(EA::StdC::Stricmp(pCommand[0], "DrawGlyphBrushOutline") == 0)
			{
				if(nCommandCount < 1)
					nErrorLine = nCurrentLine;
				pInstructionList[instructionCount++].mU32 = kEIDrawGlyphBrushOutline;
			}
			else if(EA::StdC::Stricmp(pCommand[0], "DrawGlyph") == 0)
			{
				if(nCommandCount < 1)
					nErrorLine = nCurrentLine;
				pInstructionList[instructionCount++].mU32 = kEIDrawGlyph;
			}
			else if(EA::StdC::Stricmp(pCommand[0], "Clear") == 0)
			{
				if(nCommandCount < 1)
					nErrorLine = nCurrentLine;
				pInstructionList[instructionCount++].mU32 = kEIClear;
			}
			else if(EA::StdC::Stricmp(pCommand[0], "ApplyCurve") == 0)
			{
				if(nCommandCount < 3)
					nErrorLine = nCurrentLine;
				pInstructionList[instructionCount++].mU32 = kEIApplyCurve;
				pInstructionList[instructionCount++].mU32 = EA::StdC::AtoU32(pCommand[1]);
				pInstructionList[instructionCount++].mF32 = (float)EA::StdC::Atof(pCommand[2]);
			}
			else if(EA::StdC::Stricmp(pCommand[0], "ApplyBoxBlur") == 0)
			{
				if(nCommandCount < 4)
					nErrorLine = nCurrentLine;
				pInstructionList[instructionCount++].mU32 = kEIApplyBoxBlur;
				pInstructionList[instructionCount++].mF32 = (float)EA::StdC::Atof(pCommand[1]);
				pInstructionList[instructionCount++].mF32 = (float)EA::StdC::Atof(pCommand[2]);
				pInstructionList[instructionCount++].mU32 = EA::StdC::AtoU32(pCommand[3]);
			}
			else if(EA::StdC::Stricmp(pCommand[0], "Merge") == 0)
			{
				if(nCommandCount < 1)
					nErrorLine = nCurrentLine;
				pInstructionList[instructionCount++].mU32 = kEIMerge;
			}
			else if(EA::StdC::Stricmp(pCommand[0], "CallUser") == 0)
			{
				if(nCommandCount < 2)
					nErrorLine = nCurrentLine;
				pInstructionList[instructionCount++].mU32 = kEICallUser;
				pInstructionList[instructionCount++].mU32 = EA::StdC::StrtoU32(pCommand[1], NULL, 0);
			}
			else
			{
				if(EA::StdC::Strstr(pCommand[0], "//") != pCommand[0]) // If the line doesn't begin with a C++-like comment...
					nErrorLine = nCurrentLine;
				// Else we have a line that begins with //, which is OK and ignored.
			}
		} // Else we have an empty line, which is ignored.

		nCurrentLine++;
	}while((pLineNext != pInstructionStringEnd) && (nErrorLine == -1));

	if(nErrorLine != -1)
		instructionCount = 0;
	if(pErrorLine)
		*pErrorLine = nErrorLine;

	return instructionCount;
}


bool BmpFont::RenderGlyphBitmap(const GlyphBitmap** pGlyphBitmap, GlyphId glyphId, uint32_t /*renderFlags*/, float /*fXFraction*/, float /*fYFraction*/)
{
	#if EATEXT_THREAD_SAFETY_ENABLED
		EA::Thread::AutoFutex autoMutex(mMutex);
	#endif

	// Get the texture file from TextureInfo
	BmpGlyphMetricsMap::const_iterator it = mBmpGlyphMetricsMap.find(glyphId);

	if(it != mBmpGlyphMetricsMap.end()) // If we have this glyph...
	{
		const BmpGlyphMetrics& bmpGlyphMetrics = (*it).second;
		const BmpTextureInfo*  pBmpTextureInfo = mTextureInfoArray[(unsigned)bmpGlyphMetrics.mnTextureIndex];

		EA_ASSERT(!pBmpTextureInfo->mPixelData.empty() && 
				  (bmpGlyphMetrics.mnPositionX < pBmpTextureInfo->mnSize) &&  
				  (bmpGlyphMetrics.mnPositionY < pBmpTextureInfo->mnSize));

		// Copy the GlyphMetrics to the structure that will be returned to the caller.
		GetGlyphMetrics(glyphId, mGlyphBitmap.mGlyphMetrics);

		mGlyphBitmap.mnWidth       = (uint32_t)mGlyphBitmap.mGlyphMetrics.mfSizeX;
		mGlyphBitmap.mnHeight      = (uint32_t)mGlyphBitmap.mGlyphMetrics.mfSizeY;
		mGlyphBitmap.mnStride      = pBmpTextureInfo->mnSize * sizeof(uint32_t);
		mGlyphBitmap.mBitmapFormat = (EA::Text::Font::BitmapFormat)pBmpTextureInfo->mFormat;
		mGlyphBitmap.mpData        = (uint32_t*)pBmpTextureInfo->mPixelData.data() + ((bmpGlyphMetrics.mnPositionY - (int)mGlyphBitmap.mGlyphMetrics.mfHBearingY) * pBmpTextureInfo->mnSize) + (bmpGlyphMetrics.mnPositionX + (int)mGlyphBitmap.mGlyphMetrics.mfHBearingX);

		*pGlyphBitmap = &mGlyphBitmap;

		return true;
	}

	return false;
}


bool BmpFont::GetGlyphTextureInfo(GlyphId glyphId, GlyphTextureInfo& glyphTextureInfo) const
{
	#if EATEXT_THREAD_SAFETY_ENABLED
		EA::Thread::AutoFutex autoMutex(mMutex);
	#endif

	BmpGlyphMetricsMap::const_iterator it = mBmpGlyphMetricsMap.find(glyphId);

	if(it != mBmpGlyphMetricsMap.end()) // If we have this glyph...
	{
		const BmpGlyphMetrics& bmpGlyphMetrics = (*it).second;
		BmpTextureInfo* const pBmpTextureInfo = mTextureInfoArray[(eastl_size_t)bmpGlyphMetrics.mnTextureIndex];

		EA_ASSERT(pBmpTextureInfo->mTexture && 
				  (bmpGlyphMetrics.mnPositionX < pBmpTextureInfo->mnSize) &&  
				  (bmpGlyphMetrics.mnPositionY < pBmpTextureInfo->mnSize));

		const float xSize = 1.0f / (float)pBmpTextureInfo->mnSize;
		const float ySize = xSize; // Assumes square texture  

		// To consider: these could be precalculated and stored in the BmpGlyphMetrics.
		glyphTextureInfo.mpTextureInfo = pBmpTextureInfo;                                                            // The texture this glyph belongs to.
		glyphTextureInfo.mX1           = (bmpGlyphMetrics.mnPositionX + (int)bmpGlyphMetrics.mfHBearingX) * xSize;   // Position of glyph on texture. These are UV positions and so are between 0 and 1.
		glyphTextureInfo.mY1           = (bmpGlyphMetrics.mnPositionY - (int)bmpGlyphMetrics.mfHBearingY) * ySize;   // Position of glyph on texture.
		glyphTextureInfo.mX2           = glyphTextureInfo.mX1 + (bmpGlyphMetrics.mfSizeX) * xSize;                   // Position of glyph on texture.
		glyphTextureInfo.mY2           = glyphTextureInfo.mY1 + (bmpGlyphMetrics.mfSizeY) * ySize;                   // Position of glyph on texture.

		return true;
	}

	return false;
}


bool BmpFont::GetGlyphMetrics(GlyphId glyphId, GlyphMetrics& glyphMetrics)
{
	// Disabled because this class' data is considered const at runtime:
	//#if EATEXT_THREAD_SAFETY_ENABLED
	//    EA::Thread::AutoFutex autoMutex(mMutex);
	//#endif

	const BmpGlyphMetricsMap::const_iterator it = mBmpGlyphMetricsMap.find(glyphId);

	if(it != mBmpGlyphMetricsMap.end()) // If found...
	{
		const BmpGlyphMetrics& glyphMetricsTemp = (*it).second;
		glyphMetrics = glyphMetricsTemp;

		return true;
	}

	return false;
}


	void StyleManager::RemoveStyle(uint32_t nStyleId)
	{
		#if EATEXT_THREAD_SAFETY_ENABLED
			EA::Thread::AutoFutex autoMutex(mMutex);
		#endif

		if(nStyleId == kStyleIdAll)
		{
			// To consider: We may want to kill this kStyleIdAll functionality, 
			// as it doesn't go well with our reference counting mechanism.
			for(StyleMap::iterator it(mStyleMap.begin()); it != mStyleMap.end(); ++it)
			{
				TextStyleEx* const pTS = (*it).second;

				if(--pTS->mnRefCount == 0)
					CORE_DELETE(mpCoreAllocator, pTS);
			}

			mStyleMap.clear(true);
		}
		else
		{
			const StyleMap::iterator it = mStyleMap.find(nStyleId);

			if(it != mStyleMap.end()) // If found...
			{
				TextStyleEx* const pTS = (*it).second;

				if(--pTS->mnRefCount == 0)
					CORE_DELETE(mpCoreAllocator, pTS);

				mStyleMap.erase(it);
			}
		}
	}


	uint32_t StyleManager::GetUniqueStyleId()
	{
		// This is an imperfect system for preventing conflicts, 
		// as it can prevent current conflicts but not future conflicts.
		while(mStyleMap.find(mnNextStyleId) != mStyleMap.end())
			++mnNextStyleId;
		return mnNextStyleId++;
	}


	bool FontServer::AddSubstitution(const Char* pFamily, const Char* pFamilySubstitution)
	{
		#if EATEXT_THREAD_SAFETY_ENABLED
			EA::Thread::AutoFutex autoMutex(mMutex);
		#endif

		FontServerString sFamilyLowerCase(pFamily, mFamilySubstitutionMap.get_overflow_allocator());
		sFamilyLowerCase.make_lower();

		EA_ASSERT(sFamilyLowerCase.length() <= kMaxFamilyNameSize);
		if(sFamilyLowerCase.length() <= kMaxFamilyNameSize)
		{
			FontServerString sSubstitutionLowerCase(pFamilySubstitution, mFamilySubstitutionMap.get_overflow_allocator());
			sSubstitutionLowerCase.make_lower();

			EA_ASSERT(sSubstitutionLowerCase.length() <= kMaxFamilyNameSize);
			if(sSubstitutionLowerCase.length() <= kMaxFamilyNameSize)
			{
				const FamilySubstitutionMap::const_iterator it = mFamilySubstitutionMap.find(sFamilyLowerCase);

				if(it == mFamilySubstitutionMap.end())
				{
					const FamilySubstitutionMap::value_type entry(sFamilyLowerCase, sSubstitutionLowerCase);
					mFamilySubstitutionMap.insert(entry);
				}
			}
		}

		return false;
	}


bool PolygonFont::GetGlyphMetrics(GlyphId glyphId, GlyphMetrics& glyphMetrics)
{
	// Disabled because this class' data is considered const at runtime:
	//#if EATEXT_THREAD_SAFETY_ENABLED
	//    EA::Thread::AutoFutex autoMutex(mMutex);
	//#endif

	const GlyphMetricsMap::const_iterator it = mGlyphMetricsMap.find(glyphId);

	if(it != mGlyphMetricsMap.end()) // If found...
	{
		const GlyphMetrics& glyphMetricsTemp = (*it).second;
		glyphMetrics = glyphMetricsTemp;

		return true;
	}

	return false;
}


void PolygonFont::SetUserGlyphInfo(GlyphId glyphId, void* pUserInfo)
{
	#if EATEXT_THREAD_SAFETY_ENABLED
		EA::Thread::AutoFutex autoMutex(mMutex);
	#endif

	PolygonGlyphMap::iterator it = mPolygonGlyphMap.find(glyphId);

	if(it != mPolygonGlyphMap.end()) // If we have this glyph...
	{
		PolygonGlyphPtr& polygonGlyphPtr = (*it).second;
		polygonGlyphPtr.mpUserGlyph = pUserInfo;
	}
}


void GlyphCache::ClearTextureImage(void* pDest, uint32_t nDestSize, uint32_t nDestStride, uint32_t nDestFormat)
{
	#if EATEXT_THREAD_SAFETY_ENABLED
		EA::Thread::AutoFutex autoMutex(mMutex);
	#endif

	TextureIterator dstRow(pDest, nDestStride);

	if(nDestFormat == kTextureFormatDXT3)
	{
		const int tileW = ((nDestSize + 3) / 4);
		const int tileH = ((nDestSize + 3) / 4);

		for(int y = 0; y < tileH; ++y)
		{
			uint32_t* pDestRow = (uint32_t*)dstRow++;

			// DXT1: http://msdn.microsoft.com/archive/default.asp?url=/archive/en-us/directx9_c_Feb_2006/Opaque_and_1_Bit_Alpha_Textures.asp
			// DXT3 (based on DXT1): http://msdn.microsoft.com/archive/default.asp?url=/archive/en-us/directx9_c_Feb_2006/Textures_with_Alpha_Channels.asp
			// init DXT3 tile, 16 pixels/tile
			for(int x = 0; x < tileW; ++x)
			{
				// WriteTextureArea() fills dst[0] and dst[1] with explicit 4-bit alpha (per pixel)
				pDestRow[0] = 0x00000000;    // alpha block, row 0/1 masks
				pDestRow[1] = 0x00000000;    // alpha block, row 2/3 masks
				// Set both colors to white (no color interpolation)
				pDestRow[2] = 0xffffffff;    // color block, lo/hi colors
				// Set all 2-bit bitmasks to '00', which is hi color
				pDestRow[3] = 0x00000000;    // color block, selectors
				pDestRow += 4;
			}
		}
	}
	else if(nDestFormat == kTextureFormat8Bpp)
	{
		for(uint32_t y = 0; y < nDestSize; ++y)
		{
			uint8_t* const pDestRow = (uint8_t*)dstRow++;
			memset(pDestRow, 0, nDestSize * sizeof(uint8_t));
		}
	}
	else if((nDestFormat == kTextureFormatARGB) || (nDestFormat == kTextureFormatRGBA) || (nDestFormat == kTextureFormatABGR))
	{
		for(uint32_t y = 0; y < nDestSize; ++y)
		{
			uint32_t* const pDestRow = (uint32_t*)dstRow++;
			memset(pDestRow, 0, nDestSize * sizeof(uint32_t));
		}
	}
	else
	{
		// We can implement this when we need it fairly easily.
		EA_FAIL_MESSAGE("GlyphCache::ClearTextureImage: Unsupported destination texture format.");
	}
}


bool GlyphCache::GetGlyphTextureInfo(Font* pFont, GlyphId glyphId, float fScaleX, float fScaleY, GlyphTextureInfo& glyphTextureInfo) const
{
	#if EATEXT_THREAD_SAFETY_ENABLED
		EA::Thread::AutoFutex autoMutex(mMutex);
	#endif

	const GlyphTextureMap::const_iterator it = mGlyphTextureMap.find(GlyphInfo(pFont, glyphId, fScaleX, fScaleY));

	if(it != mGlyphTextureMap.end())
	{
		const GlyphTextureInfo& gti = (*it).second;
		glyphTextureInfo = gti;
		return true;
	}

	return false;
}

} // namespace Text
} // namespace EA
