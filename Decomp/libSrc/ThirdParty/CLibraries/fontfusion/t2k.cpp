/*
 * T2K.c
 * Font Fusion Copyright (c) 1989-2000 all rights reserved by Bitstream Inc.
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

#include "t2k.h"
#include "t2kextra.h"
#include "util.h"
#include "autogrid.h"
#include "t2ksc.h"
#ifdef ENABLE_STRKCONV
#include "strkconv.h"
#endif
#ifdef ENABLE_T2KE
#include "t2kclrsc.h"
#endif
#include "ghints.h"
#include "t2kstrk1.h"

#define T2K_MAGIC1 0x5a1234a5
#define T2K_MAGIC2 0xa5fedc5a


#ifdef T2K_SCALER

#ifdef ENABLE_SBIT
#ifdef REVERSE_SC_Y_ORDER
static void T2K_InvertBitmap(T2K *t);

#endif
#endif

/***** ***** ***** ***** ***** ***** ***** ***** ***** ***** ***** *****/
#define ENABLE_DROPOUT_ADAPTATION
#ifdef ENABLE_DROPOUT_ADAPTATION

#define MAX_DROPOUTGLYPHS 2048
static dropoutAdaptationClass *New_dropoutAdaptationClass( tsiMemObject *mem, long numGlyphs )
{
	dropoutAdaptationClass *t = (dropoutAdaptationClass *) tsi_AllocMem( mem, sizeof( dropoutAdaptationClass ) );
	t->mem			= mem;
	t->xPPEm 		= t->yPPEm = -1;

	if ( numGlyphs > MAX_DROPOUTGLYPHS ) numGlyphs = MAX_DROPOUTGLYPHS;
	t->length = 2 * ((numGlyphs+7)>>3);
	t->noNeedForXDropout = (uint8 *)tsi_AllocMem( mem, sizeof( uint8 ) * (t->length) );
	t->noNeedForYDropout = &t->noNeedForXDropout[t->length >>1];
	
	return t; /*****/
}

static void setDropoutSize( dropoutAdaptationClass *t, long xPPEm, long yPPEm)
{
	if ( t->xPPEm != xPPEm || t->yPPEm != yPPEm ) {
		register uint8 *p = &t->noNeedForXDropout[0];
		register long i, length = t->length;
		t->xPPEm = xPPEm;
		t->yPPEm = yPPEm;
		
		for ( i = 0; i < length; i++ ) {
			p[i] = 0;
		}
	}
}

/*
 *
 */
static void Delete_dropoutAdaptationClass( dropoutAdaptationClass *t )
{
	if ( t != NULL ) {
		tsi_DeAllocMem( t->mem, t->noNeedForXDropout );
		tsi_DeAllocMem( t->mem, t );
	}
}

/* needXDropout( dropoutAdaptationClass *t, long glyphIndex ) */
#define needXDropout( t, glyphIndex ) ((glyphIndex >= MAX_DROPOUTGLYPHS || (t->noNeedForXDropout[ glyphIndex>>3 ] & (1 << (glyphIndex&7)) ) == 0))
#define needYDropout( t, glyphIndex ) ((glyphIndex >= MAX_DROPOUTGLYPHS || (t->noNeedForYDropout[ glyphIndex>>3 ] & (1 << (glyphIndex&7)) ) == 0))


/* void xDropoutNotUsed( dropoutAdaptationClass *t, long glyphIndex ) */
#define xDropoutNotUsed( t, glyphIndex ) if ( glyphIndex < MAX_DROPOUTGLYPHS ) t->noNeedForXDropout[ glyphIndex>>3 ] = (uint8)(t->noNeedForXDropout[ glyphIndex>>3 ] | (1 << (glyphIndex&7)))
#define yDropoutNotUsed( t, glyphIndex ) if ( glyphIndex < MAX_DROPOUTGLYPHS ) t->noNeedForYDropout[ glyphIndex>>3 ] = (uint8)(t->noNeedForYDropout[ glyphIndex>>3 ] | (1 << (glyphIndex&7)))




#endif /* ENABLE_DROPOUT_ADAPTATION */

