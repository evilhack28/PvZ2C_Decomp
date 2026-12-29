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

static void SetupStemWeights( FFT1HintClass *t, F16Dot16 scale, int32 *snapVals,
						int32 numSnapVals, int32 StdW ,stemSnap_t *pSnapZones,
						int32 *numSnapZones);
void SetupInput( FFT1HintClass *t );

void SetupGlobalHints( FFT1HintClass *t, int32 numBlues, int32 BlueFuzz, F16Dot16 BlueScale, int32 BlueShift, int32 *BlueArray,
						int32 StdVW, int32 StdHW, int32 *StemVArray, int32 *StemHArray,
						int32 numVArray, int32 numHArray)
{
	int i;
	int nBlueValues, nBlueZones;
	int ii, jj;
	int16 refOrus, minOrus, maxOrus;
	blueZone_t temp;
	int	 j, swap;

	/* Deal with Blue Zone Infomation */
	nBlueValues = t->numBlueValues = numBlues;
	t->BlueFuzz = BlueFuzz;
	t->BlueScale = BlueScale;
	t->BlueShift = BlueShift;

	t->BlueShiftPix = util_FixMul( t->BlueShift, t->yScale );

	for (i=0; i < numBlues; i++)
	{
	  t->bluevalues[i] = BlueArray[i];
	}

	nBlueZones = (nBlueValues >> 1);

	for (ii=0, jj=0; ii < nBlueValues; ii +=2, jj += 1)
	{
		refOrus = (int16)((ii == 0) ?
			0:
			t->bluevalues[ii]);

		t->pBlueZones[jj].refPix = util_FixMul( refOrus, t->yScale );
		minOrus = (int16)(t->bluevalues[ii] - t->BlueFuzz);

		t->pBlueZones[jj].minPix = util_FixMul( minOrus, t->yScale );
		maxOrus = (int16)(t->bluevalues[ii + 1] + t->BlueFuzz);

		t->pBlueZones[jj].maxPix = util_FixMul( maxOrus, t->yScale ); 
	}

	for ( swap = true; swap; )
	{	/* Bubble-Sort it */
		swap = false;
		for ( j = (nBlueZones - 2); j >= 0; j--) 
		{
			if ( (long)(t->pBlueZones[j].minPix) > 
				 (long)(t->pBlueZones[j+1].minPix) )
			{
				swap = true;
				temp = t->pBlueZones[j];
				t->pBlueZones[j] = t->pBlueZones[j+1];
				t->pBlueZones[j+1]  = temp;

			}
		}
	}
	
	if (t->num_tcb > 0)
	{
	/* Extend the zones to catch edges within 0.25 pixels of ref position */
	if (nBlueZones > 0)
	{
		F26Dot6 thresh, minPix, maxPix, limitPix;

		thresh = 0x10;

		minPix = t->pBlueZones[0].refPix - thresh;

		if (t->pBlueZones[0].minPix > minPix)
			t->pBlueZones[0].minPix = minPix;


		for (jj = 1; jj < nBlueZones; jj++)
		{
			limitPix = (t->pBlueZones[jj - 1].maxPix + t->pBlueZones[jj].minPix ) >> 1;
			maxPix = t->pBlueZones[jj - 1].refPix + thresh;
			if (maxPix > limitPix)
				maxPix = limitPix;

			if (t->pBlueZones[jj - 1].maxPix < maxPix)
				t->pBlueZones[jj - 1].maxPix = maxPix;

			minPix = t->pBlueZones[jj].refPix - thresh;
			if (minPix < limitPix)
				minPix = limitPix;

			if (t->pBlueZones[jj].minPix > minPix)
				t->pBlueZones[jj].minPix = minPix;
		}

		maxPix = t->pBlueZones[nBlueZones - 1].refPix + thresh;
		if (t->pBlueZones[nBlueZones - 1].maxPix < maxPix)
			t->pBlueZones[nBlueZones - 1].maxPix  = maxPix;
	}
	}

	for ( swap = true; swap; )
	{	/* Bubble-Sort it */
		swap = false;
		for ( j = (nBlueZones - 2); j >= 0; j--) 
		{
			if ( (long)(t->pBlueZones[j].minPix) > 
				 (long)(t->pBlueZones[j+1].minPix) )
			{
				swap = true;
				temp = t->pBlueZones[j];
				t->pBlueZones[j] = t->pBlueZones[j+1];
				t->pBlueZones[j+1]  = temp;

			}
		}
	}






	if (t->num_tcb > 0)
		t->suppressOvershoots = (t->yPixelsPerEm < t->BlueScale );
	else
		t->suppressOvershoots = (t->yPixelsPerEm < util_FixMul(t->BlueScale,t->upem) );



	/* Deal with Stem information */


	if (numVArray > 0)
	{
		for (i = 0; i < numVArray; i++)
		{
			t->snapVWVals[i] = StemVArray[i];
		}
		t->numSnapV = numVArray;
	}
	else
		t->numSnapV = 0;

	if (numHArray > 0)
	{
		for (i = 0; i < numHArray; i++)
		{
			t->snapHWVals[i] = StemHArray[i];
		}
		t->numSnapH = numHArray;
	}
	else
		t->numSnapH = 0;

	t->StdHW = StdHW;
	t->StdVW = StdVW;
	

	SetupStemWeights(t, t->xScale , t->snapVWVals , t->numSnapV,
						 t->StdVW  , t->pSnapV, &(t->numSnapVZones));

	SetupStemWeights( t, t->yScale , t->snapHWVals, t->numSnapH,
						t->StdHW  ,t->pSnapH, &(t->numSnapHZones));

	SetupInput( t );
}

