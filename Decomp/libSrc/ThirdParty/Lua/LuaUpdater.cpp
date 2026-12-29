//
//  LuaUpdater.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-01.
//

#include "SexyAppFramework/Common.h"
#include "SexyAppFramework/StructuredData.h"
#include "SexyAppFramework/drivers/app/android/JavaInterface.h"

#include "LuaEngine/LuaUpdater.h"
#include "LuaEngine/CLuaEngine.h"
#include "LuaEngine/LMMessageRouter.h"
#include "PvZ/GameEventMgr.h"
#include "PvZ/PlatformInterface.h"
#include "PvZ/DNode/DStream.h"

using namespace Lua;

static const std::string s_updateFolder = "update/";

/////////////// Lifecycle ///////////////

LuaUpdater::LuaUpdater() : m_blocked(false)
{
	gMessageRouter->Subscribe(&Message::DownloaderCompleted, Sexy::MakeDelegate(*this, &LuaUpdater::OnDownloaderCompleted));
	gMessageRouter->Subscribe(&Message::DownloaderCompletedAll, Sexy::MakeDelegate(*this, &LuaUpdater::OnDownloaderCompletedAll));
	gMessageRouter->Subscribe(&Message::DownloaderError, Sexy::MakeDelegate(*this, &LuaUpdater::OnDownloaderError));
	Init();
}

LuaUpdater::~LuaUpdater()
{
	gMessageRouter->Unsubscribe(this);
}

void LuaUpdater::Init()
{
	std::string externalDir = Android::Resources::GetExternalFilesDirectory(NULL);
	m_savePath = externalDir;
	m_fListUrl = "https://profile.pvz2ios.popcap.com.cn/new_pvz2_ios/";
	m_rsbUrl = "http://download.pvz2ios.popcap.com.cn/";
	if (m_fListUrl[m_fListUrl.size() - 1] != '/')
		m_fListUrl += "/";
	if (m_rsbUrl[m_rsbUrl.size() - 1] != '/')
		m_rsbUrl += "/";

	std::string version = "default";
	version = Sexy::StrFormat("%d", Android::Info::SysGetProductVersionCode());
	m_fListUrl += version;
	m_rsbUrl += version;
	m_fListUrl += "/";
	m_rsbUrl += "/";
}

void LuaUpdater::Update()
{
}

/////////////// Accessors ///////////////

std::string LuaUpdater::GetFListUrl()
{
	return m_fListUrl;
}

std::string LuaUpdater::GetRsbUrl()
{
	return m_rsbUrl;
}

std::string LuaUpdater::GetSavePath()
{
	return m_savePath;
}

std::string LuaUpdater::GetDLCVersion()
{
	return UserPrefs::GetString("LuaDLCVersion");
}

void LuaUpdater::SetDLCVersion(std::string& i_version)
{
	UserPrefs::SetString("LuaDLCVersion", i_version);
	UserPrefs::Synchronize();
}

void LuaUpdater::SetBlocked(bool i_blocked)
{
	m_blocked = i_blocked;
}

bool LuaUpdater::GetBlocked()
{
	return m_blocked;
}

/////////////// Update ///////////////

bool LuaUpdater::CheckUpdater()
{
	if (!CLuaEngine::GetInstance().ExecuteFile("updater.lua"))
		DownloadUpdater();
	return true;
}

void LuaUpdater::DownloadUpdater()
{
	std::string updatePath = m_savePath + s_updateFolder;
	gSexyAppBase->mFileDriver->DeleteFile(updatePath + "lua/updater.lua");
	DFinder::createDirectory(updatePath + "lua/");

	Sexy::StructuredData request;
	request.BeginObject();
	request.AddString("url", m_fListUrl + "update/lua/updater.lua");
	request.AddBoolean("resumable", true);
	request.AddString("targetFilePath", updatePath + "lua/updater.lua");
	request.AddInteger("timeout", 30);
	request.EndObject();
	Sexy::NetworkServiceManager::DefaultNetworkServiceManager()->MakeRequest(&request, this, this);
}

void LuaUpdater::StartGame()
{
	if (m_blocked)
		gLuaEngine->OnUpdateFinish();
}

void LuaUpdater::Start()
{
	m_downloader.Start();
}

void LuaUpdater::AddFile(std::string& i_url, std::string& i_path, std::string& i_md5, int i_size, int i_handler)
{
	DownloadInfo info;
	info.m_url = m_rsbUrl + i_url;
	info.m_path = m_savePath + i_path;
	info.m_md5 = i_md5;
	info.m_size = i_size;
	info.m_handler = i_handler;
	m_downloader.AddFile(info);
}

void LuaUpdater::AddFileFullURL(std::string& i_url, std::string& i_path, std::string& i_md5, int i_size, int i_handler)
{
	DownloadInfo info;
	info.m_url = i_url;
	info.m_path = m_savePath + i_path;
	info.m_md5 = i_md5;
	info.m_size = i_size;
	info.m_handler = i_handler;
	m_downloader.AddFile(info);
}

/////////////// Downloader events ///////////////

void LuaUpdater::OnDownloaderCompleted(const std::string& i_filePath)
{
	std::string fileName = i_filePath.substr(m_savePath.size());
	gLuaEngine->OnFileDownload(fileName.c_str());
}

void LuaUpdater::OnDownloaderCompletedAll()
{
	StartGame();
}

void LuaUpdater::OnDownloaderError()
{
	std::string updatePath = m_savePath + s_updateFolder;
	gSexyAppBase->mFileDriver->DeleteFile(updatePath + "lua/updater.lua");
	StartGame();
}

/////////////// NetworkServiceListener ///////////////

void LuaUpdater::ServiceRequestCompleted(const Sexy::StructuredData* i_response, const void* i_context)
{
	if (i_context == this)
		StartGame();
}

void LuaUpdater::ServiceRequestCompleted(ImageLib::Image*& i_image, const void* i_context)
{
	if (i_context == this)
		StartGame();
}

void LuaUpdater::ServiceRequestCompleted(const Sexy::Buffer* i_buffer, const void* i_context)
{
	if (i_context == this)
		StartGame();
}

void LuaUpdater::ServiceResumableRequestCompleted(const std::string& i_filePath, const void* i_context)
{
	if (i_context == this)
		CLuaEngine::GetInstance().ExecuteFile("updater.lua");
}

void LuaUpdater::ServiceProgressUpdate(uint64 i_numBytesDownloaded, uint64 i_totalBytes, const void* i_context)
{
}

void LuaUpdater::ServiceRequestFailed(const Sexy::StructuredData* i_response, const void* i_context)
{
	if (i_context == this)
		StartGame();
}