/***** ***** ***** ***** ***** ***** ***** ***** ***** ***** ***** *****/
#ifdef DRIVE_8BIT_LCD
static void SetColorIndexTable( uint8 *arr )
{
	register uint16 r,g,b, rgSum, r169, g13;
	
#ifdef OLD
	uint16 r256, g16
	assert( colorIndexTableSize == 4096 );
	/* Initialize the entire array to gray-scale values */
	for ( r = 0, r256 = 0; r < 16; r++, r256 += 256 ) {
		for ( g = 0, g16 = 0; g < 16; g++, g16 += 16 ) {
			rgSum = (r + g + ((r + g)>>1) + 0 + 2);
			for ( b = 0; b < 16; b++ ) {
				arr[ r256 | g16 | b ] = (rgSum + b) >> 2; /* Avoid a divide */
			}
		}
	}
#endif

	assert( colorIndexTableSize == 2197 );
	assert( 13*13*13 == colorIndexTableSize );
	/* Initialize the entire array to gray-scale values */
	for ( r = 0, r169 = 0; r < 13; r++, r169 += 169 ) {
		for ( g = 0, g13 = 0; g < 13; g++, g13 += 13 ) {
			rgSum = (uint16)(r + g + ((r + g)>>1) + 0 + 2);
			for ( b = 0; b < 13; b++ ) {
				arr[ r169 + g13 + b ] = (uint8)((rgSum + b) >> 2); /* Avoid a divide */
				assert( arr[ r169 | g13 | b ] < 13 );
			}
		}
	}
	/* Now set the values we will mostly use */
arr[((0) * 169)	+ ((0) * 13)	+ ((0) * 1)] = 0;
arr[((1) * 169)	+ ((1) * 13)	+ ((1) * 1)] = 1;
arr[((2) * 169)	+ ((2) * 13)	+ ((2) * 1)] = 2;
arr[((3) * 169)	+ ((3) * 13)	+ ((3) * 1)] = 3;
arr[((4) * 169)	+ ((4) * 13)	+ ((4) * 1)] = 4;
arr[((5) * 169)	+ ((5) * 13)	+ ((5) * 1)] = 5;
arr[((6) * 169)	+ ((6) * 13)	+ ((6) * 1)] = 6;
arr[((7) * 169)	+ ((7) * 13)	+ ((7) * 1)] = 7;
arr[((8) * 169)	+ ((8) * 13)	+ ((8) * 1)] = 8;
arr[((9) * 169)	+ ((9) * 13)	+ ((9) * 1)] = 9;
arr[((10) * 169)	+ ((10) * 13)	+ ((10) * 1)] = 10;
arr[((11) * 169)	+ ((11) * 13)	+ ((11) * 1)] = 11;
arr[((12) * 169)	+ ((12) * 13)	+ ((12) * 1)] = 12;
arr[((0) * 169)	+ ((0) * 13)	+ ((1) * 1)] = 13;
arr[((0) * 169)	+ ((0) * 13)	+ ((2) * 1)] = 14;
arr[((0) * 169)	+ ((0) * 13)	+ ((3) * 1)] = 15;
arr[((0) * 169)	+ ((1) * 13)	+ ((3) * 1)] = 16;
arr[((1) * 169)	+ ((0) * 13)	+ ((0) * 1)] = 17;
arr[((1) * 169)	+ ((1) * 13)	+ ((0) * 1)] = 18;
arr[((1) * 169)	+ ((1) * 13)	+ ((2) * 1)] = 19;
arr[((1) * 169)	+ ((1) * 13)	+ ((3) * 1)] = 20;
arr[((1) * 169)	+ ((2) * 13)	+ ((4) * 1)] = 21;
arr[((1) * 169)	+ ((2) * 13)	+ ((5) * 1)] = 22;
arr[((2) * 169)	+ ((1) * 13)	+ ((0) * 1)] = 23;
arr[((2) * 169)	+ ((2) * 13)	+ ((0) * 1)] = 24;
arr[((2) * 169)	+ ((2) * 13)	+ ((1) * 1)] = 25;
arr[((2) * 169)	+ ((2) * 13)	+ ((3) * 1)] = 26;
arr[((2) * 169)	+ ((2) * 13)	+ ((4) * 1)] = 27;
arr[((2) * 169)	+ ((3) * 13)	+ ((4) * 1)] = 28;
arr[((2) * 169)	+ ((3) * 13)	+ ((5) * 1)] = 29;
arr[((2) * 169)	+ ((3) * 13)	+ ((6) * 1)] = 30;
arr[((3) * 169)	+ ((2) * 13)	+ ((0) * 1)] = 31;
arr[((3) * 169)	+ ((2) * 13)	+ ((1) * 1)] = 32;
arr[((3) * 169)	+ ((3) * 13)	+ ((0) * 1)] = 33;
arr[((3) * 169)	+ ((3) * 13)	+ ((1) * 1)] = 34;
arr[((3) * 169)	+ ((3) * 13)	+ ((2) * 1)] = 35;
arr[((3) * 169)	+ ((3) * 13)	+ ((4) * 1)] = 36;
arr[((3) * 169)	+ ((3) * 13)	+ ((5) * 1)] = 37;
arr[((3) * 169)	+ ((3) * 13)	+ ((6) * 1)] = 38;
arr[((3) * 169)	+ ((4) * 13)	+ ((5) * 1)] = 39;
arr[((3) * 169)	+ ((4) * 13)	+ ((6) * 1)] = 40;
arr[((3) * 169)	+ ((4) * 13)	+ ((7) * 1)] = 41;
arr[((3) * 169)	+ ((4) * 13)	+ ((8) * 1)] = 42;
arr[((4) * 169)	+ ((3) * 13)	+ ((1) * 1)] = 43;
arr[((4) * 169)	+ ((3) * 13)	+ ((2) * 1)] = 44;
arr[((4) * 169)	+ ((4) * 13)	+ ((2) * 1)] = 45;
arr[((4) * 169)	+ ((4) * 13)	+ ((3) * 1)] = 46;
arr[((4) * 169)	+ ((4) * 13)	+ ((5) * 1)] = 47;
arr[((4) * 169)	+ ((4) * 13)	+ ((6) * 1)] = 48;
arr[((4) * 169)	+ ((5) * 13)	+ ((7) * 1)] = 49;
arr[((4) * 169)	+ ((5) * 13)	+ ((8) * 1)] = 50;
arr[((5) * 169)	+ ((3) * 13)	+ ((1) * 1)] = 51;
arr[((5) * 169)	+ ((4) * 13)	+ ((1) * 1)] = 52;
arr[((5) * 169)	+ ((4) * 13)	+ ((2) * 1)] = 53;
arr[((5) * 169)	+ ((4) * 13)	+ ((3) * 1)] = 54;
arr[((5) * 169)	+ ((5) * 13)	+ ((3) * 1)] = 55;
arr[((5) * 169)	+ ((5) * 13)	+ ((4) * 1)] = 56;
arr[((5) * 169)	+ ((5) * 13)	+ ((6) * 1)] = 57;
arr[((5) * 169)	+ ((5) * 13)	+ ((7) * 1)] = 58;
arr[((5) * 169)	+ ((6) * 13)	+ ((5) * 1)] = 59;
arr[((5) * 169)	+ ((6) * 13)	+ ((6) * 1)] = 60;
arr[((5) * 169)	+ ((6) * 13)	+ ((7) * 1)] = 61;
arr[((5) * 169)	+ ((6) * 13)	+ ((8) * 1)] = 62;
arr[((5) * 169)	+ ((6) * 13)	+ ((9) * 1)] = 63;
arr[((5) * 169)	+ ((6) * 13)	+ ((10) * 1)] = 64;
arr[((5) * 169)	+ ((7) * 13)	+ ((8) * 1)] = 65;
arr[((5) * 169)	+ ((7) * 13)	+ ((9) * 1)] = 66;
arr[((5) * 169)	+ ((7) * 13)	+ ((10) * 1)] = 67;
arr[((6) * 169)	+ ((5) * 13)	+ ((2) * 1)] = 68;
arr[((6) * 169)	+ ((5) * 13)	+ ((3) * 1)] = 69;
arr[((6) * 169)	+ ((5) * 13)	+ ((4) * 1)] = 70;
arr[((6) * 169)	+ ((6) * 13)	+ ((3) * 1)] = 71;
arr[((6) * 169)	+ ((6) * 13)	+ ((4) * 1)] = 72;
arr[((6) * 169)	+ ((6) * 13)	+ ((5) * 1)] = 73;
arr[((6) * 169)	+ ((6) * 13)	+ ((7) * 1)] = 74;
arr[((6) * 169)	+ ((7) * 13)	+ ((6) * 1)] = 75;
arr[((6) * 169)	+ ((7) * 13)	+ ((7) * 1)] = 76;
arr[((6) * 169)	+ ((7) * 13)	+ ((8) * 1)] = 77;
arr[((6) * 169)	+ ((8) * 13)	+ ((10) * 1)] = 78;
arr[((7) * 169)	+ ((6) * 13)	+ ((3) * 1)] = 79;
arr[((7) * 169)	+ ((6) * 13)	+ ((4) * 1)] = 80;
arr[((7) * 169)	+ ((6) * 13)	+ ((5) * 1)] = 81;
arr[((7) * 169)	+ ((7) * 13)	+ ((4) * 1)] = 82;
arr[((7) * 169)	+ ((7) * 13)	+ ((5) * 1)] = 83;
arr[((7) * 169)	+ ((7) * 13)	+ ((6) * 1)] = 84;
arr[((7) * 169)	+ ((7) * 13)	+ ((8) * 1)] = 85;
arr[((7) * 169)	+ ((7) * 13)	+ ((9) * 1)] = 86;
arr[((7) * 169)	+ ((8) * 13)	+ ((7) * 1)] = 87;
arr[((7) * 169)	+ ((8) * 13)	+ ((8) * 1)] = 88;
arr[((7) * 169)	+ ((8) * 13)	+ ((9) * 1)] = 89;
arr[((8) * 169)	+ ((7) * 13)	+ ((3) * 1)] = 90;
arr[((8) * 169)	+ ((7) * 13)	+ ((4) * 1)] = 91;
arr[((8) * 169)	+ ((7) * 13)	+ ((5) * 1)] = 92;
arr[((8) * 169)	+ ((7) * 13)	+ ((6) * 1)] = 93;
arr[((8) * 169)	+ ((8) * 13)	+ ((4) * 1)] = 94;
arr[((8) * 169)	+ ((8) * 13)	+ ((5) * 1)] = 95;
arr[((8) * 169)	+ ((8) * 13)	+ ((6) * 1)] = 96;
arr[((8) * 169)	+ ((8) * 13)	+ ((7) * 1)] = 97;
arr[((8) * 169)	+ ((8) * 13)	+ ((9) * 1)] = 98;
arr[((8) * 169)	+ ((9) * 13)	+ ((6) * 1)] = 99;
arr[((8) * 169)	+ ((9) * 13)	+ ((8) * 1)] = 100;
arr[((8) * 169)	+ ((9) * 13)	+ ((9) * 1)] = 101;
arr[((8) * 169)	+ ((9) * 13)	+ ((10) * 1)] = 102;
arr[((9) * 169)	+ ((8) * 13)	+ ((7) * 1)] = 103;
arr[((9) * 169)	+ ((9) * 13)	+ ((7) * 1)] = 104;
arr[((9) * 169)	+ ((9) * 13)	+ ((8) * 1)] = 105;
arr[((9) * 169)	+ ((9) * 13)	+ ((10) * 1)] = 106;
arr[((9) * 169)	+ ((10) * 13)	+ ((7) * 1)] = 107;
arr[((9) * 169)	+ ((10) * 13)	+ ((9) * 1)] = 108;
arr[((9) * 169)	+ ((11) * 13)	+ ((12) * 1)] = 109;
arr[((10) * 169)	+ ((9) * 13)	+ ((8) * 1)] = 110;
arr[((10) * 169)	+ ((10) * 13)	+ ((8) * 1)] = 111;
arr[((10) * 169)	+ ((10) * 13)	+ ((9) * 1)] = 112;
arr[((10) * 169)	+ ((10) * 13)	+ ((11) * 1)] = 113;
arr[((10) * 169)	+ ((10) * 13)	+ ((12) * 1)] = 114;
arr[((10) * 169)	+ ((11) * 13)	+ ((12) * 1)] = 115;
arr[((11) * 169)	+ ((11) * 13)	+ ((9) * 1)] = 116;
arr[((11) * 169)	+ ((11) * 13)	+ ((10) * 1)] = 117;
arr[((11) * 169)	+ ((11) * 13)	+ ((12) * 1)] = 118;
arr[((11) * 169)	+ ((12) * 13)	+ ((12) * 1)] = 119;
arr[((12) * 169)	+ ((12) * 13)	+ ((10) * 1)] = 120;
arr[((12) * 169)	+ ((12) * 13)	+ ((11) * 1)] = 121;
/* Map colors we are missing to the closest available color. */
arr[((0) * 169)	+ ((1) * 13)	+ ((2) * 1)] = 14; /* 0-1-2 => 0-0-2 at clut[14] */
arr[((0) * 169)	+ ((1) * 13)	+ ((4) * 1)] = 16; /* 0-1-4 => 0-1-3 at clut[16] */
arr[((1) * 169)	+ ((0) * 13)	+ ((2) * 1)] = 14; /* 1-0-2 => 0-0-2 at clut[14] */
arr[((1) * 169)	+ ((0) * 13)	+ ((3) * 1)] = 15; /* 1-0-3 => 0-0-3 at clut[15] */
arr[((1) * 169)	+ ((1) * 13)	+ ((4) * 1)] = 20; /* 1-1-4 => 1-1-3 at clut[20] */
arr[((1) * 169)	+ ((2) * 13)	+ ((3) * 1)] = 20; /* 1-2-3 => 1-1-3 at clut[20] */
arr[((2) * 169)	+ ((1) * 13)	+ ((3) * 1)] = 20; /* 2-1-3 => 1-1-3 at clut[20] */
arr[((2) * 169)	+ ((1) * 13)	+ ((4) * 1)] = 27; /* 2-1-4 => 2-2-4 at clut[27] */
arr[((2) * 169)	+ ((2) * 13)	+ ((5) * 1)] = 27; /* 2-2-5 => 2-2-4 at clut[27] */
arr[((2) * 169)	+ ((4) * 13)	+ ((4) * 1)] = 28; /* 2-4-4 => 2-3-4 at clut[28] */
arr[((3) * 169)	+ ((2) * 13)	+ ((4) * 1)] = 27; /* 3-2-4 => 2-2-4 at clut[27] */
arr[((3) * 169)	+ ((3) * 13)	+ ((7) * 1)] = 38; /* 3-3-7 => 3-3-6 at clut[38] */
arr[((3) * 169)	+ ((4) * 13)	+ ((2) * 1)] = 35; /* 3-4-2 => 3-3-2 at clut[35] */
arr[((4) * 169)	+ ((2) * 13)	+ ((1) * 1)] = 32; /* 4-2-1 => 3-2-1 at clut[32] */
arr[((4) * 169)	+ ((2) * 13)	+ ((2) * 1)] = 44; /* 4-2-2 => 4-3-2 at clut[44] */
arr[((4) * 169)	+ ((3) * 13)	+ ((0) * 1)] = 33; /* 4-3-0 => 3-3-0 at clut[33] */
arr[((4) * 169)	+ ((3) * 13)	+ ((5) * 1)] = 37; /* 4-3-5 => 3-3-5 at clut[37] */
arr[((4) * 169)	+ ((3) * 13)	+ ((6) * 1)] = 38; /* 4-3-6 => 3-3-6 at clut[38] */
arr[((4) * 169)	+ ((4) * 13)	+ ((1) * 1)] = 45; /* 4-4-1 => 4-4-2 at clut[45] */
arr[((4) * 169)	+ ((4) * 13)	+ ((7) * 1)] = 48; /* 4-4-7 => 4-4-6 at clut[48] */
arr[((4) * 169)	+ ((4) * 13)	+ ((8) * 1)] = 58; /* 4-4-8 => 5-5-7 at clut[58] */
arr[((4) * 169)	+ ((5) * 13)	+ ((2) * 1)] = 45; /* 4-5-2 => 4-4-2 at clut[45] */
arr[((4) * 169)	+ ((5) * 13)	+ ((3) * 1)] = 46; /* 4-5-3 => 4-4-3 at clut[46] */
arr[((4) * 169)	+ ((5) * 13)	+ ((6) * 1)] = 48; /* 4-5-6 => 4-4-6 at clut[48] */
arr[((4) * 169)	+ ((5) * 13)	+ ((9) * 1)] = 50; /* 4-5-9 => 4-5-8 at clut[50] */
arr[((4) * 169)	+ ((6) * 13)	+ ((4) * 1)] = 56; /* 4-6-4 => 5-5-4 at clut[56] */
arr[((4) * 169)	+ ((6) * 13)	+ ((5) * 1)] = 59; /* 4-6-5 => 5-6-5 at clut[59] */
arr[((4) * 169)	+ ((6) * 13)	+ ((6) * 1)] = 60; /* 4-6-6 => 5-6-6 at clut[60] */
arr[((4) * 169)	+ ((6) * 13)	+ ((7) * 1)] = 49; /* 4-6-7 => 4-5-7 at clut[49] */
arr[((5) * 169)	+ ((3) * 13)	+ ((2) * 1)] = 44; /* 5-3-2 => 4-3-2 at clut[44] */
arr[((5) * 169)	+ ((3) * 13)	+ ((3) * 1)] = 54; /* 5-3-3 => 5-4-3 at clut[54] */
arr[((5) * 169)	+ ((4) * 13)	+ ((6) * 1)] = 48; /* 5-4-6 => 4-4-6 at clut[48] */
arr[((5) * 169)	+ ((4) * 13)	+ ((7) * 1)] = 58; /* 5-4-7 => 5-5-7 at clut[58] */
arr[((5) * 169)	+ ((4) * 13)	+ ((8) * 1)] = 58; /* 5-4-8 => 5-5-7 at clut[58] */
arr[((5) * 169)	+ ((5) * 13)	+ ((2) * 1)] = 55; /* 5-5-2 => 5-5-3 at clut[55] */
arr[((5) * 169)	+ ((5) * 13)	+ ((8) * 1)] = 58; /* 5-5-8 => 5-5-7 at clut[58] */
arr[((5) * 169)	+ ((5) * 13)	+ ((9) * 1)] = 58; /* 5-5-9 => 5-5-7 at clut[58] */
arr[((5) * 169)	+ ((6) * 13)	+ ((2) * 1)] = 55; /* 5-6-2 => 5-5-3 at clut[55] */
arr[((5) * 169)	+ ((6) * 13)	+ ((3) * 1)] = 55; /* 5-6-3 => 5-5-3 at clut[55] */
arr[((5) * 169)	+ ((6) * 13)	+ ((4) * 1)] = 56; /* 5-6-4 => 5-5-4 at clut[56] */
arr[((5) * 169)	+ ((7) * 13)	+ ((5) * 1)] = 59; /* 5-7-5 => 5-6-5 at clut[59] */
arr[((5) * 169)	+ ((7) * 13)	+ ((6) * 1)] = 60; /* 5-7-6 => 5-6-6 at clut[60] */
arr[((5) * 169)	+ ((7) * 13)	+ ((7) * 1)] = 61; /* 5-7-7 => 5-6-7 at clut[61] */
arr[((6) * 169)	+ ((4) * 13)	+ ((1) * 1)] = 52; /* 6-4-1 => 5-4-1 at clut[52] */
arr[((6) * 169)	+ ((4) * 13)	+ ((2) * 1)] = 53; /* 6-4-2 => 5-4-2 at clut[53] */
arr[((6) * 169)	+ ((4) * 13)	+ ((3) * 1)] = 54; /* 6-4-3 => 5-4-3 at clut[54] */
arr[((6) * 169)	+ ((4) * 13)	+ ((4) * 1)] = 70; /* 6-4-4 => 6-5-4 at clut[70] */
arr[((6) * 169)	+ ((5) * 13)	+ ((7) * 1)] = 58; /* 6-5-7 => 5-5-7 at clut[58] */
arr[((6) * 169)	+ ((5) * 13)	+ ((8) * 1)] = 58; /* 6-5-8 => 5-5-7 at clut[58] */
arr[((6) * 169)	+ ((6) * 13)	+ ((8) * 1)] = 74; /* 6-6-8 => 6-6-7 at clut[74] */
arr[((6) * 169)	+ ((6) * 13)	+ ((9) * 1)] = 86; /* 6-6-9 => 7-7-9 at clut[86] */
arr[((6) * 169)	+ ((6) * 13)	+ ((10) * 1)] = 86; /* 6-6-10 => 7-7-9 at clut[86] */
arr[((6) * 169)	+ ((7) * 13)	+ ((3) * 1)] = 71; /* 6-7-3 => 6-6-3 at clut[71] */
arr[((6) * 169)	+ ((7) * 13)	+ ((4) * 1)] = 72; /* 6-7-4 => 6-6-4 at clut[72] */
arr[((6) * 169)	+ ((7) * 13)	+ ((5) * 1)] = 73; /* 6-7-5 => 6-6-5 at clut[73] */
arr[((6) * 169)	+ ((7) * 13)	+ ((9) * 1)] = 77; /* 6-7-9 => 6-7-8 at clut[77] */
arr[((6) * 169)	+ ((7) * 13)	+ ((10) * 1)] = 64; /* 6-7-10 => 5-6-10 at clut[64] */
arr[((6) * 169)	+ ((7) * 13)	+ ((11) * 1)] = 64; /* 6-7-11 => 5-6-10 at clut[64] */
arr[((6) * 169)	+ ((8) * 13)	+ ((6) * 1)] = 75; /* 6-8-6 => 6-7-6 at clut[75] */
arr[((6) * 169)	+ ((8) * 13)	+ ((7) * 1)] = 76; /* 6-8-7 => 6-7-7 at clut[76] */
arr[((6) * 169)	+ ((8) * 13)	+ ((8) * 1)] = 77; /* 6-8-8 => 6-7-8 at clut[77] */
arr[((6) * 169)	+ ((8) * 13)	+ ((9) * 1)] = 78; /* 6-8-9 => 6-8-10 at clut[78] */
arr[((6) * 169)	+ ((8) * 13)	+ ((11) * 1)] = 78; /* 6-8-11 => 6-8-10 at clut[78] */
arr[((7) * 169)	+ ((5) * 13)	+ ((2) * 1)] = 68; /* 7-5-2 => 6-5-2 at clut[68] */
arr[((7) * 169)	+ ((5) * 13)	+ ((3) * 1)] = 69; /* 7-5-3 => 6-5-3 at clut[69] */
arr[((7) * 169)	+ ((5) * 13)	+ ((4) * 1)] = 70; /* 7-5-4 => 6-5-4 at clut[70] */
arr[((7) * 169)	+ ((5) * 13)	+ ((5) * 1)] = 81; /* 7-5-5 => 7-6-5 at clut[81] */
arr[((7) * 169)	+ ((6) * 13)	+ ((8) * 1)] = 85; /* 7-6-8 => 7-7-8 at clut[85] */
arr[((7) * 169)	+ ((7) * 13)	+ ((3) * 1)] = 82; /* 7-7-3 => 7-7-4 at clut[82] */
arr[((7) * 169)	+ ((7) * 13)	+ ((10) * 1)] = 86; /* 7-7-10 => 7-7-9 at clut[86] */
arr[((7) * 169)	+ ((7) * 13)	+ ((11) * 1)] = 86; /* 7-7-11 => 7-7-9 at clut[86] */
arr[((7) * 169)	+ ((8) * 13)	+ ((4) * 1)] = 82; /* 7-8-4 => 7-7-4 at clut[82] */
arr[((7) * 169)	+ ((8) * 13)	+ ((5) * 1)] = 83; /* 7-8-5 => 7-7-5 at clut[83] */
arr[((7) * 169)	+ ((8) * 13)	+ ((6) * 1)] = 84; /* 7-8-6 => 7-7-6 at clut[84] */
arr[((7) * 169)	+ ((8) * 13)	+ ((10) * 1)] = 89; /* 7-8-10 => 7-8-9 at clut[89] */
arr[((7) * 169)	+ ((8) * 13)	+ ((11) * 1)] = 102; /* 7-8-11 => 8-9-10 at clut[102] */
arr[((7) * 169)	+ ((8) * 13)	+ ((12) * 1)] = 102; /* 7-8-12 => 8-9-10 at clut[102] */
arr[((7) * 169)	+ ((9) * 13)	+ ((8) * 1)] = 88; /* 7-9-8 => 7-8-8 at clut[88] */
arr[((7) * 169)	+ ((9) * 13)	+ ((9) * 1)] = 89; /* 7-9-9 => 7-8-9 at clut[89] */
arr[((7) * 169)	+ ((9) * 13)	+ ((10) * 1)] = 102; /* 7-9-10 => 8-9-10 at clut[102] */
arr[((7) * 169)	+ ((9) * 13)	+ ((11) * 1)] = 102; /* 7-9-11 => 8-9-10 at clut[102] */
arr[((7) * 169)	+ ((9) * 13)	+ ((12) * 1)] = 102; /* 7-9-12 => 8-9-10 at clut[102] */
arr[((8) * 169)	+ ((6) * 13)	+ ((3) * 1)] = 79; /* 8-6-3 => 7-6-3 at clut[79] */
arr[((8) * 169)	+ ((6) * 13)	+ ((4) * 1)] = 80; /* 8-6-4 => 7-6-4 at clut[80] */
arr[((8) * 169)	+ ((6) * 13)	+ ((5) * 1)] = 81; /* 8-6-5 => 7-6-5 at clut[81] */
arr[((8) * 169)	+ ((6) * 13)	+ ((6) * 1)] = 93; /* 8-6-6 => 8-7-6 at clut[93] */
arr[((8) * 169)	+ ((7) * 13)	+ ((9) * 1)] = 86; /* 8-7-9 => 7-7-9 at clut[86] */
arr[((8) * 169)	+ ((7) * 13)	+ ((10) * 1)] = 86; /* 8-7-10 => 7-7-9 at clut[86] */
arr[((8) * 169)	+ ((8) * 13)	+ ((10) * 1)] = 98; /* 8-8-10 => 8-8-9 at clut[98] */
arr[((8) * 169)	+ ((8) * 13)	+ ((11) * 1)] = 106; /* 8-8-11 => 9-9-10 at clut[106] */
arr[((8) * 169)	+ ((9) * 13)	+ ((5) * 1)] = 95; /* 8-9-5 => 8-8-5 at clut[95] */
arr[((8) * 169)	+ ((9) * 13)	+ ((7) * 1)] = 97; /* 8-9-7 => 8-8-7 at clut[97] */
arr[((8) * 169)	+ ((9) * 13)	+ ((11) * 1)] = 102; /* 8-9-11 => 8-9-10 at clut[102] */
arr[((8) * 169)	+ ((9) * 13)	+ ((12) * 1)] = 102; /* 8-9-12 => 8-9-10 at clut[102] */
arr[((8) * 169)	+ ((10) * 13)	+ ((9) * 1)] = 101; /* 8-10-9 => 8-9-9 at clut[101] */
arr[((8) * 169)	+ ((10) * 13)	+ ((10) * 1)] = 102; /* 8-10-10 => 8-9-10 at clut[102] */
arr[((8) * 169)	+ ((10) * 13)	+ ((11) * 1)] = 102; /* 8-10-11 => 8-9-10 at clut[102] */
arr[((8) * 169)	+ ((10) * 13)	+ ((12) * 1)] = 109; /* 8-10-12 => 9-11-12 at clut[109] */
arr[((9) * 169)	+ ((7) * 13)	+ ((4) * 1)] = 91; /* 9-7-4 => 8-7-4 at clut[91] */
arr[((9) * 169)	+ ((7) * 13)	+ ((5) * 1)] = 92; /* 9-7-5 => 8-7-5 at clut[92] */
arr[((9) * 169)	+ ((7) * 13)	+ ((6) * 1)] = 93; /* 9-7-6 => 8-7-6 at clut[93] */
arr[((9) * 169)	+ ((7) * 13)	+ ((7) * 1)] = 103; /* 9-7-7 => 9-8-7 at clut[103] */
arr[((9) * 169)	+ ((8) * 13)	+ ((4) * 1)] = 94; /* 9-8-4 => 8-8-4 at clut[94] */
arr[((9) * 169)	+ ((8) * 13)	+ ((5) * 1)] = 95; /* 9-8-5 => 8-8-5 at clut[95] */
arr[((9) * 169)	+ ((8) * 13)	+ ((6) * 1)] = 96; /* 9-8-6 => 8-8-6 at clut[96] */
arr[((9) * 169)	+ ((8) * 13)	+ ((10) * 1)] = 106; /* 9-8-10 => 9-9-10 at clut[106] */
arr[((9) * 169)	+ ((9) * 13)	+ ((5) * 1)] = 95; /* 9-9-5 => 8-8-5 at clut[95] */
arr[((9) * 169)	+ ((9) * 13)	+ ((6) * 1)] = 104; /* 9-9-6 => 9-9-7 at clut[104] */
arr[((9) * 169)	+ ((9) * 13)	+ ((11) * 1)] = 106; /* 9-9-11 => 9-9-10 at clut[106] */
arr[((9) * 169)	+ ((9) * 13)	+ ((12) * 1)] = 114; /* 9-9-12 => 10-10-12 at clut[114] */
arr[((9) * 169)	+ ((10) * 13)	+ ((6) * 1)] = 107; /* 9-10-6 => 9-10-7 at clut[107] */
arr[((9) * 169)	+ ((10) * 13)	+ ((8) * 1)] = 105; /* 9-10-8 => 9-9-8 at clut[105] */
arr[((9) * 169)	+ ((10) * 13)	+ ((11) * 1)] = 113; /* 9-10-11 => 10-10-11 at clut[113] */
arr[((9) * 169)	+ ((10) * 13)	+ ((12) * 1)] = 114; /* 9-10-12 => 10-10-12 at clut[114] */
arr[((9) * 169)	+ ((11) * 13)	+ ((11) * 1)] = 109; /* 9-11-11 => 9-11-12 at clut[109] */
arr[((10) * 169)	+ ((8) * 13)	+ ((5) * 1)] = 95; /* 10-8-5 => 8-8-5 at clut[95] */
arr[((10) * 169)	+ ((8) * 13)	+ ((6) * 1)] = 103; /* 10-8-6 => 9-8-7 at clut[103] */
arr[((10) * 169)	+ ((8) * 13)	+ ((7) * 1)] = 103; /* 10-8-7 => 9-8-7 at clut[103] */
arr[((10) * 169)	+ ((8) * 13)	+ ((8) * 1)] = 110; /* 10-8-8 => 10-9-8 at clut[110] */
arr[((10) * 169)	+ ((9) * 13)	+ ((5) * 1)] = 95; /* 10-9-5 => 8-8-5 at clut[95] */
arr[((10) * 169)	+ ((9) * 13)	+ ((6) * 1)] = 104; /* 10-9-6 => 9-9-7 at clut[104] */
arr[((10) * 169)	+ ((9) * 13)	+ ((7) * 1)] = 104; /* 10-9-7 => 9-9-7 at clut[104] */
arr[((10) * 169)	+ ((9) * 13)	+ ((11) * 1)] = 113; /* 10-9-11 => 10-10-11 at clut[113] */
arr[((10) * 169)	+ ((9) * 13)	+ ((12) * 1)] = 114; /* 10-9-12 => 10-10-12 at clut[114] */
arr[((10) * 169)	+ ((10) * 13)	+ ((6) * 1)] = 104; /* 10-10-6 => 9-9-7 at clut[104] */
arr[((10) * 169)	+ ((10) * 13)	+ ((7) * 1)] = 111; /* 10-10-7 => 10-10-8 at clut[111] */
arr[((10) * 169)	+ ((11) * 13)	+ ((7) * 1)] = 107; /* 10-11-7 => 9-10-7 at clut[107] */
arr[((11) * 169)	+ ((9) * 13)	+ ((7) * 1)] = 110; /* 11-9-7 => 10-9-8 at clut[110] */
arr[((11) * 169)	+ ((9) * 13)	+ ((8) * 1)] = 110; /* 11-9-8 => 10-9-8 at clut[110] */
arr[((11) * 169)	+ ((9) * 13)	+ ((9) * 1)] = 110; /* 11-9-9 => 10-9-8 at clut[110] */
arr[((11) * 169)	+ ((10) * 13)	+ ((6) * 1)] = 111; /* 11-10-6 => 10-10-8 at clut[111] */
arr[((11) * 169)	+ ((10) * 13)	+ ((7) * 1)] = 111; /* 11-10-7 => 10-10-8 at clut[111] */
arr[((11) * 169)	+ ((10) * 13)	+ ((8) * 1)] = 111; /* 11-10-8 => 10-10-8 at clut[111] */
arr[((11) * 169)	+ ((10) * 13)	+ ((9) * 1)] = 112; /* 11-10-9 => 10-10-9 at clut[112] */
arr[((11) * 169)	+ ((10) * 13)	+ ((12) * 1)] = 114; /* 11-10-12 => 10-10-12 at clut[114] */
arr[((11) * 169)	+ ((11) * 13)	+ ((7) * 1)] = 111; /* 11-11-7 => 10-10-8 at clut[111] */
arr[((11) * 169)	+ ((11) * 13)	+ ((8) * 1)] = 116; /* 11-11-8 => 11-11-9 at clut[116] */
arr[((11) * 169)	+ ((12) * 13)	+ ((10) * 1)] = 117; /* 11-12-10 => 11-11-10 at clut[117] */
arr[((12) * 169)	+ ((10) * 13)	+ ((8) * 1)] = 116; /* 12-10-8 => 11-11-9 at clut[116] */
arr[((12) * 169)	+ ((10) * 13)	+ ((9) * 1)] = 116; /* 12-10-9 => 11-11-9 at clut[116] */
arr[((12) * 169)	+ ((11) * 13)	+ ((8) * 1)] = 116; /* 12-11-8 => 11-11-9 at clut[116] */
arr[((12) * 169)	+ ((11) * 13)	+ ((9) * 1)] = 116; /* 12-11-9 => 11-11-9 at clut[116] */
arr[((12) * 169)	+ ((11) * 13)	+ ((10) * 1)] = 117; /* 12-11-10 => 11-11-10 at clut[117] */
arr[((12) * 169)	+ ((12) * 13)	+ ((9) * 1)] = 120; /* 12-12-9 => 12-12-10 at clut[120] */

}

