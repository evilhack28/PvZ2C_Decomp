/*
 * TSIMEM.C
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


#include "dtypes.h"
#include "tsimem.h"
#include "config.h"


void tsi_Error( tsiMemObject *t, int errcode )
{
	if ( t != NULL ) {
		t->state = T2K_STATE_DEAD;
		CLIENT_LONGJMP( t->env, errcode );
	}
}

tsiMemObject *tsi_NewCustomSizeMemhandler( int *errCode, int max_pointers )
{
	tsiMemObject *t;
	register int32 i;

	UNUSED( max_pointers );
	assert( errCode != NULL );
	*errCode = 0;
	t = (tsiMemObject *) CLIENT_MALLOC( sizeof( tsiMemObject ) );
	if ( t != NULL ) {
		t->state  = T2K_STATE_ALIVE;
		for ( i = 0; i < T2K_MAX_FAST_BLOCKS; i++ ) {
			t->fast_base[i] = NULL; t->fast_size[i] = 0; t->fast_free[i] = true;
		}
	} else {
		*errCode = T2K_ERR_MEM_MALLOC_FAILED;
	}
	return t; /*****/
}

tsiMemObject *tsi_NewMemhandler( int *errCode )
{
	return tsi_NewCustomSizeMemhandler( errCode, 501 ); /*****/
}

void *tsi_FastAllocN(  register tsiMemObject *t, size_t size, int N )
{
	register void *p;

	assert( N < T2K_MAX_FAST_BLOCKS );
	if ( t->fast_free[N] ) {
		t->fast_free[N] = false;
		if ( size > t->fast_size[N] ) {
			tsi_DeAllocMem( t, t->fast_base[N] );
			t->fast_base[N]	= tsi_AllocMem( t, size );
			t->fast_size[N]	= size;
		}
		p = t->fast_base[N];
	} else {
		p = tsi_AllocMem( t, size ); /* Already taken */
	}
	return p; /*****/
}

void tsi_FreeFastMemBlocks( tsiMemObject *t )
{
	register int i;
	for ( i = 0; i < T2K_MAX_FAST_BLOCKS; i++ ) {
		assert( t->fast_free[i] );
		tsi_DeAllocMem( t, t->fast_base[i] ); t->fast_base[i] = NULL; t->fast_size[i] = 0; t->fast_free[i] = true;
	}
}


void tsi_DeleteMemhandler( tsiMemObject *t )
{
	CLIENT_FREE( t );
}

void tsi_EmergencyShutDown( tsiMemObject *t )
{
	if ( t != NULL ) {
		CLIENT_FREE( t );
	}
}

/*
 * Description:		Allocates a chunk of memory, and returns a pointer to it.
 * How used:		Just call with the size in bytes.
 * Side Effects: 	None.
 * Return value: 	A pointer to the memory.
 */
void *tsi_AllocMem( register tsiMemObject *t, size_t size )
{
	UNUSED( t );
	return CLIENT_MALLOC( size ); /*****/
}


/*
 * Description:		reallocs the memory the pointer "p" points at.
 * How used:		Call with the pointer to the memory, received from ag_AllocMem.
 *					It is OK to call this with a NULL pointer.
 * Side Effects: 	None.
 * Return value: 	None.
 */
void *tsi_ReAllocMem( register tsiMemObject *t, void *p, size_t size )
{
	UNUSED( t );
	return CLIENT_REALLOC( p, size ); /*****/
}


/*
 * Description:		Free the memory the pointer "p" points at.
 * How used:		Call with the pointer to the memory, received from ag_AllocMem.
 *					It is OK to call this with a NULL pointer.
 * Side Effects: 	None.
 * Return value: 	None.
 */
void tsi_DeAllocMem( register tsiMemObject *t, void *p )
{
	UNUSED( t );
	CLIENT_FREE( p );
}
