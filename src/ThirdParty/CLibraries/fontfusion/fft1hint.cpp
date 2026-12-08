/*
 * FFT1HINT.C
 * Font Fusion Copyright (c) 1989-2000 all rights reserved by Bitstream Inc.
 * http://www.bitstream.com/
 * http://www.typesolutions.com/
 * Author: Mike Dewsnap
 *
 * This software is the property of Bitstream Inc. and it is furnished
 * under a license and may be used and copied only in accordance with the
 * terms of such license and with the inclusion of the above copyright notice.
 * This software or any other copies thereof may not be provided or otherwise
 * made available to any other person or entity except as allowed under license.
 * No title to and no ownership of the software or intellectual property
 * contained herein is hereby transferred. This information in this software
 * is subject to change without notice
 */

#include "syshead.h"
#include "config.h"

#ifdef ENABLE_NATIVE_T1_HINTS

#include "dtypes.h"
#include "tsimem.h"
#include "util.h"


#include "t2kstrm.h"
#include "truetype.h"
#include "fft1hint.h"
#include "util.h"



FFT1HintClass *New_FFT1HintClass( tsiMemObject *mem, int16 units_per_em )
{
	FFT1HintClass *t = (FFT1HintClass *) tsi_AllocMem( mem, sizeof( FFT1HintClass ) );
	int i;
	
	
	t->mem			= mem;					/* Memory for the class */
	t->upem			= units_per_em;			/* UPEM					*/
	t->xPixelsPerEm = -1;					
	t->yPixelsPerEm	= -1;			
	t->xScale = -1;							/* X Scale factor		   */
	t->yScale = -1;							/* Y Scale factor		   */
	t->numBlueValues = -1;					/* Number of Blue Values */
	t->BlueFuzz = -1;					
	t->BlueShift = -1;
	t->BlueShiftPix = 0;
	t->StdHW = -1;							/* Main Horizontal stem weight	*/
	t->StdVW = -1;							/* Main Vertical stem weight    */
	t->numSnapV = 0;						/* Number of original snap values as retrieved from font */
	t->numSnapH = 0;						/* Number of original snap values as retrieved from font */
	t->numSnapVZones = 0;					/* Number of snap values after including the main stem */
	t->numSnapHZones = 0;					/* Number of snap values after including the main stem */

	t->numHintSets = 0;						/* Number of different groups of hints -- for hint substitusion */
	t->onepix = 1 << 6;						/* 1 pixel in 26.6 notation */
	t->pixrnd = 1 << 5;						/* Half a pixel in 26.6 notation */
	t->pixfix = 0xFFFFFFC0;					/* Mask only whole pixel value in 26.6 notation */
	t->xpos = 0;							/* Positioning for compound characters -- currently not used */
	t->ypos = 0;
	t->num_tcb = 0;
	t->suppressOvershoots = 1;				/* Flag for suppression of Overshoots */

	t->numextraXStroke = 0;
	t->numextraYStroke = 0;
	t->numextraXEdge = 0;
	t->numextraYEdge = 0;	

	t->xgcount_ptr = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
	t->xgcount_ml = WIDTH_CHUNK;
	t->num_xgcount = 0;
	memset((void *)t->xgcount_ptr, 0, WIDTH_CHUNK * sizeof(int16));

	t->ygcount_ptr = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
	t->ygcount_ml = WIDTH_CHUNK;
	t->num_ygcount = 0;
	memset((void *)t->ygcount_ptr, 0, WIDTH_CHUNK * sizeof(int16));

	t->xOrus_ptr = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
	t->xOrus_num_ml = WIDTH_CHUNK;
	t->numxOrus = 0;

	t->yOrus_ptr = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
	t->yOrus_num_ml = WIDTH_CHUNK;
	t->numyOrus = 0;

	t->xbgcount_ptr = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
	t->xbgcount_ml = WIDTH_CHUNK;
	t->numxbgcount = 0;
	memset((void *)t->xbgcount_ptr, 0, WIDTH_CHUNK * sizeof(int16));


	t->ybgcount_ptr = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
	t->ybgcount_ml = WIDTH_CHUNK;
	t->numybgcount = 0;
	memset((void *)t->ybgcount_ptr, 0, WIDTH_CHUNK * sizeof(int16));




	t->extraXStrokeOrus_ptr = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
	t->extraXStrokeOrus_ml = WIDTH_CHUNK;
	t->numextraXStroke = 0;

	t->extraYStrokeOrus_ptr = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
	t->extraYStrokeOrus_ml = WIDTH_CHUNK;
	t->numextraYStroke = 0;


	t->extraXStrokeGlyphCount_ptr = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
	t->extraXStrokeGlyphCount_ml = WIDTH_CHUNK;
	t->numextraXStrokeGlyphCount = 0;


	t->extraYStrokeGlyphCount_ptr = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
	t->extraYStrokeGlyphCount_ml = WIDTH_CHUNK;
	t->numextraYStrokeGlyphCount = 0;


	t->extraEdgeX_ml = WIDTH_CHUNK;
	t->extraEdgeY_ml = WIDTH_CHUNK;
	t->extraXEdgeThresh_ptr = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
	t->extraYEdgeThresh_ptr = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
	t->extraXEdgeDelta_ptr  = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
	t->extraYEdgeDelta_ptr = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
	t->extraXEdgeIndex_ptr = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
	t->extraYEdgeIndex_ptr = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
	t->extraXEdgeGlyphCount_ptr = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );
	t->extraYEdgeGlyphCount_ptr = (int16 *)tsi_AllocMem( t->mem, WIDTH_CHUNK * sizeof( int16 ) );

	for ( i = 0; i < 5; i++ ) {
		t->pool[i] = (FFT1HintMempool_t *)tsi_AllocMem( t->mem, sizeof( FFT1HintMempool_t ) );
		t->pool[i]->currentPtr = 0;
		t->pool[i]->prevPtr = 0;
		t->pool[i]->totalBytes = 0;
		t->pool[i]->mem = t->mem;
	}



	return t; /******/
}

