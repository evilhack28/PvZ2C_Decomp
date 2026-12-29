//
//  Debug.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-24.
//

#include "SexyAppFramework/Common.h"
#include "SexyAppFramework/Debug.h"
#include "SexyAppFramework/AutoCrit.h"
#include "SexyAppFramework/CritSect.h"
#include "SexyAppFramework/memmgr.h"

#include <android/log.h>
#include <signal.h>
#include <sys/ptrace.h>
#include <time.h>

bool gInAssert = false;
bool gSexyDumpLeakedMem = false;
char gMemRandTable[9111];
int gMemRandTablePos = -1;

static FILE* gTraceFile = NULL;
static int gTraceFileLen = 0;
static int gTraceFileNum = 1;

using namespace Sexy;

/////////////// Assert ///////////////

bool _sexy_assert_msg(const char* message, const char* file, unsigned int line)
{
	if (ptrace(PTRACE_TRACEME, 0, NULL, 0) == -1)
	{
		__android_log_print(ANDROID_LOG_FATAL, "SexyAppFramework", "%s(%d) : %s\n", file, line, message);
		raise(SIGTRAP);
	}
	else
		__android_log_assert("false", "SexyAppFramework", "%s(%d) : %s\n", file, line, message);

	return false;
}

void _sexy_msg(const char* message, const char* file, unsigned int line)
{
	OutputDebugStrF("Assert ", message);
	__android_log_print(ANDROID_LOG_FATAL, "SexyAppFramework", "%s(%d) : %s\n", file, line, message);
}

/////////////// Trace ///////////////

void SexyTrace(const char* theStr)
{
	if (gTraceFile == NULL)
	{
		gTraceFileNum = (gTraceFileNum + 1) % 2;
		char aBuf[50];
		sprintf(aBuf, "trace%d.txt", gTraceFileNum + 1);
		gTraceFile = fopen(aBuf, "w");
		if (gTraceFile == NULL)
			return;
	}

	fprintf(gTraceFile, "%s\n", theStr);
	fflush(gTraceFile);

	gTraceFileLen += strlen(theStr);
	if (gTraceFileLen > 100000)
	{
		fclose(gTraceFile);
		gTraceFile = NULL;
		gTraceFileLen = 0;
	}
}

void SexyTraceFmt(const SexyChar* fmt...)
{
	va_list argList;
	va_start(argList, fmt);
	std::string result = WStringToString(vformat(fmt, argList));
	va_end(argList);

	if (gTraceFile == NULL)
	{
		gTraceFileNum = (gTraceFileNum + 1) % 2;
		char aBuf[50];
		sprintf(aBuf, "trace%d.txt", gTraceFileNum + 1);
		gTraceFile = fopen(aBuf, "w");
		if (gTraceFile == NULL)
			return;
	}

	fprintf(gTraceFile, "%s", result.c_str());
	fflush(gTraceFile);

	gTraceFileLen += (int)result.length();
	if (gTraceFileLen > 100000)
	{
		fclose(gTraceFile);
		gTraceFile = NULL;
		gTraceFileLen = 0;
	}
}

/////////////// Leak tracking ///////////////

struct SEXY_ALLOC_INFO
{
	int size;
	char file[_MAX_PATH + 1];
	int line;
};

static bool gShowLeaks = false;
static bool gSexyAllocMapValid = false;

class SexyAllocMap : public std::map<void*, SEXY_ALLOC_INFO>
{
public:
	CritSect mCrit;

public:
	SexyAllocMap() { gSexyAllocMapValid = true; }
	~SexyAllocMap()
	{
		if (gShowLeaks)
			SexyDumpUnfreed();

		gSexyAllocMapValid = false;
	}
};
static SexyAllocMap gSexyAllocMap;

void SexyMemAddTrack(void* addr, int asize, const char* fname, int lnum)
{
	if (!gSexyAllocMapValid)
		return;

	AutoCrit aCrit(gSexyAllocMap.mCrit);
	gShowLeaks = true;

	SEXY_ALLOC_INFO& info = gSexyAllocMap[addr];
	strncpy(info.file, fname, sizeof(info.file) - 1);
	info.line = lnum;
	info.size = asize;
}

void SexyMemRemoveTrack(void* addr)
{
	if (!gSexyAllocMapValid)
		return;

	AutoCrit aCrit(gSexyAllocMap.mCrit);
	SexyAllocMap::iterator anItr = gSexyAllocMap.find(addr);
	if (anItr != gSexyAllocMap.end())
		gSexyAllocMap.erase(anItr);
}

void SexyMemRandomize(void* addr, int asize)
{
	if (gMemRandTablePos == -1)
	{
		for (int i = 0; i < (int)sizeof(gMemRandTable); ++i)
			gMemRandTable[i] = rand();
		gMemRandTablePos = 0;
	}

	bool doZeroStretch = false;
	char* ptr = (char*)addr;
	for (int i = 0; i < asize; ++i)
	{
		if (asize % 4 == 0)
		{
			gMemRandTablePos = (gMemRandTablePos + 1) % (int)sizeof(gMemRandTable);
			if (gMemRandTable[gMemRandTablePos] % 2 == 0)
				ptr[i] = 0;
			else
			{
				gMemRandTablePos = (gMemRandTablePos + 1) % (int)sizeof(gMemRandTable);
				ptr[i] = gMemRandTable[gMemRandTablePos];
			}
			gMemRandTablePos = (gMemRandTablePos + 1) % (int)sizeof(gMemRandTable);
			doZeroStretch = gMemRandTable[gMemRandTablePos] % 4 == 0;
		}
		else
		{
			if (!doZeroStretch && (gMemRandTablePos = (gMemRandTablePos + 1) % (int)sizeof(gMemRandTable), gMemRandTable[gMemRandTablePos] % 2))
			{
				gMemRandTablePos = (gMemRandTablePos + 1) % (int)sizeof(gMemRandTable);
				ptr[i] = gMemRandTable[gMemRandTablePos];
			}
			else
				ptr[i] = 0;
		}
	}
}

void SexyDumpUnfreed()
{
	if (!gSexyAllocMapValid)
		return;

	AutoCrit aCrit(gSexyAllocMap.mCrit);
	SexyAllocMap::iterator i;
	int totalSize = 0;
	char buf[8192];

	std::string aPath = "mem_leaks.txt";
	FILE* f = fopen(aPath.c_str(), "wt");
	if (!f)
		return;

	time_t aTime = time(NULL);
	sprintf(buf, "Memory Leak Report for %s\n", asctime(localtime(&aTime)));
	fprintf(f, "%s", buf);
	OutputDebugStrF("\n");
	OutputDebugStrF(buf);
	for (i = gSexyAllocMap.begin(); i != gSexyAllocMap.end(); i++)
	{
		sprintf(buf, "%s(%d) : Leak %d byte%s\n", i->second.file, i->second.line, i->second.size, i->second.size > 1 ? "s" : "");
		OutputDebugStrF(buf);
		fprintf(f, "%s", buf);
		totalSize += i->second.size;
	}

	sprintf(buf, "-----------------------------------------------------------\n");
	fprintf(f, "%s", buf);
	OutputDebugStrF(buf);
	sprintf(buf, "Total Unfreed: %d bytes (%dKB)\n\n", totalSize, totalSize / 1024);
	OutputDebugStrF(buf);
	fprintf(f, "%s", buf);
	fclose(f);
}
