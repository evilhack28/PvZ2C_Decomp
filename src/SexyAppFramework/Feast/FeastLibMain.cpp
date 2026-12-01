//
//  FeastLibMain.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-10-03.
//  From FEAST 1.06 FeastLibMain.cpp (reference/source/feast-chargrove) with the game's edits.
//
#include "FeastInternal.h"

/////////////// Logic ///////////////

//****************************************************************************
//**
//**    FEASTLIBMAIN.CPP
//**
//****************************************************************************

#define VERSION 1.04f

namespace FEAST {

class CLibClient
: public ILibClient
{
public:
	void* LibMalloc(unsigned long inSize)
	{
		void* ptr = malloc(inSize);
		if (!ptr)
			LibError("Out of memory");
		return(ptr);
	}
	void* LibRealloc(void* inPtr, unsigned long inNewSize)
	{
		void* ptr = realloc(inPtr, inNewSize);
		if (!ptr)
			LibError("Out of memory");
		return(ptr);
	}
	void LibFree(void* inPtr)
	{
		if (inPtr)
			free(inPtr);
	}
	void LibError(const char* inErrorStr)
	{
		printf("FEAST Error: %s", inErrorStr);
		exit(1);
	}
};

ILibClient* LIB_GetDefaultClient()
{
	static CLibClient sClient;
	return(&sClient);
}

ILibClient*& LIB_GetClientRef()
{
	static ILibClient* spClient = LIB_GetDefaultClient();
	return(spClient);
}

char* LIB_Va(const char*& inFmt, char* inBuffer=NULL, ...)
{
	static char buf[4096];
	if (!inFmt)
		return(NULL);
	if (!inBuffer)
		inBuffer = buf;
	va_list args;
	va_start(args, inBuffer);
	vsprintf(inBuffer, inFmt, args);
	va_end(args);
	return(inBuffer);
}

void* LIB_ClientMalloc(NDword inSize)
{
	// allocate a block of memory, with padding to store a pointer to the client that allocated it
	void* ptr = LIB_GetClientRef()->LibMalloc(inSize + sizeof(ILibClient*));
	*((ILibClient**)ptr) = LIB_GetClientRef();
	return((NByte*)ptr + sizeof(ILibClient*));
}
void* LIB_ClientRealloc(void* inPtr, NDword inSize)
{
	// realloc a block of memory using the client that allocated it
	NByte* basePtr = (NByte*)inPtr - sizeof(ILibClient*);
	ILibClient* client = *((ILibClient**)basePtr);
	void* ptr = client->LibRealloc(basePtr, inSize + sizeof(ILibClient*));
	*((ILibClient**)ptr) = client;
	return((NByte*)ptr + sizeof(ILibClient*));
}
void LIB_ClientFree(void* inPtr)
{
	// free a block of memory using the client that allocated it
	if (!inPtr)
		return;
	NByte* basePtr = (NByte*)inPtr - sizeof(ILibClient*);
	ILibClient* client = *((ILibClient**)basePtr);
	client->LibFree(basePtr);
}

void LIB_Errorf(const char* inFmt, ... )
{
	LIB_GetClientRef()->LibError(LIB_Va(inFmt));
}

FEAST_API ILibClient* LIB_SetClient(ILibClient* inClient)
{
	ILibClient* oldClient = LIB_GetClientRef();
	if (!inClient)
		inClient = LIB_GetDefaultClient(); // use default if null is passed in
	LIB_GetClientRef() = inClient;
	return(oldClient);
}
FEAST_API ILibClient* LIB_GetClient()
{
	return(LIB_GetClientRef());
}

FEAST_API float LIB_GetVersion()
{
	return(VERSION);
}

} // namespace FEAST

//****************************************************************************
//**
//**    END MODULE FEASTLIBMAIN.CPP
//**
//****************************************************************************
