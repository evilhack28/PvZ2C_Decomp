/*
 * T2KSBIT.c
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
#include "t2kstrm.h"
#include "glyph.h"
#include "truetype.h"
#include "util.h"
#include "t2ksbit.h"
#include "t2k.h"


#ifdef ENABLE_SBIT

/*
 *
 */
void Delete_blocClass( blocClass *t )
{
	if ( t != NULL ) {
		tsi_DeAllocMem( t->mem, t->gInfo.baseAddr );
		tsi_DeAllocMem( t->mem, t->cacheTables );
		tsi_DeAllocMem( t->mem, t );
	}
}

/*
 * The ebscClass class contructor (EBSC table)
 */
ebscClass *New_ebscClass( tsiMemObject *mem, InputStream *in )
{
	register int i, j;
	ebscClass *t;
	
	t 				= (ebscClass *) tsi_AllocMem( mem, sizeof( ebscClass ) );
	t->mem			= mem;

	t->version		= ReadInt32(in);
	t->numSizes		= (uint32)ReadInt32(in);
		
	t->table		= (bitmapScaleEntry *) tsi_AllocMem( mem, t->numSizes * sizeof( bitmapScaleEntry ) );
	for ( i = 0; i < (int)t->numSizes; i++ ) {
		for ( j = 0; j < NUM_SBIT_METRICS_BYTES; j++ ) {
			t->table[i].hori[j] = ReadUnsignedByteMacro( in );
		}
		for ( j = 0; j < NUM_SBIT_METRICS_BYTES; j++ ) {
			t->table[i].vert[j] = ReadUnsignedByteMacro( in );
		}
		t->table[i].ppemX			= ReadUnsignedByteMacro( in );
		t->table[i].ppemY			= ReadUnsignedByteMacro( in );
		t->table[i].substitutePpemX	= ReadUnsignedByteMacro( in );
		t->table[i].substitutePpemY	= ReadUnsignedByteMacro( in );
	}
	return t; /*****/
}

/*
 * The ebscClass class destructor (EBSC table)
 */
void Delete_ebscClass( ebscClass *t )
{
	if ( t != NULL ) {
		tsi_DeAllocMem( t->mem, t->table );
		tsi_DeAllocMem( t->mem, t );
	}
}

/*
 * Finds a substitute size for ppemX and ppemY
 * This should only be used if there are no outlines in the font.
 */
static int FintBestSubstitute( blocClass * t, uint16 ppemX, uint16 ppemY )
{
	register int i, limit = (int)t->nTables;
	int errorX, errorY, error, bestI, smallestError;

	/* A simple heuristic :-) */
	bestI = -1;
	smallestError = 0x7fffffff;
	for ( i = 0; i < limit; i++ ) {
		errorX = t->table[i].ppemX; errorX -= ppemX;
		if ( errorX < 0 ) errorX *= -4;
		errorY = t->table[i].ppemY; errorY -= ppemY;
		if ( errorY < 0 ) errorY *= -4;
		error = errorX + errorY;
		if ( error < smallestError ) {
			smallestError  = error;
			bestI = i;
		}
	}
	return bestI; /*****/
}



/*
 * Returns NULL or a pointer to the bitmapSizeTable for this size.
 */
