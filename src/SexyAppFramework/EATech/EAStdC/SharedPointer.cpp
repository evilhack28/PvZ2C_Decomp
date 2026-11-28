//
//  SharedPointer.cpp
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
// EAStreamMemory.cpp
//
// Copyright (c) 2007, Electronic Arts Inc. All rights reserved.
// Written by Paul Pedriana
//
// Implements a IO stream that reads and writes to a block of memory.
/////////////////////////////////////////////////////////////////////////////


#include <EAIO/internal/Config.h>
#include <EAIO/EAStreamMemory.h>
#include <EAIO/PathString.h>
#include EA_ASSERT_HEADER
#include <limits.h>


///////////////////////////////////////////////////////////////////////////////
// SharedPointer
///////////////////////////////////////////////////////////////////////////////

EA::IO::SharedPointer::SharedPointer(void* pData, bool bFreeData, Allocator* pAllocator)
    : mpAllocator(pAllocator ? pAllocator : IO::GetAllocator())
    , mpData((uint8_t*)pData)
    , mnRefCount(0)
    , mbFreeData(bFreeData)
{
    EA_ASSERT(mpAllocator);
}


EA::IO::SharedPointer::SharedPointer(size_type nSize, const char* pName)
    : mpAllocator(IO::GetAllocator())
    , mpData((uint8_t*)mpAllocator->Alloc((size_t)nSize, pName ? pName : EAIO_ALLOC_PREFIX "EAStreamMemory/data", 0))
    , mnRefCount(0)
    , mbFreeData(true)
{
    EA_ASSERT(mpAllocator);
}


EA::IO::SharedPointer::SharedPointer(size_type nSize, Allocator* pAllocator, const char* pName)
    : mpAllocator(pAllocator ? pAllocator :IO::GetAllocator())
    , mpData((uint8_t*)mpAllocator->Alloc((size_t)nSize, pName ? pName : EAIO_ALLOC_PREFIX "EAStreamMemory/data", 0))
    , mnRefCount(0)
    , mbFreeData(true)
{
    EA_ASSERT(mpAllocator);
}


int EA::IO::SharedPointer::Release()
{ 
    if(mnRefCount > 1)
        return --mnRefCount;
    if(mbFreeData)
        mpAllocator->Free(mpData);
    delete this;
    return 0;
}


///////////////////////////////////////////////////////////////////////////////
// MemoryStream
