/*
 * SNIFFER.c
 * Font Fusion Copyright (c) 1989-1999 all rights reserved by Bitstream Inc.
 * http://www.bitstream.com/
 * http://www.typesolutions.com/
 * Author: Robert Eggers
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
#ifdef ENABLE_SPD
#include "spdread.h"

#endif

#include "truetype.h"

static int IsOTF(InputStream *in)
{
char isMe;
uint8 aBuffer[10];
	Seek_InputStream( in, 0 );
	ReadSegment( in, (uint8 *)&aBuffer[0], 10 );
	isMe = (char)(((aBuffer[0] == (uint8)0x00) && ((aBuffer[1] == (uint8)0x01) || (aBuffer[1] == (uint8)0x02)) &&
						(aBuffer[2] == (uint8)0x00) && (aBuffer[3] == (uint8)0x00) ));
	if (!isMe)	/* see if OTF ('OTTO') */
		isMe = (char)(((aBuffer[0] == (uint8)'O') && (aBuffer[1] == (uint8)'T') &&
						(aBuffer[2] == (uint8)'T') && (aBuffer[3] == (uint8)'O') ));
	if (isMe)
	{
		sfntClass *t;
		Seek_InputStream( in, 0 );
		t = (sfntClass *)tsi_AllocMem( in->mem, sizeof( sfntClass ) );
		t->offsetTable0 = New_sfnt_OffsetTable( in->mem, in );
		isMe = (char)(GetTableDirEntry_sfntClass( t, tag_DSIG ) != NULL || GetTableDirEntry_sfntClass( t, tag_CFF ) != NULL);
		Delete_sfnt_OffsetTable( t->offsetTable0 );
		tsi_DeAllocMem( in->mem, t );
	}
	Seek_InputStream( in, 0 );
	return isMe;
}

static int IsTT(InputStream *in)
{
char isMe;
uint8 aBuffer[10];
	Seek_InputStream( in, 0 );
	ReadSegment( in, (uint8 *)&aBuffer[0], 10 );
	isMe = (char)(((aBuffer[0] == (uint8)0x00) && ((aBuffer[1] == (uint8)0x01) || (aBuffer[1] == (uint8)0x02)) &&
						(aBuffer[2] == (uint8)0x00) && (aBuffer[3] == (uint8)0x00) ));
	if (!isMe)	/* see if OTF ('OTTO') */
		isMe = (char)(((aBuffer[0] == (uint8)'O') && (aBuffer[1] == (uint8)'T') &&
						(aBuffer[2] == (uint8)'T') && (aBuffer[3] == (uint8)'O') ));
	if (isMe)
	{
		sfntClass *t;
		Seek_InputStream( in, 0 );
		t = (sfntClass *)tsi_AllocMem( in->mem, sizeof( sfntClass ) );
		t->offsetTable0 = New_sfnt_OffsetTable( in->mem, in );
		isMe = (char)(GetTableDirEntry_sfntClass( t, tag_IndexToLoc ) != NULL || GetTableDirEntry_sfntClass( t, tag_sloc ) != NULL ||
						GetTableDirEntry_sfntClass( t, tag_EBDT ) != NULL || GetTableDirEntry_sfntClass( t, tag_bloc ) != NULL);
		Delete_sfnt_OffsetTable( t->offsetTable0 );
		tsi_DeAllocMem( in->mem, t );
	}
	if (!isMe)	/* not regular TTF, see if TTC ('ttcf') */
		isMe = (char)(((aBuffer[0] == (uint8)'t') && (aBuffer[1] == (uint8)'t') &&
						(aBuffer[2] == (uint8)'c') && (aBuffer[3] == (uint8)'f') ));
	if (!isMe)	/* not regular TTF, see if Font Bureau ('true') */
		isMe = (char)(((aBuffer[0] == (uint8)'t') && (aBuffer[1] == (uint8)'r') &&
						(aBuffer[2] == (uint8)'u') && (aBuffer[3] == (uint8)'e') ));

	Seek_InputStream( in, 0 );
	return isMe;
}

static int IsPFR(InputStream *in)
{
char isMe;
uint8 aBuffer[10];
	Seek_InputStream( in, 0 );
	ReadSegment( in, (uint8 *)&aBuffer[0], 10 );
	isMe = (char)(((aBuffer[0] == (uint8)'P') && (aBuffer[1] == (uint8)'F') && (aBuffer[2] == (uint8)'R') ));
	Seek_InputStream( in, 0 );
	return isMe;
}

