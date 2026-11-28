//
//  StreamAdapter.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-28.
//
/*
Copyright (C) 2009-2010 Electronic Arts, Inc.  All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions
are met:

1.  Redistributions of source code must retain the above copyright
    notice, this list of conditions and the following disclaimer.
2.  Redistributions in binary form must reproduce the above copyright
    notice, this list of conditions and the following disclaimer in the
    documentation and/or other materials provided with the distribution.
3.  Neither the name of Electronic Arts, Inc. ("EA") nor the names of
    its contributors may be used to endorse or promote products derived
    from this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY ELECTRONIC ARTS AND ITS CONTRIBUTORS "AS IS" AND ANY
EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
DISCLAIMED. IN NO EVENT SHALL ELECTRONIC ARTS OR ITS CONTRIBUTORS BE LIABLE FOR ANY
DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
(INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
(INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF
THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*/

/////////////////////////////////////////////////////////////////////////////
// EAStreamAdapter.cpp
//
// Copyright (c) 2007, Electronic Arts Inc. All rights reserved.
//
// Implements adapters for reading and writing basic types in an 
// endian-proper way with the EA::Stream interfaces.
//
// Written by Paul Pedriana
/////////////////////////////////////////////////////////////////////////////


#include <EAIO/internal/Config.h>
#include <EAIO/EAStream.h>
#include <EAIO/EAStreamAdapter.h>
#include <limits.h>


bool EA::IO::StreamAdapter::VerifyArraySize(uint32_t elementCount, uint32_t elementSize)
{
    const uint64_t          elementDataSize = (uint64_t)elementCount * elementSize;
    const EA::IO::off_type  currentPos      = mpStream->GetPosition();
    const EA::IO::size_type streamSize      = mpStream->GetSize();

    // It's possible to seek beyond the end of a stream and not
    // get an error -- this is frequently done to extend a stream.
    if((EA::IO::size_type)currentPos > streamSize)
    {
        VerifyIO(false);  // It's not clear that we should unilaterally do this, as the user hasn't actually tried to read something.
        return false;
    }

    const uint64_t sizeRemaining = (uint64_t)streamSize - (uint64_t)currentPos;

    if(sizeRemaining < elementDataSize)
    {
        VerifyIO(false);  // It's not clear that we should unilaterally do this, as the user hasn't actually tried to read something.
        return false;
    }

    return true;
}


//EAIO_API bool EA::IO::ReadUint128(IStream* pIS, uint128_t& value, Endian endianSource)
//{
//    if(pIS->Read(&value, sizeof(value)) == sizeof(value))
//    {
//       if(endianSource != kEndianLocal)
//          value = SwizzleUint128(value);
//       return true;
//    }
//    return false;
//}


//EAIO_API bool EA::IO::ReadInt128(IStream* pIS, int128_t& value, Endian endianSource)
//{
//   return ReadUint128(pIS, (uint128_t&)value, endianSource);
//}


//EAIO_API bool EA::IO::WriteUint128(IStream* pOS, uint128_t value, Endian endianDestination)
//{
//    if(endianDestination != kEndianLocal)
//       value = SwizzleUint128(value);
//    return pOS->Write(&value, sizeof(value));
//


//EAIO_API bool EA::IO::WriteInt128(IStream* pOS, int128_t value, Endian endianDestination)
//{
//    return WriteUint128(pOS, (uint128_t)value, endianDestination);
//}