static bitmapSizeTable *FindBitmapSizeTable( blocClass *t, ebscClass *ebsc, uint16 ppemX, uint16 ppemY, sbitGlypInfoData *result )
{
	int i, limit = (int)t->nTables;
	bitmapSizeTable *bst = NULL;		/* Initialize */

	result->ppemX			= ppemX;
	result->ppemY			= ppemY;
	result->substitutePpemX	= ppemX;
	result->substitutePpemY = ppemY;
	/* Determine the strike */
	for (;;) {
		for ( i = 0; i < limit; i++ ) {
			if ( (uint16)t->table[i].ppemX == ppemX && (uint16)t->table[i].ppemY == ppemY ) {
				bst = &t->table[i];
				break;/*****/
			}
		}
		if ( bst == NULL ) {
			if ( ebsc != NULL ) {
				/* See if we can scale another embedded bitmap to this size instead. */
				for ( i = 0; i < (int)ebsc->numSizes; i++ ) {
					if ( ebsc->table[i].ppemX == ppemX && ebsc->table[i].ppemY == ppemY ) {
						ppemX	= result->substitutePpemX = ebsc->table[i].substitutePpemX;
						ppemY	= result->substitutePpemY = ebsc->table[i].substitutePpemY;
						ebsc	= NULL;	/* Set to NULL, since we are done with this table */
						break; /*****/
					}
				}
				/* If we found a hit in the ebsc table then try again. */
				if ( ebsc == NULL ) continue; /*****/
			}
			/* Only do this if there are no outlines in the font. */
			if ( t->fontIsSbitOnly ) {
				if ((i = FintBestSubstitute(t, ppemX, ppemY)) >= 0 ) {
					result->substitutePpemX = (uint16)t->table[i].ppemX;
					result->substitutePpemY = (uint16)t->table[i].ppemY;
					bst = &t->table[i];
				}
			}
		}
		break; /*****/
	}
	
	return bst; /*****/
}


/*
 * Rescales the value passed in to the new size.
 */
static int32 RescalePixelValue( int16 value, uint16 ppem, uint16 substitutePpem )
{
	if ( substitutePpem != ppem ) {
		int32 result = (value  * ppem + (substitutePpem>>1)) / substitutePpem;
		return result;	/*****/
	} else {
		return value;	/*****/
	}
}


static void ScaleYBits( uint8 *baseAddr1, uint8* baseAddr2, int32 height1, int32 height2, int32 rowBytes )
{
	register uint8 *row1 = baseAddr1;
	register uint8 *row2 = baseAddr2;
	register int32 i, pos1, pos2, totalDistance;
	/* We note that height2 * height1 == height * height2 == total distance */
	totalDistance = height2 * height1;
	/* We can think of pos1 and pos2 as positions in bitmap 1 and 2 */
	pos2 = height1>>1;	/* Start at a pixel center */
	/* pos1 = height2>>1; since we ensure pos1 >= pos2 below, this would result in a positional error between [0,height2] */
	pos1 = height2; /* To center the positional error for pos1 add 1/2 pixel bias so error is beween [-height2/2,height2/2] */
	/* We step exactly on pixel centers in the destination bitmap, so it's positional error is zero */
	if ( height2 > height1 ) {
		/* We will increase the number scanlines. */
		while ( pos2 < totalDistance ) {
			if ( pos1 < pos2 ) {
				pos1 += height2;
				row1 += rowBytes;
			}
			/* Copy row1 to row2 */
			for ( i = 0; i < rowBytes; i++ ) row2[i] = row1[i];
			pos2 += height1;			/* Go down one scanline/row, in the output bitmap (2) */
			row2 += rowBytes;
		}
	} else {
		/* We will decrease the number of scanlines. */
		while ( pos2 < totalDistance ) {
			while ( pos1 < pos2 ) {
				pos1 += height2;
				row1 += rowBytes;
			}
			/* Copy row1 to row2 */
			for ( i = 0; i < rowBytes; i++ ) row2[i] = row1[i];
			pos2 += height1;			/* Go down one scanline/row, in the output bitmap (2) */
			row2 += rowBytes;
		}
	}
}

