//
//  FontFusionMemObject.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-08.
//

#include "ff_user.h"

/////////////// Allocator callbacks ///////////////

namespace FontFusion
{
	FONTFUSION_ALLOC_CALLBACK gAllocCallback;
	FONTFUSION_FREE_CALLBACK gFreeCallback;
	FONTFUSION_REALLOC_CALLBACK gReallocCallback;
}

static void FFCheck(bool i_condition)
{
	if (!i_condition)
		*(int*)0 = 0;
}

void* ff_malloc(size_t size)
{
	FFCheck(FontFusion::gAllocCallback != NULL);
	return FontFusion::gAllocCallback(size);
}

void ff_free(void* ptr)
{
	FFCheck(FontFusion::gFreeCallback != NULL);
	FontFusion::gFreeCallback(ptr);
}

void* ff_realloc(void* ptr, int size)
{
	FFCheck(FontFusion::gReallocCallback != NULL);
	return FontFusion::gReallocCallback(ptr, size);
}

void FontFusionMemObject::SetAllocatorCallbacks(FONTFUSION_ALLOC_CALLBACK allocCallback, FONTFUSION_FREE_CALLBACK freeCallback, FONTFUSION_REALLOC_CALLBACK reallocCallback)
{
	FontFusion::gAllocCallback = allocCallback;
	FontFusion::gFreeCallback = freeCallback;
	FontFusion::gReallocCallback = reallocCallback;
}