#endif	/* DRIVE_8BIT_LCD */
/***** ***** ***** ***** ***** ***** ***** ***** ***** ***** ***** *****/

/*
 *
/*
 *
 */
T2K *NewT2K( tsiMemObject *mem, sfntClass *font, int *errCode  )
{
	assert( errCode != NULL );
	if ( mem == NULL ) {
		*errCode = T2K_ERR_MEM_IS_NULL;
	} else if ( (*errCode = setjmp(mem->env)) == 0 ) {
		/* try */
		register T2K *t = (T2K *)tsi_AllocMem( mem, sizeof( T2K ) );
		t->mem = mem;
		
		t->stamp1 = T2K_MAGIC1;
		t->font	  = font;
		t->numberOfLogicalFonts = font->numberOfLogicalFonts; /* pass through. */
		t->stamp2 = T2K_MAGIC2;
		
		
		t->glyph 			= NULL;
		t->glyphIndex 		= 0;
		t->hintHandle 		= NULL;
		t->baseAddr 		= NULL;
		t->baseARGB 		= NULL;
		t->internal_baseAddr = false;
		t->internal_baseARGB = false;
		t->nameString8  	= NULL;
		t->nameString16 	= NULL;
		t->theCache 		= NULL;
		t->GetCacheMemory	= NULL;
		t->theFM 			= NULL;
		t->FMRenderGlyph 	= NULL;
		t->BitmapFilter		= NULL;
		t->filterParamsPtr	= NULL;
		t->bitRange255		= false;
		t->remapBits		= NULL;
		t->bitDepth			= 0;
		
		t->ag_xPixelsPerEm = t->ag_yPixelsPerEm = -1;
		t->xWeightIsOne		= false;
		/* t->globalHintsCache = NULL; */

		t->isFixedPitch		= font->isFixedPitch;
		t->firstCharCode		= font->firstCharCode;
		t->lastCharCode		= font->lastCharCode;
		t->fontCategory = GetNumGlyphs_sfntClass( font ) < 1000 ? ag_ROMAN : ag_KANJI; /* ag_ROMAN/ag_KANJI guess */
		
		t->font->preferedPlatformID 			= 0xffff;
		t->font->preferedPlatformSpecificID 	= 0xffff;
#ifdef ENABLE_PFR
		if (t->font->PFR != NULL ) {
			/* t->font->PFR->scaler = t; */
			t->font->PFR->sfntClassPtr = font;
		}
#endif
		t->tAdapt = NULL;
		t->expandXOutlinesBy3 = false;
		t->expandYOutlinesBy3 = false;
		t->force_same_bm_size = false;
#ifdef DRIVE_8BIT_LCD
		SetColorIndexTable( t->colorIndexTable );
#endif	/* DRIVE_8BIT_LCD */
		return t; /*****/
	} else {
		/* catch */
		tsi_EmergencyShutDown( mem );
	}

	return NULL; /*****/
}

