//
//  NativeDisplay.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-28.
//

#include "SexyAppFramework/Common.h"

#include "SexyAppFramework/NativeDisplay.h"

using namespace Sexy;

/////////////// Lifecycle ///////////////

NativeDisplay::NativeDisplay()
{
	mRGBBits = 0;

	mRedMask = 0;
	mGreenMask = 0;
	mBlueMask = 0;

	mRedBits = 0;
	mGreenBits = 0;
	mBlueBits = 0;

	mRedShift = 0;
	mGreenShift = 0;
	mBlueShift = 0;

	mRedAddTable = 0;
	mGreenAddTable = 0;
	mBlueAddTable = 0;
}
