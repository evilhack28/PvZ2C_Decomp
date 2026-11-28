//
//  FileStream.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-28.
//
/*
Copyright (C) 2009 Electronic Arts, Inc.  All rights reserved.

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
// EAFileStreamUnix.cpp
//
// Copyright (c) 2003, Electronic Arts Inc. All rights reserved.
// Created by Paul Pedriana
//
// Provides a file stream for Unix-compatible platforms. These include
// Linux, Mac OS X, Solaris, BSD.
//
/////////////////////////////////////////////////////////////////////////////


#include <EAIO/internal/Config.h>
#include <EAIO/EAFileStream.h>
#include <EAIO/Allocator.h>
#include <EAIO/FnEncode.h>
#include EA_ASSERT_HEADER
#include <stdio.h>
#include <unistd.h>
#include <errno.h>
#include <fcntl.h>


namespace EA
{

namespace IO
{


const int kFileHandleInvalid = -1;


FileStream::FileStream(const FileStream& fs)
  : IStream(),
    mnFileHandle(kFileHandleInvalid),
    mPath8(),
    mnRefCount(0),
    mnAccessFlags(0),
    mnCD(0),
    mnSharing(0),
    mnUsageHints(fs.mnUsageHints),
    mnLastError(kStateNotOpen)
{
    FileStream::SetPath(fs.mPath8.c_str());
}


FileStream::~FileStream()
{
    FileStream::Close(); // Note that in a destructor, the virtual function mechanism is inoperable, so we qualify the function call.
}


int FileStream::AddRef()
{
    return ++mnRefCount;
}


int FileStream::Release()
{
    if(mnRefCount > 1)
        return --mnRefCount;
    delete this;
    return 0;
}


int FileStream::GetAccessFlags() const
{
    return mnAccessFlags;
}


int FileStream::GetState() const
{
    return mnLastError;
}


bool FileStream::SetSize(size_type size)
{
    if(mnFileHandle != kFileHandleInvalid)
    {
        // Technically speaking, the Standard states that the file size isn't guaranteed to 
        // increase for all implementations under all circumstances.
        #if defined(__CYGWIN__)
            // Solution for this?
            (void)size;
        #else
            const int result = ftruncate(mnFileHandle, (off_t)size);
            if(result == 0) // If the result is OK...
                return true;
            mnLastError = errno;
        #endif
    }

    return false;
}


size_type FileStream::GetAvailable() const
{
    const off_type nPosition = GetPosition(kPositionTypeEnd);

    if(nPosition != (off_type)kSizeTypeError)
        return (size_type)-nPosition;

    return kSizeTypeError;
}


bool FileStream::Write(const void* pData, size_type nSize)
{
    if(mnFileHandle != kFileHandleInvalid)
    {
        const size_type nCount = write(mnFileHandle, pData, (size_t)nSize);
        if(nCount != kSizeTypeError)
            return true;
    }
    return false;
}


bool FileStream::Flush()
{
    if(mnFileHandle != kFileHandleInvalid)
    {
        // Linux: On kernels before 2.4, fsync on big files can be inefficient. 
        //          An alternative might be to use the O_SYNC flag to open(2).
        fsync(mnFileHandle);
    }
    return true;
}


} // namespace IO


} // namespace EA