void T2K_TransformXFunits( T2K *t, int16 xValueInFUnits, F16Dot16 *x, F16Dot16 *y )
{
	F16Dot16 x16Dot16, y16Dot16;
	F16Dot16 tmpX;

	x16Dot16 = xValueInFUnits; x16Dot16 <<= 16;
	y16Dot16 = 0;
	
	x16Dot16 = util_FixMul( x16Dot16, t->xMul );
	if ( !t->is_Identity ) {
		tmpX = x16Dot16; /* tmpY = 0; */
		x16Dot16 = util_FixMul( t->t00, tmpX ) /* + util_FixMul( t->t01, tmpY ) */;
		y16Dot16 = util_FixMul( t->t10, tmpX ) /* + util_FixMul( t->t11, tmpY ) */;
	}
	*x = x16Dot16;
	*y = y16Dot16;
}

void T2K_TransformYFunits( T2K *t, int16 yValueInFUnits, F16Dot16 *x, F16Dot16 *y )
{
	F16Dot16 x16Dot16, y16Dot16;
	F16Dot16 tmpY;

	x16Dot16 = 0;
	y16Dot16 = yValueInFUnits; y16Dot16 <<= 16;
	
	y16Dot16 = util_FixMul( y16Dot16, t->yMul );
	if ( !t->is_Identity ) {
		tmpY = y16Dot16; /* tmpX = 0; */
		x16Dot16 = /* util_FixMul( t->t00, tmpX ) */ + util_FixMul( t->t01, tmpY );
		y16Dot16 = /* util_FixMul( t->t10, tmpX ) */ + util_FixMul( t->t11, tmpY );
	}
	*x = x16Dot16;
	*y = y16Dot16;
}