static int IsCFF(InputStream *in)
{
char isMe = 0;
uint8 aBuffer[150];
int hdrSize, nameLength;
	Seek_InputStream( in, 0 );
	ReadSegment( in, (uint8 *)&aBuffer[0], 150 );
	if ( aBuffer[0] == (uint8)0x01 && aBuffer[2] < 146 )
	{
		hdrSize = aBuffer[2];
		nameLength = aBuffer[hdrSize + 4];
		if ( nameLength != 0 && nameLength < 146 - hdrSize )
			isMe = (char)(aBuffer[hdrSize + nameLength + 4] == 0);
	}
	Seek_InputStream( in, 0 );
	return isMe;
}

static int IsT1(InputStream *in)
{
char isMe;
int8 aBuffer[16], idx;
	Seek_InputStream( in, 0 );
	ReadSegment( in, (uint8 *)&aBuffer[0], 16 );
	idx = 0;
	while ( (aBuffer[idx] != '%') && (idx < 13))
		idx++;
	isMe = (char)(((aBuffer[idx] == '%') && (aBuffer[idx+1] == '!')));
	Seek_InputStream( in, 0 );
	return isMe;
}

int16 ff_FontTypeFromStream(InputStream *in)
{
	if (IsOTF(in))
		return FONT_TYPE_OTF;
	if (IsTT(in))
		return FONT_TYPE_TT_OR_T2K;
	if (IsPFR(in))
		return FONT_TYPE_PFR;
	if (IsCFF(in))
		return FONT_TYPE_2;
	if (IsT1(in))
		return FONT_TYPE_1;
	return -1;
}

/*
 *	Public Font type from Stream Function
 */
int16 FF_FontTypeFromStream(InputStream *in, int *errCode)
{
	if ( (*errCode = setjmp(in->mem->env)) == 0 )
	{ /* try */
		return ff_FontTypeFromStream(in);
	}
	else
	{ /* catch */
		tsi_EmergencyShutDown(in->mem);
		return (int16)*errCode;
	}
}

/*********************** R E V I S I O N   H I S T O R Y **********************
 *                                                                            *
 *     $Header: R:/src/FontFusion/Source/Core/rcs/sniffer.c 1.19 2001/05/03 16:04:19 reggers Exp $
 *                                                                            *
 *     $Log: sniffer.c $
 *     Revision 1.19  2001/05/03 16:04:19  reggers
 *     Warning repair.
 *     Revision 1.18  2000/10/18 20:59:20  reggers
 *     Broke out internal ff_FontTypeFromStream() that does not call setjmp(),
 *     so can be called from Font Manager, also from public FF_FontTypeFromStream().
 *     Revision 1.17  2000/10/18 18:06:59  reggers
 *     Added a return after the emergency shutdown.
 *     Revision 1.16  2000/10/18 17:42:24  reggers
 *     Added error handling to FF_FontTypeFromStream()
 *     Revision 1.15  2000/07/11 17:32:10  reggers
 *     Borland STRICK warning fixes
 *     Revision 1.14  2000/06/16 15:26:39  reggers
 *     Fixed warnings for Borland STRICT
 *     Revision 1.13  2000/03/13 15:15:27  reggers
 *     Add support for Font Bureau fonts in IsTT(): check for 'true'
 *     Revision 1.12  2000/02/25 17:45:56  reggers
 *     STRICT warning cleanup.
 *     Revision 1.11  2000/02/18 18:56:11  reggers
 *     Added Speedo processor capability.
 *     Revision 1.10  2000/01/14 18:20:09  reggers
 *     Added PCLETTO sniffing capability
 Revision 1.9  1999/12/23 22:02:58  reggers
 New ENABLE_PCL branches. Rename any 'code' and 'data' symbols.
 *     Revision 1.8  1999/12/08 18:11:01  reggers
 *     Allow Opentype fonts in isTT(), checking for 'OTTO' at head.
 *     Revision 1.7  1999/10/18 16:57:24  jfatal
 *     Changed all include file names to lower case.
 *     Revision 1.6  1999/10/14 15:51:58  jfatal
 *     Added Blank line at end of file to satisfy Unix Compiler
 *     Revision 1.5  1999/09/30 15:10:32  jfatal
 *     Added correct Copyright notice.
 *                                                                            *
 ******************************************************************************/
