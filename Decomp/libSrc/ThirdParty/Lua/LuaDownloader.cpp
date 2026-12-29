//
//  LuaDownloader.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-01.
//

#include "SexyAppFramework/Common.h"
#include "SexyAppFramework/StructuredData.h"

#include "LuaEngine/LuaDownloader.h"
#include "LuaEngine/CLuaEngine.h"
#include "LuaEngine/LMMessageRouter.h"
#include "PvZ/GameEventMgr.h"

using namespace Lua;

/////////////// Lifecycle ///////////////

LuaDownloader::LuaDownloader() : m_handler(0), m_curIndex(0), m_downloading(false), m_requestId(-1)
{
}

LuaDownloader::~LuaDownloader()
{
	if (m_handler)
	{
		gLuaEngine->RemoveScriptHandler(m_handler);
		m_handler = 0;
	}
}

/////////////// Download ///////////////

void LuaDownloader::AddFile(const DownloadInfo& i_info)
{
	m_files.push_back(i_info);
}

void LuaDownloader::Start()
{
	if (m_downloading)
		return;

	if (!m_files.empty())
	{
		m_curIndex = 0;
		m_downloading = true;
		DownloadPath(m_files[0]);
	}
	else
	{
		OnFinished();
	}
}

void LuaDownloader::Update()
{
}

void LuaDownloader::Reset()
{
	if (m_handler)
	{
		gLuaEngine->RemoveScriptHandler(m_handler);
		m_handler = 0;
	}
	m_requestId = -1;
}

void LuaDownloader::DownloadPath(const DownloadInfo& i_info)
{
	Reset();
	m_handler = i_info.m_handler;

	Sexy::StructuredData request;
	request.BeginObject();
	request.AddString("url", i_info.m_url);
	request.AddBoolean("resumable", true);
	request.AddString("targetFilePath", i_info.m_path);
	request.AddBoolean("disableIfRangeHeader", true);
	request.AddBoolean("slackCerts", true);
	request.EndObject();
	m_requestId = Sexy::NetworkServiceManager::DefaultNetworkServiceManager()->MakeRequest(&request, this, this);
}

void LuaDownloader::OnDownloadCompleted(const std::string& i_filePath)
{
	gMessageRouter->Post(&Message::DownloaderCompleted, i_filePath);
	if (++m_curIndex < m_files.size())
		DownloadPath(m_files[m_curIndex]);
	else
		OnFinished();
}

void LuaDownloader::OnDownloadFailed()
{
	Reset();
	m_downloading = false;
	m_files.clear();
	gMessageRouter->Post(&Message::DownloaderError);
}

void LuaDownloader::OnFinished()
{
	Reset();
	m_downloading = false;
	m_files.clear();
	gMessageRouter->Post(&Message::DownloaderCompletedAll);
}

/////////////// NetworkServiceListener ///////////////

void LuaDownloader::ServiceRequestCompleted(const Sexy::StructuredData* i_response, const void* i_context)
{
	if (i_context == this)
		OnDownloadFailed();
}

void LuaDownloader::ServiceRequestCompleted(ImageLib::Image*& i_image, const void* i_context)
{
	if (i_context == this)
		OnDownloadFailed();
}

void LuaDownloader::ServiceRequestCompleted(const Sexy::Buffer* i_buffer, const void* i_context)
{
	if (i_context == this)
		OnDownloadFailed();
}

void LuaDownloader::ServiceResumableRequestCompleted(const std::string& i_filePath, const void* i_context)
{
	if (i_context == this)
		OnDownloadCompleted(i_filePath);
}

void LuaDownloader::ServiceProgressUpdate(uint64 i_numBytesDownloaded, uint64 i_totalBytes, const void* i_context)
{
}

void LuaDownloader::ServiceRequestFailed(const Sexy::StructuredData* i_response, const void* i_context)
{
	if (i_context == this)
	{
		OnDownloadFailed();
		m_requestId = -1;
	}
}