void SetScale_FFT1HintClass( FFT1HintClass *t, int32 xPixelsPerEm, int32 yPixelsPerEm )
{
	int32 nScale;
	int32 dScale;


	if ( t != NULL  && (t->xPixelsPerEm != xPixelsPerEm || t->yPixelsPerEm != yPixelsPerEm) )
	{
		t->xPixelsPerEm = xPixelsPerEm;
		t->yPixelsPerEm = yPixelsPerEm;
	
		nScale = xPixelsPerEm << 6;
		dScale = t->upem;
	
	
		t->xScale = util_FixDiv( nScale, dScale );
		nScale = yPixelsPerEm << 6;
		t->yScale = util_FixDiv( nScale, dScale );
	}

}

void FFT1HintClass_releaseMem(FFT1HintClass *t)
{

	t->numSnapV = 0;
	t->numSnapH = 0;
	t->numSnapVZones = 0;
	t->numSnapHZones = 0;
	t->numxOrus = 0;
	t->numyOrus = 0;

	t->numxbgcount = 0;
	t->numybgcount = 0;

	t->num_tcb = 0;
	t->numextraXStroke = 0;
	t->numextraYStroke = 0;
	t->numextraXEdge = 0;
	t->numextraYEdge = 0;


	memset((void *)t->ybgcount_ptr, 0, WIDTH_CHUNK * sizeof(int16));
	memset((void *)t->xbgcount_ptr, 0, WIDTH_CHUNK * sizeof(int16));
	memset((void *)t->ygcount_ptr, 0, WIDTH_CHUNK * sizeof(int16));
	memset((void *)t->xgcount_ptr, 0, WIDTH_CHUNK * sizeof(int16));

	t->numHintSets = 0;

}

void Delete_FFT1HintClass( FFT1HintClass *t )
{

	if ( t != NULL ) 
	{
		int i;

		tsi_DeAllocMem( t->mem, t->extraXStrokeOrus_ptr );
		tsi_DeAllocMem( t->mem, t->extraYStrokeOrus_ptr  );
		tsi_DeAllocMem( t->mem, t->extraXStrokeGlyphCount_ptr );
		tsi_DeAllocMem( t->mem, t->extraYStrokeGlyphCount_ptr );
	
		tsi_DeAllocMem( t->mem, t->extraXEdgeThresh_ptr );
		tsi_DeAllocMem( t->mem, t->extraYEdgeThresh_ptr  );
		tsi_DeAllocMem( t->mem, t->extraXEdgeDelta_ptr );
		tsi_DeAllocMem( t->mem, t->extraYEdgeDelta_ptr );
	
		tsi_DeAllocMem( t->mem, t->extraXEdgeIndex_ptr );
		tsi_DeAllocMem( t->mem, t->extraYEdgeIndex_ptr  );
		tsi_DeAllocMem( t->mem, t->extraXEdgeGlyphCount_ptr );
		tsi_DeAllocMem( t->mem, t->extraYEdgeGlyphCount_ptr);
	
	
		tsi_DeAllocMem( t->mem, t->xgcount_ptr );
		tsi_DeAllocMem( t->mem, t->ygcount_ptr );
		tsi_DeAllocMem( t->mem, t->xbgcount_ptr );
		tsi_DeAllocMem( t->mem, t->ybgcount_ptr );
		tsi_DeAllocMem( t->mem, t->xOrus_ptr);
		tsi_DeAllocMem( t->mem, t->yOrus_ptr);
	
		for ( i = 0; i < 5; i++ ) {
			tsi_DeAllocMem( t->mem, t->pool[i] );
		}
	
		tsi_DeAllocMem( t->mem, t );
	}
}

#endif /* ENABLE_NATIVE_T1_HINTS */
