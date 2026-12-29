//
//  EATextMemoryStream.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-07.
//

#include "SexyAppFramework/Common.h"

#include <EAText/internal/EATextStream.h>
#include <EAText/internal/EATextCoreAllocatorNew.h>
#include <coreallocator/icoreallocator_interface.h>
#include <coreallocator/icoreallocatormacros.h>

/////////////// Logic ///////////////

namespace EA
{

namespace IO
{

int EATextMemoryStream::Release()
{
    if(mnRefCount > 1)
        return --mnRefCount;

    if(mpCoreAllocator)
        CORE_DELETE(mpCoreAllocator, this);

    return 0;
}

} // namespace IO

} // namespace EA