/* Not for external use */
static void T2K_PurgeMemoryInternal( register T2K *t, int level )
{
	Delete_GlyphClass( t->glyph ); t->glyph = NULL;
	/* tsi_DeAllocMem( t->mem, t->x ); t->x = NULL; t->y = NULL; */
	
	if ( level > 0 ) {
		if ( t->baseAddr != NULL && t->internal_baseAddr ) {
			tsi_FastDeAllocN( t->mem, t->baseAddr, T2K_FB_SC_BITMAP ); t->baseAddr = NULL;
			if ( level > 99 && tsi_FastSizeN(t->mem, T2K_FB_SC_BITMAP) > 256 ) {
				tsi_FastReleaseN( t->mem, T2K_FB_SC_BITMAP );
			}
		}
		if ( t->baseARGB != NULL && t->internal_baseARGB ) {
			tsi_DeAllocMem( t->mem, t->baseARGB ); t->baseARGB = NULL;
		}

#ifdef ENABLE_AUTO_GRIDDING_CORE
			if ( level > 1 ) {
				int err;
				err = ag_HintEnd( t->hintHandle ); t->hintHandle = NULL;
				t->ag_xPixelsPerEm = t->ag_yPixelsPerEm = -1;
				tsi_Assert( t->mem, err == 0, err  );
			}
#endif
	}
}

