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
#include <jni.h>


namespace EA
{

namespace IO
{

#ifndef ASSETMANAGER_INIT_FAILURE_MESSAGE
	#define ASSETMANAGER_INIT_FAILURE_MESSAGE "Note: EAIO.Startup(activityInstance) must be called from Java prior to accessing appbundle files."
#endif
#include "SexyAppFramework/EATech/EAIO/2.17.03/source/Android/assetmanagerjni.h"


const int kFileHandleInvalid = -1;


FileStream::FileStream(const char* pPath8)
  : mJavaInputStream(NULL),
    mnFileHandle(kFileHandleInvalid),
    mPath8(),
    mnRefCount(0),
    mnAccessFlags(0),
    mnCD(0),
    mnSharing(0),
    mnLastError(kStateNotOpen)
{
    FileStream::SetPath(pPath8); // Note that in a constructor, the virtual function mechanism is inoperable, so we qualify the function call.
}


FileStream::FileStream(const char16_t* pPath16)
  : mnFileHandle(kFileHandleInvalid),
    mPath8(),
    mnRefCount(0),
    mnAccessFlags(0),
    mnCD(0),
    mnSharing(0),
    mnLastError(kStateNotOpen)
{
    FileStream::SetPath(pPath16);
}


FileStream::FileStream(const char32_t* pPath32)
  : mnFileHandle(kFileHandleInvalid),
    mPath8(),
    mnRefCount(0),
    mnAccessFlags(0),
    mnCD(0),
    mnSharing(0),
    mnLastError(kStateNotOpen)
{
    FileStream::SetPath(pPath32);
}

#if EA_WCHAR_UNIQUE
FileStream::FileStream(const wchar_t* pPathW)
  : mnFileHandle(kFileHandleInvalid),
    mPath8(),
    mnRefCount(0),
    mnAccessFlags(0),
    mnCD(0),
    mnSharing(0),
    mnLastError(kStateNotOpen)
{
    FileStream::SetPath(pPathW);
}
#endif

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


FileStream& FileStream::operator=(const FileStream& fs)
{
    if(&fs != this)
    {
        Close();
        SetPath(fs.mPath8.c_str());

        mJavaInputStream = NULL;
        mJavaFileSize = 0;
        mnFileHandle  = kFileHandleInvalid;
        mnAccessFlags = 0;
        mnCD          = 0;
        mnSharing     = 0;
        mnUsageHints  = fs.mnUsageHints;
        mnLastError   = kStateNotOpen;
    }

    return *this;
}


void FileStream::SetPath(const char* pPath8)
{
    if((mnFileHandle == kFileHandleInvalid) && pPath8)
        mPath8 = pPath8;
}


void FileStream::SetPath(const char16_t* pPath16)
{
    if((mnFileHandle == kFileHandleInvalid) && pPath16)
        ConvertPath(mPath8, pPath16);
}


void FileStream::SetPath(const char32_t* pPath32)
{
    if((mnFileHandle == kFileHandleInvalid) && pPath32)
        ConvertPath(mPath8, pPath32);
}

#if EA_WCHAR_UNIQUE
void FileStream::SetPath(const wchar_t* pPathW)
{
    if((mnFileHandle == kFileHandleInvalid) && pPathW)
        ConvertPath(mPath8, pPathW);
}
#endif


size_t FileStream::GetPath(char* pPath8, size_t nPathCapacity)
{
    // Return the required strlen of the destination path.
    return EA::StdC::Strlcpy(pPath8, mPath8.c_str(), nPathCapacity);
}


size_t FileStream::GetPath(char16_t* pPath16, size_t nPathCapacity)
{
    // Return the required strlen of the destination path.
    return EA::StdC::Strlcpy(pPath16, mPath8.c_str(), nPathCapacity, mPath8.length());
}


size_t FileStream::GetPath(char32_t* pPath32, size_t nPathCapacity)
{
    // Return the required strlen of the destination path.
    return EA::StdC::Strlcpy(pPath32, mPath8.c_str(), nPathCapacity, mPath8.length());
}


#if EA_WCHAR_UNIQUE
size_t FileStream::GetPath(wchar_t* pPathW, size_t nPathCapacity)
{
    // Return the required strlen of the destination path.
    return EA::StdC::Strlcpy(pPathW, mPath8.c_str(), nPathCapacity, mPath8.length());
}
#endif


bool FileStream::Open(int nAccessFlags, int nCreationDisposition, int nSharing, int nUsageHints)
{
    if(mPath8.find(APPBUNDLE_PATH_PREFIX, 0) == 0) // If the path begins with "appbundle:/" ...
    {
        mStreamType = IST_AppBundle;

        if(nAccessFlags == kAccessFlagRead)
        {
            AutoJNIEnv autoEnv;
            uint64_t fileSize;
            mJavaInputStream = AssetManagerJNI::Open(autoEnv, mPath8.c_str() + APPBUNDLE_PATH_PREFIX_LENGTH, &fileSize);
            mJavaFileSize = static_cast<size_type>(fileSize);
            mJavaFilePosition = 0;

            if(mJavaInputStream != NULL)
            {
                mnAccessFlags = nAccessFlags;
                mnCD          = nCreationDisposition;
                mnSharing     = nSharing;
                mnUsageHints  = nUsageHints;
                mnLastError   = 0;
                return true;
            }
        }
        mnLastError = kStateError;
        return false;
    }
    else
    {
        mStreamType = IST_Native;

        if((mnFileHandle == kFileHandleInvalid) && nAccessFlags) // If not already open and if some kind of access is requested...
        {
            int nOpenFlags(0);

            if(nAccessFlags == kAccessFlagRead)
                nOpenFlags = O_RDONLY;
            else if(nAccessFlags == kAccessFlagWrite)
                nOpenFlags = O_WRONLY;
            else if(nAccessFlags == kAccessFlagReadWrite)
                nOpenFlags = O_RDWR;

            if(nCreationDisposition == kCDDefault)
            {
                if(nAccessFlags & kAccessFlagWrite)
                    nCreationDisposition = kCDOpenAlways;
                else
                    nCreationDisposition = kCDOpenExisting;
            }

            switch(nCreationDisposition)
            {
                case kCDCreateNew:
                    nOpenFlags |= O_CREAT;
                    nOpenFlags |= O_EXCL;       // Open only if it doesn't already exist.
                    break;

                case kCDCreateAlways:
                    nOpenFlags |= O_CREAT;      // Always make it like the file was just created.
                    nOpenFlags |= O_TRUNC;
                    break;

                case kCDOpenExisting:           // Open the file if it exists, else fail.
                    break;                      // Nothing to do.

                case kCDOpenAlways:
                    nOpenFlags |= O_CREAT;      // Open the file no matter what.
                    break;

                case kCDTruncateExisting:       // Open the file if it exists, and truncate it if so.
                    nOpenFlags |= O_TRUNC;
                    break;
            }

            mnFileHandle = open(mPath8.c_str(), nOpenFlags, 0666);

            if(mnFileHandle == kFileHandleInvalid) // If it failed...
            {
                mnLastError      = errno;
            }
            else
            {
                mnAccessFlags = nAccessFlags;
                mnCD          = nCreationDisposition;
                mnSharing     = nSharing;
                mnUsageHints  = nUsageHints;
                mnLastError   = 0;
            }
        }

        return (mnFileHandle != kFileHandleInvalid);
    }
}


bool FileStream::Close()
{
    if( mStreamType == IST_AppBundle)
    {
        if(mJavaInputStream != NULL)
        {
            AutoJNIEnv autoEnv;
            AssetManagerJNI::Close(autoEnv, mJavaInputStream);
            mJavaInputStream = NULL;
        }
    }
    else
    {
        if((mnFileHandle != kFileHandleInvalid))
        {
            close(mnFileHandle); // This returns -1 upon error. But there's not much to do about it.

            mnFileHandle  = kFileHandleInvalid;
            mnAccessFlags = 0;
            mnCD          = 0;
            mnSharing     = 0;
            mnUsageHints  = 0;
            mnLastError   = kStateNotOpen;
        }
    }

    return true;
}


int FileStream::GetAccessFlags() const
{
    return mnAccessFlags;
}


int FileStream::GetState() const
{
    return mnLastError;
}


size_type FileStream::GetSize() const
{
    if( mStreamType == IST_AppBundle)
    {
        if(mJavaInputStream != NULL)
        {
            if(mJavaFileSize == kSizeTypeError)
            {
                AutoJNIEnv autoEnv;
                mJavaFileSize = AssetManagerJNI::DetermineFileLengthBySkipping(autoEnv, mPath8.c_str() + APPBUNDLE_PATH_PREFIX_LENGTH);
            }
            return mJavaFileSize;
        }
    }
    else
    {
        if(mnFileHandle != kFileHandleInvalid)
        {
            const off_t nPositionSaved = lseek(mnFileHandle, 0, SEEK_CUR);

            if(nPositionSaved >= 0)
            {
                const off_t nSize = lseek(mnFileHandle, 0, SEEK_END);

                if(nSize >= 0)
                {
                    lseek(mnFileHandle, nPositionSaved, SEEK_SET);
                    return (size_type)nSize;
                }
            }

            mnLastError = errno;
        }
    }

    return kSizeTypeError;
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


off_type FileStream::GetPosition(PositionType positionType) const
{
    off_type position = (off_type)kSizeTypeError;

    if(mStreamType == IST_AppBundle)
    {
        if(mJavaInputStream) // If we have an open file...
        {
            if(positionType == kPositionTypeBegin)
                return mJavaFilePosition;
            else if(positionType == kPositionTypeEnd)
            {
                const size_type nSize = GetSize();

                if(nSize != kSizeTypeError) // This should never fail unless somehow our mJavaInputStream was made invalid behind our back.
                    position = (mJavaFilePosition - (off_type)nSize);
            }
            else // kPostionTypeCurrent
                position = 0;
        }
    }
    else
    {
        if(mnFileHandle != kFileHandleInvalid) // If we have an open file...
        {
            if(positionType == kPositionTypeBegin)
                position = (off_type)lseek(mnFileHandle, 0, SEEK_CUR);
            else if(positionType == kPositionTypeEnd)
            {
                position = (off_type)lseek(mnFileHandle, 0, SEEK_CUR);

                if(position != -1) // This should never fail unless somehow our mnFileHandle was made invalid behind our back.
                {
                    const size_type nSize = GetSize(); // This should never fail unless somehow our mnFileHandle was made invalid behind our back.

                    if(nSize != kSizeTypeError)
                        position = (position - (off_type)nSize);
                }
            }
            else // kPostionTypeCurrent
                position = 0;
        }
    }

    return position;
}


bool FileStream::SetPosition(off_type position, PositionType positionType)
{
    if(mStreamType == IST_AppBundle)
    {
        off_t newPosition;

        switch(positionType)
        {
            default:
            case kPositionTypeBegin:
                newPosition = position;
                break;

            case kPositionTypeCurrent:
                newPosition = (mJavaFilePosition + position);
                break;

            case kPositionTypeEnd:
                if(mJavaFileSize == kSizeTypeError)
                    return false;

                newPosition = (mJavaFileSize + position);
                break;
        }

        if(newPosition == mJavaFilePosition) // If there is no change...
            return true;

        AutoJNIEnv autoEnv;

        if(newPosition > mJavaFilePosition)
            mJavaFilePosition += AssetManagerJNI::Skip(autoEnv, mJavaInputStream, newPosition - mJavaFilePosition);
        else
        {
            AssetManagerJNI::Close(autoEnv, mJavaInputStream);
            uint64_t fileSize;
            mJavaInputStream = AssetManagerJNI::Open(autoEnv, mPath8.c_str() + APPBUNDLE_PATH_PREFIX_LENGTH, &fileSize);

            mJavaFilePosition = AssetManagerJNI::Skip(autoEnv, mJavaInputStream, newPosition);
        }

        return (mJavaFilePosition == newPosition);
    }
    else
    {
        if(mnFileHandle != kFileHandleInvalid)
        {
            int nMethod;

            switch(positionType)
            {
                default:
                case kPositionTypeBegin:
                    nMethod = SEEK_SET;
                    break;

                case kPositionTypeCurrent:
                    nMethod = SEEK_CUR;
                    break;

                case kPositionTypeEnd:
                    nMethod = SEEK_END;
                    break;
            }

            const off_t nResult = lseek(mnFileHandle, (off_t)position, nMethod);

            if(nResult != -1)
                return true;

            mnLastError = errno;
        }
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


size_type FileStream::Read(void* pData, size_type nSize)
{
    if( mStreamType == IST_AppBundle)
    {
        char *ptr = reinterpret_cast<char*>(pData);
        size_t totalAmountRead = 0;
        int amountRead;
        AutoJNIEnv autoEnv;
        do
        {
            amountRead = AssetManagerJNI::Read(autoEnv, mJavaInputStream, ptr, nSize-totalAmountRead);
            if(amountRead == -1)
            {
                break;
            }
            ptr += amountRead;
            totalAmountRead += static_cast<size_t>(amountRead);
        } while (amountRead != 0 && totalAmountRead < nSize);
        mJavaFilePosition += totalAmountRead;
        return totalAmountRead;
    }
    else
    {
        if(mnFileHandle != kFileHandleInvalid)
        {
            const size_type nCount = read(mnFileHandle, pData, (size_t)nSize);
            if(nCount != kSizeTypeError)
                return nCount;
        }
        return kSizeTypeError;
    }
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


// JNI code

extern "C" __attribute__ ((visibility("default"))) void JNICALL Java_com_ea_EAIO_EAIO_StartupNativeImpl
  (JNIEnv *env, jclass, jobject assetManager, jstring dataDir, jstring filesDir, jstring externalDir)
{
	EA::IO::AssetManagerJNI::Startup(env, assetManager, dataDir, filesDir, externalDir);
}

extern "C" __attribute__ ((visibility("default"))) void JNICALL Java_com_ea_EAIO_EAIO_Shutdown
  (JNIEnv *env, jclass)
{
	EA::IO::AssetManagerJNI::Shutdown(env);
}


namespace EA
{
	namespace IO
	{
		// Forward declarations
		EAIO_API bool PushFileErrorHandler(ErrorHandlingFunction pErrorHandlingFunction, void* pContext);
		EAIO_API bool RemoveFileErrorHandler(ErrorHandlingFunction pErrorHandlingFunction, void* pContext);
		EAIO_API void GetFileErrorHandler(ErrorHandlingFunction& pErrorHandlingFunction, void*& pContext);


		struct ErrorHandlingFunctionEntry
		{
			ErrorHandlingFunction mpErrorHandlingFunction;
			void*                 mpContext;
		};

		ErrorHandlingFunctionEntry gErrorHandlingFunctionArray[8];
		size_t                     gErrorHandlingFunctionArraySize = 0;


		static ErrorResponse ErrorHandlingFunctionDefault(const FileErrorInfo& fileErrorInfo, void*)
		{
			(void)fileErrorInfo; // Suppress possible unused variable warnings.
			return kErrorResponseCancel;
		}


		EAIO_API bool PushFileErrorHandler(ErrorHandlingFunction pErrorHandlingFunction, void* pContext)
		{
			// This code is currently not thread-safe. It currently requires that you coordinate the 
			// registration of error handlers in a thread safe way. Also note that thread safety
			// also has to be coordinated with any code that calls the error handler. Clearly this 
			// is a potentially significant limitation. The likely resolution is to implement the 
			// required functionality with atomic operations.

			if(gErrorHandlingFunctionArraySize < EAArrayCount(gErrorHandlingFunctionArray))
			{
				gErrorHandlingFunctionArray[gErrorHandlingFunctionArraySize].mpErrorHandlingFunction = pErrorHandlingFunction;
				gErrorHandlingFunctionArray[gErrorHandlingFunctionArraySize].mpContext = pContext;
				gErrorHandlingFunctionArraySize++;
				return true;
			}

			return false;
		}


		EAIO_API bool RemoveFileErrorHandler(ErrorHandlingFunction pErrorHandlingFunction, void* pContext)
		{
			// See comments in PushFileErrorHandler regarding lack of thread safety in this code.

			for(size_t i = 0; i < gErrorHandlingFunctionArraySize; i++)
			{
				if((gErrorHandlingFunctionArray[i].mpErrorHandlingFunction == pErrorHandlingFunction) && 
				   (gErrorHandlingFunctionArray[i].mpContext == pContext))
				{
					memcpy(gErrorHandlingFunctionArray + i, 
						   gErrorHandlingFunctionArray + i + 1, 
						   ((gErrorHandlingFunctionArraySize - (i + 1))) * sizeof(ErrorHandlingFunctionEntry));
					gErrorHandlingFunctionArraySize--;
					return true;
				}
			}

			return false;
		}


		EAIO_API void GetFileErrorHandler(ErrorHandlingFunction& pErrorHandlingFunction, void*& pContext)
		{
			// See comments in PushFileErrorHandler regarding lack of thread safety in this code.

			if(gErrorHandlingFunctionArraySize)
			{
				// PushFileErrorHandler guarantees that gErrorHandlingFunctionArraySize is always a valid index.
				EA_ASSERT(gErrorHandlingFunctionArraySize <= EAArrayCount(gErrorHandlingFunctionArray));
				pErrorHandlingFunction = gErrorHandlingFunctionArray[gErrorHandlingFunctionArraySize - 1].mpErrorHandlingFunction;
				pContext               = gErrorHandlingFunctionArray[gErrorHandlingFunctionArraySize - 1].mpContext;
			}
			else
			{
				pErrorHandlingFunction = ErrorHandlingFunctionDefault;
				pContext               = NULL;
			}
		}

	} // namespace IO

} // namespace EA
















