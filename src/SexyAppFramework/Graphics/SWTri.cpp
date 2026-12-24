//
//  SWTri.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-07.
//

#include "SexyAppFramework/Common.h"
#include "SexyAppFramework/SWTri.h"
#include "SexyAppFramework/SexyAppBase.h"
#include "SexyAppFramework/IGraphicsDriver.h"
#include "SexyAppFramework/NativeDisplay.h"

using namespace Sexy;

/////////////// Texel helpers ///////////////

static int FixedFloor(int x)
{
	if (x>0)
		return x&0xFFFF0000;
	else
		return (x&0xFFFF0000)-0x10000;
}

/////////////// Software triangles ///////////////

// TRI0: pixel format, TRI1..TRI5: texture, texture alpha, vertex color, global color, linear blend, TRI6: additive

#define TRI0 0
#define TRI6 0
#include "SWTri_DrawTriangleInc1.inc"
#undef TRI0
#undef TRI6

#define TRI0 0
#define TRI6 1
#include "SWTri_DrawTriangleInc1.inc"
#undef TRI0
#undef TRI6

#define TRI0 1
#define TRI6 0
#include "SWTri_DrawTriangleInc1.inc"
#undef TRI0
#undef TRI6

#define TRI0 1
#define TRI6 1
#include "SWTri_DrawTriangleInc1.inc"
#undef TRI0
#undef TRI6

#define TRI0 2
#define TRI6 0
#include "SWTri_DrawTriangleInc1.inc"
#undef TRI0
#undef TRI6

#define TRI0 2
#define TRI6 1
#include "SWTri_DrawTriangleInc1.inc"
#undef TRI0
#undef TRI6

#define TRI0 3
#define TRI6 0
#include "SWTri_DrawTriangleInc1.inc"
#undef TRI0
#undef TRI6

#define TRI0 3
#define TRI6 1
#include "SWTri_DrawTriangleInc1.inc"
#undef TRI0
#undef TRI6