void T2K_PurgeMemory( register T2K *t, int level, int *errCode )
{
	assert( errCode != NULL );
	if ( (*errCode = setjmp(t->mem->env)) == 0 ) {
		/* try */
		T2K_PurgeMemoryInternal( t, level );
	} else {
		/* catch */
		tsi_EmergencyShutDown( t->mem );
	}
}

#ifdef ENABLE_SBIT
void T2K_SetEBBitDepth( T2K *t, uint8 bitDepth )
{
	if ( t->font != NULL && t->font->bloc != NULL ) {
		t->font->bloc->requestedBitDepth = bitDepth;
	}
}

#endif /* ENABLE_SBIT */

int32 T2K_GetNumAxes(T2K *t)
{
	sfntClass *font;
	int32 numAxes = 0;
	
	font = t->font;
	assert( font != NULL );
	
#ifdef ENABLE_T1
	if ( font->T1 != NULL ) {
		numAxes = font->T1->numAxes;
	}
#endif
#ifdef ENABLE_CFF
	if ( font->T2 != NULL ) {
		numAxes = font->T2->topDictData.numAxes;
	}
#endif
#ifdef ENABLE_T2KE
	if ( font->T2KE != NULL ) {
		numAxes = font->T2KE->numAxes;
	}
#endif
#ifdef ENABLE_T2KS
	if ( t->font->head != NULL && t->font->head->glyphDataFormat == 2002 ) {
		assert( t->font->ffst != NULL );
		numAxes = t->font->ffst->numAxes;
	}
#endif
	/* granularity;  location; */
	return numAxes; /*****/
}

F16Dot16 T2K_GetAxisGranularity(T2K *t, int32 n)
{
	F16Dot16 granularity = ONE16Dot16;
	sfntClass *font = t->font;

	assert( font != NULL );
	assert( n >= 0 && n < T2K_GetNumAxes( t ) );
	
#ifdef ENABLE_T2KE
	if ( font->T2KE != NULL ) {
		granularity = font->T2KE->granularity[n];
	}
#else
	UNUSED( n );
#endif
	return granularity; /*****/
}

F16Dot16 T2K_GetCoordinate(T2K *t, int32 n )
{
	F16Dot16 coordinate;
	sfntClass *font = t->font;

	assert( font != NULL );
	assert( n >= 0 && n < T2K_GetNumAxes( t ) );
	
#ifdef ENABLE_T2KE
	if ( font->T2KE != NULL ) {
		coordinate = font->T2KE->currentCoordinate[n];
	}
#else
#ifdef ENABLE_T2KS
		coordinate = font->currentCoordinate[n];
#else
		UNUSED( n );
		coordinate = 0;
#endif
#endif
	return coordinate; /*****/
}

void T2K_SetCoordinate(T2K *t, int32 n, F16Dot16 value )
{
	sfntClass *font = t->font;

	assert( font != NULL );
	assert( n >= 0 && n < T2K_GetNumAxes( t ) );
	
#ifdef ENABLE_T2KE
	if ( font->T2KE != NULL ) {
		font->T2KE->currentCoordinate[n] = value;
	}
#else
#ifdef ENABLE_T2KS
		font->currentCoordinate[n] = value;
#else
		UNUSED( n );
		UNUSED( value );
#endif
#endif
}

#ifdef ENABLE_SBIT
/*
 * Query method to see if a particular glyph exists in sbit format for the current size.
 * If you need to use characterCode then map it to glyphIndex by using T2K_GetGlyphIndex() first.
 */
int T2K_GlyphSbitsExists( T2K *t, uint16 glyphIndex, int *errCode  )
{
	uint16 ppemX = (uint16)t->xPixelsPerEm;
	uint16 ppemY = (uint16)t->yPixelsPerEm;
	assert( errCode != NULL );
	if ( (*errCode = setjmp(t->mem->env)) == 0 ) {
		/* try */
		tsi_Assert( t->mem, t->mem->state == T2K_STATE_ALIVE, T2K_ERR_USE_PAST_DEATH );
		/* See if we have an indentity transformation and if the bloc and bdat tables exist */
		if ( t->is_Identity && t->font->bloc != NULL && t->font->bdatOffset != 0 ) {
			return FindGlyph_blocClass( t->font->bloc, t->font->ebsc, t->font->in, glyphIndex, ppemX, ppemY, &(t->font->bloc->gInfo) ); /*****/
		}
	} else {
		/* catch */
		tsi_EmergencyShutDown( t->mem );
	}	
	return false; /*****/
}

#endif /* ENABLE_SBIT */

void T2K_GaspifyTheCmds( T2K *t, uint8 *greyScaleLevelPtr, uint16 *cmdInPtr )
{
	uint8 greyScaleLevel	= *greyScaleLevelPtr;
	uint16 cmdIn 			= *cmdInPtr;
#ifdef ENABLE_GASP_TABLE_SUPPORT
	int useGridFitting, useGrayScaleRendering;
	if ( t->font && !(cmdIn & (T2K_LCD_MODE|T2K_TV_MODE)) &&
	     Read_gasp( t->font->gasp, t->xPixelsPerEm, &useGridFitting, &useGrayScaleRendering ) ) {
		if ( !useGrayScaleRendering && (cmdIn & (T2K_GRID_FIT | T2K_NAT_GRID_FIT)) ) {
			greyScaleLevel = BLACK_AND_WHITE_BITMAP;
		}
		if ( !useGridFitting ) {
			cmdIn &= ~(T2K_GRID_FIT | T2K_NAT_GRID_FIT);
		}
	}
#else
	UNUSED(t);
#endif /* ENABLE_GASP_TABLE_SUPPORT */
	*greyScaleLevelPtr	= greyScaleLevel;
	*cmdInPtr 			= cmdIn;
}

/*
 *
 */
void T2K_SetNameString( T2K *t, uint16 languageID, uint16 nameID, int *errCode )
{
	sfntClass *font = t->font;
	
	if ( (*errCode = setjmp(t->mem->env)) == 0 ) {
			/* try */
			tsi_DeAllocMem( t->mem, t->nameString8); 	t->nameString8 = NULL;
			tsi_DeAllocMem( t->mem, t->nameString16 );	t->nameString16 = NULL;
#ifdef ENABLE_T1
			if ( font->T1 != NULL ) {
				t->nameString8		= GetT1NameProperty( font->T1, languageID, nameID );
				return; /*****/
			}
#endif
#ifdef ENABLE_CFF
			if ( font->T2 != NULL && font->CFF.length == 0 ) {
				t->nameString8		= GetT2NameProperty( font->T2, languageID, nameID );
				return; /*****/
			}
#endif
#ifdef ENABLE_PFR
			if ( font->PFR != NULL ) {
				t->nameString8 = GetPFRNameProperty( font->PFR, languageID, nameID );
				return; /*****/
			}
#endif
#ifdef ENABLE_SPD
			if ( font->SPD != NULL ) {
				t->nameString8 = GetSPDNameProperty( font->SPD, languageID, nameID );
				return; /*****/
			}
#endif
#ifdef ENABLE_PCL
			if ( font->PCLeo != NULL ) {
				t->nameString8 = GetPCLNameProperty( font->PCLeo, languageID, nameID );
				return; /*****/
			}
#endif
			GetTTNameProperty( font, languageID, nameID, &t->nameString8, &t->nameString16);
	} else {
			/* catch */
		tsi_EmergencyShutDown(t->mem);
	}
}

/*
 *
 */
void DeleteT2K( T2K *t, int *errCode )
{
	assert( errCode != NULL );
	if ( (*errCode = setjmp(t->mem->env)) == 0 ) {
		/* try */
		tsi_Assert( t->mem, t->stamp1 == T2K_MAGIC1 && t->stamp2 == T2K_MAGIC2, T2K_ERR_BAD_T2K_STAMP  );

		T2K_PurgeMemoryInternal( t, 2 );

		tsi_DeAllocMem( t->mem, t->font->globalHintsCache );
		t->font->globalHintsCache = NULL;
		
		tsi_DeAllocMem( t->mem, t->nameString8);
		tsi_DeAllocMem( t->mem, t->nameString16 );
		
		Delete_dropoutAdaptationClass( t->tAdapt );
		tsi_FreeFastMemBlocks( t->mem );
		tsi_DeAllocMem( t->mem, t );
	} else {
		/* catch */
		tsi_EmergencyShutDown( t->mem );
	}
}