static void ScaleXBits( uint8 *baseAddr1, uint8* baseAddr2, int32 height, int32 width1, int32 width2,
					int32 rowBytes1, int32 rowBytes2, uint8 greyScaleLevel )
{
	register uint8 *row1 = baseAddr1;
	register uint8 *row2 = baseAddr2;
	register int32 pos1, pos2;
	int32 x1, x2, y;
	/* We note that width2 * width1 == width * width2 == total distance */
	for ( y = 0; y < height; y++ ) {
		/* We can think of pos1 and pos2 as positions in bitmap 1 and 2 */
		pos2 = width1>>1;	/* Start at a pixel center */
		/* pos1 = width2>>1; since we ensure pos1 >= pos2 below, this would result in a positional error between [0,width2[ */
		pos1 = width2; /* To center the positional error for pos1 add 1/2 pixel bias so error is beween [-width2/2,width2/2[ */
		/* We step exactly on pixel centers in the destination bitmap, so it's positional error is zero */
		/* We will increase or decrease the number of pixels. */
		if ( greyScaleLevel > 0 ) {
			/* Gray scale */
			for ( x1 = x2 = 0; x2 < width2; ) {
				while ( pos1 < pos2 ) {
					x1++;
					pos1 += width2;
				}
				/* Copy pixel from x1 to x2 */
				row2[x2] = row1[x1];
				x2++;
				pos2 += width1;
			}
		} else {
			/* Monochrome */
			register uint8 outByte = 0;			/* Use a register to minimize memory reads and writes. */
			register uint8 inByte = row1[0];	/* Use a register to minimize memory reads. */
			for ( x1 = x2 = 0; x2 < width2; ) {
				while ( pos1 < pos2 ) {
					x1++;
					pos1 += width2;
					inByte = (uint8)(inByte + inByte); 			/* Shift left by one */
					if ( (x1 & 0x07) == 0 ) {
						inByte = row1[x1>>3];
					}
				}
				/* Copy pixel from x1 to x2 */
				if ( inByte & 0x80 ) {
					outByte |= (0x80 >> (x2&7));
				}
				if ( (x2 & 0x07) == 0x07 ) {
					row2[x2>>3] = outByte;		/* Write it out, since we now have 8 valid bits */
					outByte = 0;
				}
				x2++;
				pos2 += width1;
			}
			if ( (x2 & 0x07) != 0 ) {
				row2[(x2-1)>>3] = outByte;		/* Write it out if there are bits left. */
			}
		}
		row1 += rowBytes1;						/* Go to the next scanline. */
		row2 += rowBytes2;
	}
}

void ScaleBits( tsiMemObject *mem, sbitGlypInfoData *bits, uint8 greyScaleLevel, uint16 cmd )
{
	int32 width2, height2;
	uint8 *baseAddr2;
	uint16 substitutePpemX = bits->substitutePpemX;
	uint16 substitutePpemY = bits->substitutePpemY;
	uint16 ppemX	= bits->ppemX;
	uint16 ppemY	= bits->ppemY;
	int32 width1	= bits->bigM.width;
	int32 height1	= bits->bigM.height;
	int yOrder, xOrder, n;
	width2 	= (width1  * ppemX + (substitutePpemX>>1)) / substitutePpemX;
	height2	= (height1 * ppemY + (substitutePpemY>>1)) / substitutePpemY;
	if ( cmd & (EXT_HOR_RGB | EXT_HOR_BGR) ) {
		width2 *= 3;
		bits->bigM.horiBearingX = (bits->bigM.horiBearingX << 1) + bits->bigM.horiBearingX;
		bits->bigM.vertBearingX = (bits->bigM.vertBearingX << 1) + bits->bigM.vertBearingX;
	} else if ( (cmd & EXT_VER_RGB) || (cmd & EXT_VER_BGR) ) {
		height2 *= 3;
		bits->bigM.horiBearingY = (bits->bigM.horiBearingY << 1) + bits->bigM.horiBearingY;
		bits->bigM.vertBearingY = (bits->bigM.vertBearingY << 1) + bits->bigM.vertBearingY;
	}
	/* The following logic ensures that we do x/y scaling in fastest order,
	 * since x scaling is slower than y scaling.
	 */
	yOrder = -1;	/* Initialize */
	xOrder = 0;
	if ( height2 > height1 ) {
		yOrder = 1; /* If we increase the number of scanlines do y second. */
		/* xOrder == 0, Less work if x is done first. */
	} else if ( height2 < height1 ) {
		yOrder = 0; /* Do y first since we decrease the number of scanlines. */
		xOrder = 1;	/* Less work if x is done second. */
	}
	if ( width1 == width2 ) xOrder = -1; /* Only scale x if needed. */
	for ( n = 0; n < 2; n++ ) {
		if ( yOrder == n ) {
			/* Y scale */
            baseAddr2 = (uint8 *)tsi_AllocMem( mem, height2 * bits->rowBytes );
			ScaleYBits( bits->baseAddr, baseAddr2, height1, height2, bits->rowBytes );
			tsi_DeAllocMem( mem, bits->baseAddr );
			bits->baseAddr 			= baseAddr2; baseAddr2 = NULL;
			bits->bigM.height 		= (uint16)height2;
			bits->bigM.horiBearingY = ( int16)(( bits->bigM.horiBearingY * ppemY + (substitutePpemY>>1)) / substitutePpemY);
			bits->bigM.vertBearingY = ( int16)(( bits->bigM.vertBearingY * ppemY + (substitutePpemY>>1)) / substitutePpemY);
			bits->bigM.vertAdvance 	= (uint16)(( bits->bigM.vertAdvance  * ppemY + (substitutePpemY>>1)) / substitutePpemY);
		} else if ( xOrder == n ) {
			/* X scale */
			int32 rowBytes2	= greyScaleLevel == 0 ? (width2+7) / 8 : width2;
            baseAddr2 = (uint8 *)tsi_AllocMem( mem, rowBytes2 * height2 );
			ScaleXBits( bits->baseAddr, baseAddr2, height2, width1, width2, bits->rowBytes, rowBytes2, greyScaleLevel );
			tsi_DeAllocMem( mem, bits->baseAddr );
			bits->baseAddr 			= baseAddr2; baseAddr2 = NULL;
			bits->rowBytes 			= rowBytes2;
			bits->bigM.width 		= (uint16)width2;
			bits->bigM.horiBearingX = ( int16)(( bits->bigM.horiBearingX * ppemX + (substitutePpemX>>1)) / substitutePpemX);
			bits->bigM.vertBearingX = ( int16)(( bits->bigM.vertBearingX * ppemX + (substitutePpemX>>1)) / substitutePpemX);
			bits->bigM.horiAdvance 	= (uint16)(( bits->bigM.horiAdvance  * ppemX + (substitutePpemX>>1)) / substitutePpemX);
		}
	}
	bits->N = bits->rowBytes * bits->bigM.height;
}

