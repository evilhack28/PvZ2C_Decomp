//
//  Mesh.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-28.
//

#include "SexyAppFramework/Common.h"
#include "Mesh.h"
#include "SexyAppFramework/SexyAppBase.h"
#include "SexyAppFramework/IGraphicsDriver.h"

using namespace Sexy;

/////////////// Lifecycle ///////////////

MeshPiece::MeshPiece()
{
}

MeshPiece::~MeshPiece()
{
}

Mesh::Mesh()
{
	mListener = NULL;
	mUserData = NULL;

	gSexyAppBase->mGraphicsDriver->AddMesh(this);
}

Mesh::~Mesh()
{
	if (mListener != NULL)
		mListener->MeshPreDeleted(this);

	Cleanup();

	gSexyAppBase->mGraphicsDriver->RemoveMesh(this);
}

void Mesh::Cleanup()
{
	MeshPieceList::iterator anItr = mPieces.begin();
	while (anItr != mPieces.end())
	{
		MeshPiece* aPiece = *anItr;
		delete aPiece;
		anItr++;
	}
	mPieces.clear();
}

/////////////// Accessors ///////////////

void Mesh::SetListener(MeshListener* theListener)
{
	mListener = theListener;
}