uint32 T2K_GetGlyphIndex( T2K *t, uint32 charCode, int *errCode )
{
	if ( (*errCode = setjmp(t->mem->env)) == 0) {
		/* try */
		return GetSfntClassGlyphIndex( t->font, charCode ); /*****/
	} else {
		/* catch */
		tsi_EmergencyShutDown(t->mem);
		return 0;
	}
}

#ifdef ENABLE_LINE_LAYOUT
#endif /* ENABLE_KERNING */		

/* Returns the kern pairs between charCode and the characters in baseSet */
T2K_KernPair *T2K_FindKernPairs( T2K *t, uint16 *baseSet, int baseLength, uint32 charCode, int *pairCountPtr )
{
	register T2K_KernPair *pairs;
	register sfntClass *font = t->font;
	register int i, pairCount = 0;
	int16 xKern, yKern;
	uint32 glyphIndexA, glyphIndexB;
	
	glyphIndexA	= GetSfntClassGlyphIndex( font, charCode );
	/* Allocate memory for worst (largest) case */
	pairs = (T2K_KernPair *)tsi_AllocMem( t->mem, sizeof(T2K_KernPair) * baseLength );
	
	for ( i = 0; i < baseLength; i++ ) {
		glyphIndexB = GetSfntClassGlyphIndex( font, baseSet[i] );
		GetSfntClassKernValue( font, glyphIndexA, glyphIndexB, &xKern, &yKern );
		if ( xKern != 0 || yKern != 0 ) {
			pairs[pairCount].left  = charCode;
			pairs[pairCount].right = baseSet[i] ;
			pairs[pairCount].xKern = xKern;
			pairs[pairCount].yKern = yKern;
			pairCount++;
		}
	}
	if ( pairCount == 0 ) {
		tsi_DeAllocMem( t->mem, pairs );
		pairs = NULL;
	}
	
	*pairCountPtr = pairCount;
	return pairs; /*****/
}

#ifdef DRIVE_8BIT_LCD
/* This is a  READ ONLY table, so it is OK to make it a static table */
static const ff_ColorTableType ff_ColorTable = {122,
{
0x0, /* 0-0-0 clut[0] */
0x151515, /* 1-1-1 clut[1] */
0x2b2b2b, /* 2-2-2 clut[2] */
0x404040, /* 3-3-3 clut[3] */
0x555555, /* 4-4-4 clut[4] */
0x6a6a6a, /* 5-5-5 clut[5] */
0x808080, /* 6-6-6 clut[6] */
0x959595, /* 7-7-7 clut[7] */
0xaaaaaa, /* 8-8-8 clut[8] */
0xbfbfbf, /* 9-9-9 clut[9] */
0xd5d5d5, /* 10-10-10 clut[10] */
0xeaeaea, /* 11-11-11 clut[11] */
0xffffff, /* 12-12-12 clut[12] */
0x15, /* 0-0-1 clut[13] */
0x2b, /* 0-0-2 clut[14] */
0x40, /* 0-0-3 clut[15] */
0x1540, /* 0-1-3 clut[16] */
0x150000, /* 1-0-0 clut[17] */
0x151500, /* 1-1-0 clut[18] */
0x15152b, /* 1-1-2 clut[19] */
0x151540, /* 1-1-3 clut[20] */
0x152b55, /* 1-2-4 clut[21] */
0x152b6a, /* 1-2-5 clut[22] */
0x2b1500, /* 2-1-0 clut[23] */
0x2b2b00, /* 2-2-0 clut[24] */
0x2b2b15, /* 2-2-1 clut[25] */
0x2b2b40, /* 2-2-3 clut[26] */
0x2b2b55, /* 2-2-4 clut[27] */
0x2b4055, /* 2-3-4 clut[28] */
0x2b406a, /* 2-3-5 clut[29] */
0x2b4080, /* 2-3-6 clut[30] */
0x402b00, /* 3-2-0 clut[31] */
0x402b15, /* 3-2-1 clut[32] */
0x404000, /* 3-3-0 clut[33] */
0x404015, /* 3-3-1 clut[34] */
0x40402b, /* 3-3-2 clut[35] */
0x404055, /* 3-3-4 clut[36] */
0x40406a, /* 3-3-5 clut[37] */
0x404080, /* 3-3-6 clut[38] */
0x40556a, /* 3-4-5 clut[39] */
0x405580, /* 3-4-6 clut[40] */
0x405595, /* 3-4-7 clut[41] */
0x4055aa, /* 3-4-8 clut[42] */
0x554015, /* 4-3-1 clut[43] */
0x55402b, /* 4-3-2 clut[44] */
0x55552b, /* 4-4-2 clut[45] */
0x555540, /* 4-4-3 clut[46] */
0x55556a, /* 4-4-5 clut[47] */
0x555580, /* 4-4-6 clut[48] */
0x556a95, /* 4-5-7 clut[49] */
0x556aaa, /* 4-5-8 clut[50] */
0x6a4015, /* 5-3-1 clut[51] */
0x6a5515, /* 5-4-1 clut[52] */
0x6a552b, /* 5-4-2 clut[53] */
0x6a5540, /* 5-4-3 clut[54] */
0x6a6a40, /* 5-5-3 clut[55] */
0x6a6a55, /* 5-5-4 clut[56] */
0x6a6a80, /* 5-5-6 clut[57] */
0x6a6a95, /* 5-5-7 clut[58] */
0x6a806a, /* 5-6-5 clut[59] */
0x6a8080, /* 5-6-6 clut[60] */
0x6a8095, /* 5-6-7 clut[61] */
0x6a80aa, /* 5-6-8 clut[62] */
0x6a80bf, /* 5-6-9 clut[63] */
0x6a80d5, /* 5-6-10 clut[64] */
0x6a95aa, /* 5-7-8 clut[65] */
0x6a95bf, /* 5-7-9 clut[66] */
0x6a95d5, /* 5-7-10 clut[67] */
0x806a2b, /* 6-5-2 clut[68] */
0x806a40, /* 6-5-3 clut[69] */
0x806a55, /* 6-5-4 clut[70] */
0x808040, /* 6-6-3 clut[71] */
0x808055, /* 6-6-4 clut[72] */
0x80806a, /* 6-6-5 clut[73] */
0x808095, /* 6-6-7 clut[74] */
0x809580, /* 6-7-6 clut[75] */
0x809595, /* 6-7-7 clut[76] */
0x8095aa, /* 6-7-8 clut[77] */
0x80aad5, /* 6-8-10 clut[78] */
0x958040, /* 7-6-3 clut[79] */
0x958055, /* 7-6-4 clut[80] */
0x95806a, /* 7-6-5 clut[81] */
0x959555, /* 7-7-4 clut[82] */
0x95956a, /* 7-7-5 clut[83] */
0x959580, /* 7-7-6 clut[84] */
0x9595aa, /* 7-7-8 clut[85] */
0x9595bf, /* 7-7-9 clut[86] */
0x95aa95, /* 7-8-7 clut[87] */
0x95aaaa, /* 7-8-8 clut[88] */
0x95aabf, /* 7-8-9 clut[89] */
0xaa9540, /* 8-7-3 clut[90] */
0xaa9555, /* 8-7-4 clut[91] */
0xaa956a, /* 8-7-5 clut[92] */
0xaa9580, /* 8-7-6 clut[93] */
0xaaaa55, /* 8-8-4 clut[94] */
0xaaaa6a, /* 8-8-5 clut[95] */
0xaaaa80, /* 8-8-6 clut[96] */
0xaaaa95, /* 8-8-7 clut[97] */
0xaaaabf, /* 8-8-9 clut[98] */
0xaabf80, /* 8-9-6 clut[99] */
0xaabfaa, /* 8-9-8 clut[100] */
0xaabfbf, /* 8-9-9 clut[101] */
0xaabfd5, /* 8-9-10 clut[102] */
0xbfaa95, /* 9-8-7 clut[103] */
0xbfbf95, /* 9-9-7 clut[104] */
0xbfbfaa, /* 9-9-8 clut[105] */
0xbfbfd5, /* 9-9-10 clut[106] */
0xbfd595, /* 9-10-7 clut[107] */
0xbfd5bf, /* 9-10-9 clut[108] */
0xbfeaff, /* 9-11-12 clut[109] */
0xd5bfaa, /* 10-9-8 clut[110] */
0xd5d5aa, /* 10-10-8 clut[111] */
0xd5d5bf, /* 10-10-9 clut[112] */
0xd5d5ea, /* 10-10-11 clut[113] */
0xd5d5ff, /* 10-10-12 clut[114] */
0xd5eaff, /* 10-11-12 clut[115] */
0xeaeabf, /* 11-11-9 clut[116] */
0xeaead5, /* 11-11-10 clut[117] */
0xeaeaff, /* 11-11-12 clut[118] */
0xeaffff, /* 11-12-12 clut[119] */
0xffffd5, /* 12-12-10 clut[120] */
0xffffea, /* 12-12-11 clut[121] */
}};