/*
 * Returns scaled font wide sbit metrics
 */
void GetFontWideSbitMetrics( blocClass *bloc, ebscClass *ebsc, uint16 ppemX, uint16 ppemY,
							T2K_FontWideMetrics *hori, T2K_FontWideMetrics *vert )
{
	sbitGlypInfoData data;
	bitmapSizeTable *bst;
	uint16 substitutePpemX, substitutePpemY;
	int i;

	bst = FindBitmapSizeTable( bloc, ebsc, ppemX, ppemY, &data );
	if ( bst != NULL ) {


		substitutePpemX = data.substitutePpemX;
		substitutePpemY = data.substitutePpemY;

		hori->isValid	= true;
		hori->Ascender	= (int16)RescalePixelValue( (int8)bst->hori[0], ppemY, substitutePpemY );
		hori->Descender	= (int16)RescalePixelValue( (int8)bst->hori[1], ppemY, substitutePpemY );
		hori->LineGap	= 0;
		hori->maxAW		= (uint16)RescalePixelValue( bst->hori[2], ppemX, substitutePpemX );
		hori->caretDy	= (int16)RescalePixelValue( (int8)bst->hori[3], ppemX, substitutePpemX );
		hori->caretDx	= (int16)RescalePixelValue( (int8)bst->hori[4], ppemY, substitutePpemY );
		/* Scale up */
		for ( i = 0; i < 16; i++ ) {
			if ( hori->caretDx >= ONE16Dot16 || hori->caretDx <= -ONE16Dot16 ) break; /*****/
			if ( hori->caretDy >= ONE16Dot16 || hori->caretDy <= -ONE16Dot16 ) break; /*****/
			hori->caretDx <<= 1;
			hori->caretDy <<= 1;
		}
		
		vert->isValid	= true;
		vert->Ascender	= (int16)RescalePixelValue( (int8)bst->vert[0], ppemX, substitutePpemX );
		vert->Descender	= (int16)RescalePixelValue( (int8)bst->vert[1], ppemX, substitutePpemX );
		vert->LineGap	= 0;
		vert->maxAW		= (uint16)RescalePixelValue( bst->vert[2], ppemY, substitutePpemY );
		vert->caretDx	= (int16)RescalePixelValue( (int8)bst->vert[4], ppemX, substitutePpemX );
		vert->caretDy	= (int16)RescalePixelValue( (int8)bst->vert[3], ppemY, substitutePpemY );
		/* Scale up */
		for ( i = 0; i < 16; i++ ) {
			if ( vert->caretDx >= ONE16Dot16 || vert->caretDx <= -ONE16Dot16 ) break; /*****/
			if ( vert->caretDy >= ONE16Dot16 || vert->caretDy <= -ONE16Dot16 ) break; /*****/
			vert->caretDx <<= 1;
			vert->caretDy <<= 1;
		}
	} else {
		hori->isValid 	= false;
		vert->isValid 	= false;
	}
}

