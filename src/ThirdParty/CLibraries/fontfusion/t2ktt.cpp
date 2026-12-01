/*
 * T2KTT.c
 * Font Fusion Copyright (c) 1989-1999 all rights reserved by Bitstream Inc.
 * http://www.bitstream.com/
 * http://www.typesolutions.com/
 * Author: Sampo Kaasila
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
#include "dtypes.h"
#include "tsimem.h"
#ifdef ENABLE_NATIVE_TT_HINTS


#include "t2kstrm.h"
#include "truetype.h"
#include "t2ktt.h"
#include "util.h"



/*
 * The T2KTTClass constructor
 */


/*
 * Integer mul and then shift rounding
 */
FUNCTION LOCAL_PROTO F26Dot6 fnt_FastIRound(register fnt_GlobalGraphicStateType *globalGS, register F26Dot6 value)
{
	value *= globalGS->nScale;
	value += globalGS->dScaleDiv2;
	value >>= globalGS->dShift;
	return( value );
}

/*
 * Integer mul and then div rounding
 */
FUNCTION LOCAL_PROTO F26Dot6 fnt_IRound(register fnt_GlobalGraphicStateType *globalGS, register F26Dot6 value)
{
	SROUND( value, globalGS->nScale, globalGS->dScale, globalGS->dScaleDiv2 );
	return( value );
}


/*
 * FFFixed (16.16) Mul rounding
 */
FUNCTION LOCAL_PROTO F26Dot6 fnt_FixRound(fnt_GlobalGraphicStateType *globalGS, F26Dot6 value)
{
	return( util_FixMul( value, globalGS->fixedScale ) );
}

/*
 *
 */


void GridOutline_T2KTTClass( T2KTTClass *t, GlyphClass *glyph )
{
	if ( t != NULL  && glyph->hintFragment != NULL && glyph->hintLength > 0 ) {
		register int32 i,n;
		F26Dot6 *ptr32;
		register F16Dot16 multiplier;
		
		n 			= glyph->pointCount + SbPtCount;
		ptr32		= t->ptr32; /* tsi_AllocMem( t->mem, 2 * n * sizeof( F26Dot6 ) + n * sizeof( uint8 ) ); */
		
		t->elements[1].x			= glyph->x;
	  	t->elements[1].y			= glyph->y;
	    t->elements[1].ox			= ptr32; ptr32 += n;
	    t->elements[1].oy			= ptr32; ptr32 += n;
	    t->elements[1].oox			= glyph->oox;
	    t->elements[1].ooy			= glyph->ooy;
		t->elements[1].onCurve		= glyph->onCurve;
		t->elements[1].nc			= glyph->contourCount;
		t->elements[1].padWord		= 0;
		t->elements[1].sp			= glyph->sp;
		t->elements[1].ep			= glyph->ep;
		t->elements[1].f			= (uint8	*)ptr32;
		
		{
			register F26Dot6 *oz = t->elements[1].ox;
			register F26Dot6 *z  = glyph->x;
			register uint8 *f 	= t->elements[1].f;
			for ( i = 0; i < n; i++ ) {
				oz[i]	= z[i];
				f[i]	= 0;
			}
			oz = t->elements[1].oy; z  = glyph->y;
			for ( i = 0; i < n; i++ ) {
				oz[i]	= z[i];
			}
		
		}
		/* For now do this....., not necessarily the best for the int32 term... */
		if ( ( multiplier = t->globalGS.yStretch) != ONEFIX ) {
			register int16 *ptr16 = t->elements[1].ooy;
			for ( i = 0; i < n; i++ ) {
				ptr16[i] = (int16)util_FixMul( ptr16[i], multiplier );
			}
		}
		if ( (multiplier = t->globalGS.xStretch) != ONEFIX ) {
			register int16 *ptr16 = t->elements[1].oox;
			for ( i = 0; i < n; i++ ) {
				ptr16[i] = (int16)util_FixMul( ptr16[i], multiplier );
			}
		}
		/* round the Aw */
		{
			register F26Dot6 *x = glyph->x;
			int32 dx = x[glyph->pointCount + 1] - x[glyph->pointCount + 0];
			
			dx +=  32;
			dx &= ~63;
			
			x[glyph->pointCount + 0] += 32;
			x[glyph->pointCount + 0] &= ~63;
			x[glyph->pointCount + 1] = x[glyph->pointCount + 0] + dx;
		}
#if SbPtCount >= 4
		{
			register F26Dot6 *y = glyph->y;
			int32 dy = y[glyph->pointCount + 3] - y[glyph->pointCount + 2];
			
			dy +=  32;
			dy &= ~63;
			
			y[glyph->pointCount + 2] += 32;
			y[glyph->pointCount + 2] &= ~63;
			y[glyph->pointCount + 3] = y[glyph->pointCount + 2] + dy;
		}
#endif		
		
		{
			fnt_GlobalGraphicStateType *g = &(t->globalGS);

			i = PREPROGRAM; /* Ok since !=  FONTPROGRAM */
			g->pgmIndex = (uint8)i;
			g->localParBlock = g->defaultParBlock;
			g->init = false;
			fnt_Execute( t->elements, glyph->hintFragment, glyph->hintFragment + glyph->hintLength, g, NULL);
		}
		
		/* tsi_DeAllocMem( t->mem, t->elements[1].ox ); */
	}
}

/*
 * The T2KTTClass destructor
 */

#endif /* ENABLE_NATIVE_TT_HINTS */



/*********************** R E V I S I O N   H I S T O R Y **********************
 *  
 *     $Header: R:/src/FontFusion/Source/Core/rcs/t2ktt.c 1.7 2001/05/03 15:44:30 reggers Exp $
 *                                                                           *
 *     $Log: t2ktt.c $
 *     Revision 1.7  2001/05/03 15:44:30  reggers
 *     Cast to silence a warning.
 *     Revision 1.6  2001/05/02 17:20:34  reggers
 *     SEAT BELT mode added (Sampo)
 *     Revision 1.5  1999/12/09 21:18:16  reggers
 *     Sampo: multiple TrueType compatibility enhancements (scan convereter).
 *     Revision 1.4  1999/10/18 20:29:25  shawn
 *     Modified to correct a difference between debug and release
 *     versions.
 *     
 *     Revision 1.3  1999/09/30 15:12:28  jfatal
 *     Added correct Copyright notice.
 *     Revision 1.2  1999/05/17 15:58:36  reggers
 *     Inital Revision
 *                                                                           *
******************************************************************************/