ff_ColorTableType *FF_GetColorTable( void )
{
	return (ff_ColorTableType *)&ff_ColorTable;
}

/*
 * The ff_ColorTableType constructor
 * The foreground, and background color values need to be in the range 0-255
 */
ff_ColorTableType *FF_NewColorTable( tsiMemObject *mem, uint16 Rb, uint16 Gb, uint16 Bb, uint16 Rf, uint16 Gf, uint16 Bf )
{
	register ff_ColorTableType *t;
	ff_ColorTableType *origTable = FF_GetColorTable();
	
	t = (ff_ColorTableType *)tsi_AllocMem( mem, sizeof(ff_ColorTableType) );
	t->N = origTable->N;
	FF_ModifyColorTable( t, Rb, Gb, Bb, Rf, Gf, Bf );
	return t; /*****/
}

/*
 * Changes the foreground and background colors of an ff_ColorTableType
 */
void FF_ModifyColorTable(ff_ColorTableType *t, uint16 Rb, uint16 Gb, uint16 Bb, uint16 Rf, uint16 Gf, uint16 Bf)
{
	register uint32 ARGB;
	register uint16 Ra, Ga, Ba;
	register int i, N;
	ff_ColorTableType *origTable = FF_GetColorTable();
	
	assert( Rb >=0 && Rb <= 255 && Gb >=0 && Gb <= 255 && Bb >=0 && Bb <= 255 );
	assert( Rf >=0 && Rf <= 255 && Gf >=0 && Gf <= 255 && Bf >=0 && Bf <= 255 );
	
	N = (int)t->N;
	
	if ( Rf == 0 && Gf == 0 && Bf == 0 && Rb == 0xff && Gb == 0xff && Bb == 0xff ) {
		/* Special case black on white for speed reasons. */
		for ( i = 0; i < N; i++ ) {
			ARGB = origTable->ARGB[i];
			Ba = (uint16)(ARGB & 0xff); ARGB >>= 8;
			Ga = (uint16)(ARGB & 0xff); ARGB >>= 8;
			Ra = (uint16)(ARGB & 0xff);
				
			ARGB  = (uint32)(255 - Ra); ARGB <<= 8;
			ARGB |= (uint32)(255 - Ga); ARGB <<= 8;
			ARGB |= (uint32)(255 - Ba);
			
			t->ARGB[i] = ARGB;
		}
	} else {
		/* The general case */
		for ( i = 0; i < N; i++ ) {
			ARGB = origTable->ARGB[i];
			Ba = (uint16)(ARGB & 0xff); ARGB >>= 8;
			Ga = (uint16)(ARGB & 0xff); ARGB >>= 8;
			Ra = (uint16)(ARGB & 0xff);
			
			/* Map 0-255 to 0-256 */
			Ba = (uint16)(Ba + ((Ba & 80)>>7));
			Ga = (uint16)(Ga + ((Ga & 80)>>7));
			Ra = (uint16)(Ra + ((Ra & 80)>>7));
			
			
			ARGB  = (((uint32)(256-Ra) * (Rb) 	+ Ra * Rf ) >> 8 );	/* Blend foreground and background colors */
			ARGB <<= 8;
			ARGB |= (((uint32)(256-Ga) * (Gb) 	+ Ga * Gf ) >> 8 );
			ARGB <<= 8;
			ARGB |= (((uint32)(256-Ba) * (Bb) 	+ Ba * Bf ) >> 8 );
		
			t->ARGB[i] = ARGB;
		}
	}
}

/*
 * The ff_ColorTableType constructor
 */
void FF_DeleteColorTable( tsiMemObject *mem, ff_ColorTableType *t )
{
	tsi_DeAllocMem( mem, t );
}

#endif /* DRIVE_8BIT_LCD */

/*
 * Enumerates the characters in the font resource
 */
void T2K_ListChars(void * userArg, T2K *scaler, int ListCharsFn(void * userArg, void *scaler, uint16 code), int *errCode)
{
	T2K_SfntListChars(userArg, scaler->font, (void *)scaler, ListCharsFn, errCode);
}

/*
 * Converts PSName to CharCode (Type1 and Type2/CFF fonts only!!)
 */
/*
 * Converts PSName to CharCode (Type1 and Type2/CFF fonts only!!)
 */
int FF_PSNameToCharCode(T2K *t, int8 *PSName, int *errCode)
{
	if ( (*errCode = setjmp(t->mem->env)) == 0 ) {
		return SfntClassPSNameTocharCode( t->font, PSName); /*****/
	} else {
		/* catch */
		tsi_EmergencyShutDown( t->mem );
		return 0;
	}
}

uint8 *FF_GetTTTablePointer(T2K *t, int32 tag, uint8 **ppTbl, size_t *bufSize, int *errCode)
{
	InputStream *in;
	uint8 *pInBuf, *pOutBuf = NULL;

	/* first, return NULL for all types except TrueType: */
	*errCode = 0;
	*ppTbl = NULL;
	*bufSize = 0;
	if (t->font->T1 != NULL) {
		return pOutBuf;
	} else if (t->font->T2 != NULL) {
	} else if (t->font->PFR != NULL) {
	} else if ((*errCode = setjmp(t->mem->env)) == 0) {
		/* try */
		in = GetStreamForTable(t->font, tag);
		if (in == NULL) {
			pOutBuf = NULL;
		} else {
			int n = in->maxPos - in->posZero;

			pOutBuf = (uint8 *)tsi_AllocMem(t->mem, n);
			tsi_Assert(t->mem, pOutBuf != NULL, T2K_ERR_MEM_MALLOC_FAILED);
			*ppTbl = pOutBuf;
			*bufSize = n;
			pInBuf = GetEntireStreamIntoMemory(in);
			memcpy(pOutBuf, pInBuf, n);
			Delete_InputStream(in, errCode);
		}
	} else {
		/* catch */
		tsi_EmergencyShutDown(t->mem);
		pOutBuf = NULL;
	}

	return pOutBuf;
}

/*
 * Forces the unloading of the current TrueType cmap and loads the cmap
 * currently selected by Set_PlatformID( scaler, ID ), and Set_PlatformSpecificID( scaler, ID ).
 * This function presumes you have already used those setter macros. The values
 * set by those macros will be ignored if a character has previously forced the load of a
 * TrueType cmap, unless you call this function!
 */
void FF_ForceCMAPChange(T2K *t,			/* T2K Class pointer */
						 int *errCode)		/* pointer to error code integer */
{
	*errCode = 0;
	/* first, return doing nothing for all types except TrueType: */
#ifdef ENABLE_T1
	if ( t->font->T1 != NULL ) {
		return;
	} else 
#endif
#ifdef ENABLE_PFR
	if ( t->font->PFR != NULL ) {
		return;
	} else 
#endif
#ifdef ENABLE_CFF
	if ( t->font->T2 != NULL && t->font->CFF.length == 0 ) {
		return;
	} else 
#endif
#ifdef ENABLE_SPD
	if ( t->font->SPD != NULL ) {
		return;
	} else 
#endif
#ifdef ENABLE_PCL
	if ( t->font->PCLeo != NULL ) {
		return;
	} else 
#endif
	if ( (*errCode = setjmp(t->mem->env)) == 0 ) {
		/* try */
		Purge_cmapMemory( t->font );
		ff_LoadCMAP( t->font );

	} else {
		/* catch */
		tsi_EmergencyShutDown( t->mem );
	}

}

/*
 * returns true if the glyph exists, false otherwise
 */
int FF_GlyphExists( T2K *t, uint32 code, uint16 cmd, int *errCode )
{
	int ret = false;
	uint32 glyphIndex = 0;
	*errCode = 0;
	if ( cmd & T2K_CODE_IS_GINDEX )
	{
		if (code < t->font->numGlyphs) {
			glyphIndex = code;
			ret = true;
		}
	}
	else if ( (*errCode = setjmp(t->mem->env)) == 0 )
	{
		/* try */
		glyphIndex = GetSfntClassGlyphIndex( t->font, code );
		if (glyphIndex == 0)
		{/* closer scrutiny is needed for PFRs and SPDs: */
			ret = false;
#ifdef ENABLE_T1
			if ( t->font->T1 != NULL ) {
				ret = t->font->T1->glyphExists;
			}
#endif
#ifdef ENABLE_CFF
			if ( t->font->T2 != NULL && t->font->CFF.length == 0 ) {
				ret = t->font->T2->glyphExists;
			}
#endif
#ifdef ENABLE_PFR
		    if ( t->font->PFR != NULL ) {
				ret = t->font->PFR->glyphExists;
			}
#endif
		}
		else
			ret = true;
	}
	else
	{/* catch */
		tsi_EmergencyShutDown( t->mem );
	}
	t->glyphIndex = (uint16)glyphIndex;

	return ret;
}

#endif /* T2K_SCALER */