int FindGlyph_blocClass( blocClass *t, ebscClass *ebsc, InputStream *in, uint32 glyphIndex, uint16 ppemX, uint16 ppemY, sbitGlypInfoData *result )
{
	int i;
	uint32 offset = 0;
	uint16 imageFormat = 0, firstGlyphIndex;
	bitmapSizeTable *bst;

	bst = FindBitmapSizeTable( t, ebsc, ppemX, ppemY, result );

	/* See if we found a strike and if the glyphIndex is within the strike. */
	if ( bst != NULL && glyphIndex >= bst->startGlyphIndex && glyphIndex <= bst->endGlyphIndex ) {
		/* Search for the range containing the glyph, since there can be multiple ranges within one strike. */
		for ( i = 0; i < (int)bst->numberOfIndexSubTables; i++ ) {
			firstGlyphIndex = bst->table[i].firstGlyphIndex;
			if ( glyphIndex >= firstGlyphIndex && glyphIndex <= bst->table[i].lastGlyphIndex ) {
				/* Ok we found a range containing the glyphIndex! */
				indexSubHeader *header;

				result->bitDepth			= bst->bitDepth;
				result->substituteBitDepth	= bst->bitDepth;
				result->flags				= bst->flags;

				header		= bst->table[i].indexSubTable;
				imageFormat	= header->imageFormat;
				switch ( header->indexFormat ) {
				case 1:
					offset = ((indexSubTable1 *)header)->offsetArray[glyphIndex - firstGlyphIndex];
					break; /*****/
				case 2:
					{
						indexSubTable2 *table2 = (indexSubTable2 *)header;

						offset = header->imageDataOffset + (glyphIndex - firstGlyphIndex) * table2->imageSize;
						result->bigM = table2->bigMetrics;
					}
					break; /*****/
				case 3:
					offset = ((indexSubTable3 *)header)->offsetArray[glyphIndex - firstGlyphIndex];
					break; /*****/
				case 4:
					{
						indexSubTable4 *table4 = (indexSubTable4 *)header;
						uint32 index;

						for ( index = 0; index < table4->numGlyphs; index++ ) {
							if ( table4->glyphArray[index].glyphCode == glyphIndex ) {
								offset = header->imageDataOffset + table4->glyphArray[index].offset;
								break; /*****/
							}
						}
					}
					break; /*****/
				case 5:
					{
						indexSubTable5 *table5 = (indexSubTable5 *)header;
						uint32 index;

						result->bigM = table5->bigMetrics;
						for ( index = 0; index < table5->numGlyphs; index++ ) {
							if ( table5->glyphArray[index] == glyphIndex ) {
								offset = header->imageDataOffset + index * table5->imageSize;
								break; /*****/
							}
						}
					}
					break; /*****/
				} /* switch */
				break; /*****/  /* Break out of surrounding for loop since we are done! */
			} /* if */
		} /* for */
	} /* if */
	result->glyphIndex	= glyphIndex;
	result->offset		= offset;
	result->imageFormat	= imageFormat;
	return offset != 0; /*****/
}

#endif /* ENABLE_SBIT */
