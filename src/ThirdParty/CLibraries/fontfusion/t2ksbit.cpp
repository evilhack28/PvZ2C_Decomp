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

#endif /* ENABLE_SBIT */
