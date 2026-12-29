//
//  SharedRenderTarget.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-28.
//

#include "SexyAppFramework/Common.h"
#include "SharedRenderTarget.h"
#include "SexyAppFramework/SexyAppBase.h"
#include "SexyAppFramework/IGraphicsDriver.h"
#include "SexyAppFramework/DeviceImage.h"

using namespace Sexy;

/////////////// Lifecycle ///////////////

SharedRenderTarget::SharedRenderTarget() : mImage(NULL), mScreenSurface(NULL), mLockHandle(0)
{
}

SharedRenderTarget::~SharedRenderTarget()
{
}

/////////////// Locking ///////////////

DeviceImage* SharedRenderTarget::Lock(int theWidth, int theHeight, uint32 additionalD3DFlags, const char* debugTag)
{
	Unlock();

	gSexyAppBase->GetSharedRenderTargetPool()->Acquire(*this, theWidth, theHeight, additionalD3DFlags | ImageFlag_RenderTarget, debugTag);

	return mImage;
}

DeviceImage* SharedRenderTarget::LockScreenImage(const char* debugTag, uint32 flags)
{
	IGraphicsDriver* aDriver = gSexyAppBase->mGraphicsDriver;
	if (!(aDriver->GetRenderDevice3D()->GetCapsFlags() & RenderDevice3D::CAPF_LastLockScreenImage) || !(flags & FLAGS_HINT_LAST_LOCK_SCREEN_IMAGE))
	{
		if (Lock(aDriver->GetScreenImage()->mWidth, aDriver->GetScreenImage()->mHeight, 0, debugTag) == NULL)
			return NULL;
	}

	if (aDriver->GetRenderDevice3D() != NULL)
	{
		if (aDriver->GetRenderDevice3D()->GetCapsFlags() & RenderDevice3D::CAPF_CopyScreenImage)
			aDriver->GetRenderDevice3D()->CopyScreenImage(mImage, flags);
		else
			aDriver->GetRenderDevice3D()->SwapScreenImage(mImage, mScreenSurface, flags);
	}

	gSexyAppBase->GetSharedRenderTargetPool()->UpdateEntry(*this);
	return mImage;
}

bool SharedRenderTarget::Unlock()
{
	if (!mLockHandle)
		return false;

	gSexyAppBase->GetSharedRenderTargetPool()->Unacquire(*this);

	return true;
}

DeviceImage* SharedRenderTarget::GetCurrentLockImage()
{
	if (mLockHandle == 0)
		return NULL;

	return mImage;
}
