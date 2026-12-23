#include "rFile/platforms/Win/WinFileUtils.h"
#include "rFile/platforms/Win/WinFile.hpp"

#include "common.h"

#include "rStream/StreamUtils.h"
#include "WinUtils/WinUtils.h"

#include "early_return.h"

#include <win32/file.h>

using namespace rstreams;
using namespace rfile;
using namespace rfile::rwin;

using Params = rfile::OpenParams;
using SU     = rstreams::StreamUtils;
using WU     = rtools::WinUtils;

auto WinFileUtils::ReadAllText( const std::string& path ) noexcept -> std::string
{
	auto const autoFile = AutoWinFile{}.Make(Params{}.Name(WU::ToWideString(path)));
	early_return(!autoFile, {});

	return SU::ReadAllText( *autoFile );
}

auto WinFileUtils::ReadAllBytes( const std::string& path ) noexcept -> rtools::ByteVector
{
	auto const autoFile = AutoWinFile{}.Make(Params{}.Name(WU::ToWideString(path)));
	early_return(!autoFile, {});

	return SU::ReadAllBytes( *autoFile );
}

auto WinFileUtils::RemoveFile( const std::string& path ) noexcept -> bool
{
	return ::DeleteFileA(path.c_str());
}

auto WinFileUtils::DoesFileExist(const std::string& path) noexcept -> bool
{
	return DoesFileExist(WU::ToWideString(path));
}

auto WinFileUtils::DoesFileExist( const std::wstring& path ) noexcept -> bool
{
	DWORD dwAttrib = ::GetFileAttributesW(path.c_str());

	return (  dwAttrib != INVALID_FILE_ATTRIBUTES && 
	        !(dwAttrib &  FILE_ATTRIBUTE_DIRECTORY) );
}

auto WinFileUtils::DoesDirExist(const std::string& path) noexcept -> bool
{
	return DoesDirExist(WU::ToWideString(path));
}

auto WinFileUtils::DoesDirExist( const std::wstring& path ) noexcept -> bool
{
	DWORD dwAttrib = ::GetFileAttributesW(path.c_str());

	return ( dwAttrib != INVALID_FILE_ATTRIBUTES && 
	         dwAttrib &  FILE_ATTRIBUTE_DIRECTORY );
}

auto WinFileUtils::CreateDir( const std::string& path ) noexcept -> bool
{
	early_return( DoesDirExist(path), false );

	return ::CreateDirectoryA(path.c_str(), NULL);
}

auto WinFileUtils::RemoveDir( const std::string& path ) noexcept -> bool
{
	early_return( !DoesDirExist(path), false );

	return ::RemoveDirectoryA(path.c_str());
}

auto WinFileUtils::RemoveDir(const std::wstring& path ) noexcept -> bool
{
	early_return( !DoesDirExist(path), false );

	return ::RemoveDirectoryW(path.c_str());
}

auto WinFileUtils::FileSize(const std::string& path) noexcept -> i64
{
	auto const autoFile = AutoWinFile{}.Make(Params{}.Name(WU::ToWideString(path)));
	early_return(!autoFile, -1ll);

	return as<i64>(autoFile->size());
}

auto WinFileUtils::Rename( const std::string& path, const std::string& newpath ) noexcept -> bool
{
	early_return(!DoesFileExist(path), false);

	auto const wstrPath    = WU::ToWideString(path);
	auto const wstrNewPath = WU::ToWideString(newpath);

	return ::MoveFileExW(wstrPath.c_str(), wstrNewPath.c_str(), MOVEFILE_COPY_ALLOWED);
}

auto WinFileUtils::MakeUniqueFilePath() noexcept -> std::wstring
{
	TCHAR szTempFileName  [MAX_PATH];
	TCHAR szTempPathBuffer[MAX_PATH];

	auto const   dwRetVal = ::GetTempPathW(MAX_PATH, szTempPathBuffer);
	early_return(dwRetVal > MAX_PATH || dwRetVal == 0, {});

	auto const uRetVal = ::GetTempFileNameW(szTempPathBuffer, // directory for tmp files
	                                        TEXT("DEMO"),     // temp file name prefix
	                                        0,                // create unique name
	                                        szTempFileName);  // buffer for name
	early_return(uRetVal == 0, {});

	std::wstring tempFileName(szTempFileName);

	auto const resultRemove = RemoveFile(WU::FromWideString(tempFileName));
	early_return(!resultRemove, {});

	return tempFileName;
}