static void SetupStemWeights( FFT1HintClass *t, F16Dot16 scale, int32 *snapVals,
						int32 numSnapVals, int32 StdW ,stemSnap_t *pSnapZones,
						int32 *numSnapZones)
{

	F26Dot6 thresh, thresh1, thresh2;
	int ii, jj; 
	F26Dot6 refPix, refPixRnd, minPix, maxPix;

	
	/* Setup initial stem snap table */
	thresh = 0x10;

	for (ii=0; ii < numSnapVals; ii++)
	{
	  refPix = util_FixMul( snapVals[ii], scale );
	  minPix = (refPix - thresh);
	  maxPix = (refPix + thresh);

	  /* Ensure that there is no overlap between zones */
	  if ((ii > 0) && (pSnapZones[ii - 1].maxPix > minPix))
	  {
		if (pSnapZones[ii - 1].maxPix > refPix)
			pSnapZones[ii - 1].maxPix = refPix;
		if (minPix < pSnapZones[ii - 1].refPix)
			minPix = pSnapZones[ii - 1].refPix;

		minPix = pSnapZones[ii - 1].maxPix = 
		((pSnapZones[ii - 1].maxPix + minPix)) >> 1;
	  }

	/* Update the stem snap table */
	pSnapZones[ii].maxPix = maxPix;
	pSnapZones[ii].minPix = minPix;
	pSnapZones[ii].refPix = refPix;

	}


	/* Exit if no stem Snap zone */
	if (StdW <= 0)
	{
		*numSnapZones = numSnapVals;
		return;
	}

	/* Compute the main stem snap zones */

	refPix = util_FixMul( StdW, scale);
		
	refPixRnd = (refPix < t->onepix) ?	
				t->onepix :
				(refPix + t->pixrnd) & t->pixfix;

	thresh1 = refPix - 0x17 - 0x00;		
	thresh2 = refPixRnd - 0x2E - 0x00;

	minPix = (thresh1 > thresh2) ? thresh1 : thresh2;

	if (minPix > refPix)
		minPix = refPix;


	thresh1 = refPix + 0x26 + 0x20;		
	thresh2 = refPixRnd + 0x38 + 0x20;

	maxPix = (thresh1 < thresh2) ? thresh1 : thresh2;

	if (maxPix < refPix)
		maxPix = refPix;


	/* Remove the captured stem snap zones from table */
	jj = 0;
	for (ii=0; ii < numSnapVals; ii++)
	{
		if ((pSnapZones[ii].refPix >= minPix) &&
				(pSnapZones[ii].refPix <= maxPix))
		{
			/* Ensure main zone includes the captured zones */
			if (pSnapZones[ii].minPix < minPix)
					minPix = pSnapZones[ii].minPix;
			if (pSnapZones[ii].maxPix > maxPix)
					maxPix = pSnapZones[ii].maxPix;
		}
		else
			pSnapZones[jj++] = pSnapZones[ii];
	}
	numSnapVals = (int32)jj;
		
	/* Make room for main Stem Snap Zone */
	for (
		ii = (numSnapVals - 1); 
		(ii >= 0) && (pSnapZones[ii].refPix > refPix); 
		ii --)
		{
		 pSnapZones[ii + 1] = pSnapZones[ii];
		}

	/* Ensure that the main stem snap zone does not overlap the uncaptured zones */
	if ((ii >= 0) && (minPix < pSnapZones[ii].maxPix))
			minPix = pSnapZones[ii].maxPix;
	ii++;
	if ((ii < numSnapVals) && (maxPix > pSnapZones[ii].minPix))
			maxPix = pSnapZones[ii].maxPix;

	/* Insert the main stem snap zones */
	pSnapZones[ii].minPix = minPix;
	pSnapZones[ii].maxPix = maxPix;
	pSnapZones[ii].refPix = refPix;

	*numSnapZones = (int32)(numSnapVals + 1);

}

#endif /* ENABLE_NATIVE_T1_HINTS */
