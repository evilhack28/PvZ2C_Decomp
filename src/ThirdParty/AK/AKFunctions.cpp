//
//  AKFunctions.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-30.
//  Memory hooks the Wwise SDK asks the game to define (AkMemoryMgr.h).
//

#include <stdlib.h>

namespace AK
{
    void * AllocHook( size_t in_size );
    void FreeHook( void * in_pMemAddress );
}

/////////////// Memory hooks ///////////////

void * AK::AllocHook( size_t in_size )
{
    return malloc( in_size );
}

void AK::FreeHook( void * in_pMemAddress )
{
    free( in_pMemAddress );
}
