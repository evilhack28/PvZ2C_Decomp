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

int16 ff_FontTypeFromStream(InputStream *in);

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

