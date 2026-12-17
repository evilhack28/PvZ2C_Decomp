//
//  MapPiecesAnimRig.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-16.
//

#include "SexyAppFramework/Common.h"

#include "MapEditor.h"

void MapPiecesAnimRig::Clear()
{
	if (rig)
	{
		delete rig;
		rig = NULL;
	}
}
