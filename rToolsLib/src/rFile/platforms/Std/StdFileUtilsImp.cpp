#include "rFile/platforms/Std/StdFileUtils.h"
#include "rFile/iFile.h"
#include "rFile/platforms/Std/StdFile.hpp"
#include "rStream/StreamUtils.h"

#include "common.h"

#include "WinUtils/WinUtils.h"

#include "early_return.h"

#include <cstdio>
#include <utility>


using namespace rstreams;
using namespace rfile;
using namespace rfile::rstd;

using SU     = rstreams::StreamUtils;
using WU     = rtools::WinUtils;
using Params = rfile::OpenParams;

namespace fs = std::filesystem;

//std::string ReadAllText1(const std::string& path)
//{
//	std::ifstream file(path);
//	return std::string((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
//}

//std::string ReadAllText2(const std::string& path)
//{
//	std::ifstream file(path);
//	auto ss = std::ostringstream{};
//	     ss << file.rdbuf();
//	return ss.str();
//}

auto StdFileUtils::ReadAllText(const std::string& path) -> std::string
{
	auto const autoFile = AutoStdFile{}.Make(Params{}.Name(WU::ToWideString(path)));
	early_return(!autoFile, {});

	return SU::ReadAllText( *autoFile );
}

auto StdFileUtils::ReadAllBytes(const std::string& path) -> rtools::ByteVector
{
	auto const autoFile = AutoStdFile{}.Make(Params{}.Name(WU::ToWideString(path)));
	early_return(!autoFile, {});

	return SU::ReadAllBytes( *autoFile );
}

auto StdFileUtils::RemoveFile(const std::filesystem::path& path) -> bool
{
	return fs::remove(path);
}

auto StdFileUtils::RemoveFile(const std::string& path) -> bool
{
	return RemoveFile(fs::path{ path });
}

auto StdFileUtils::DoesFileExist(const std::filesystem::path& path) -> bool
{
	return fs::exists( path ) && fs::is_regular_file( path );
}

auto StdFileUtils::DoesFileExist(const std::string& path) -> bool
{
	return DoesFileExist(fs::path{ path });
}

auto StdFileUtils::DoesDirExist(const std::filesystem::path& path) -> bool
{
	return fs::exists(path) && fs::is_directory(path);
}

auto StdFileUtils::DoesDirExist(const std::string& path) -> bool
{
	return DoesDirExist(fs::path{ path });
}

auto StdFileUtils::CreateDir(const std::string& path) -> bool
{
	early_return(DoesDirExist(path), false);

	return fs::create_directory( path );
}

auto StdFileUtils::RemoveDir(const std::filesystem::path& path) -> bool
try
{
	if (!StdFileUtils::DoesDirExist(path))
		return false;

	return fs::remove(path);
}
catch(...)
{
	return false;
}

auto StdFileUtils::RemoveDir(const std::string& path) -> bool
{
	return RemoveDir(fs::path{ path });
}

auto StdFileUtils::IsDir(const std::filesystem::path& path) -> bool
{
	return fs::is_directory(path);
}

auto StdFileUtils::IsDir(const std::string& path) -> bool
{
	return IsDir(fs::path{ path });
}

auto StdFileUtils::IsFile(const std::filesystem::path& path) -> bool
{
	return fs::is_regular_file(path);
}
auto StdFileUtils::IsFile(const std::string& path) -> bool
{
	return IsFile(fs::path{ path });
}

auto StdFileUtils::ListDir(const std::string& path) -> std::vector<std::string>
{
	early_return(!IsDir(path), {});

	std::vector<std::string> entries;

	for (const auto& entry : std::filesystem::directory_iterator(path))
	{
		entries.push_back(entry.path().string());
	}

	return entries;
}

auto StdFileUtils::FreeSpace(const std::string& path) -> ui64
{
	return FreeSpace(fs::path{ path });
}

auto StdFileUtils::FreeSpace(fs::path path) -> ui64
{
	if (!path.has_root_path())
		path = fs::current_path();

	fs::space_info devInfo = fs::space(path);

	return as<ui64>(devInfo.free);
}

auto StdFileUtils::FileSize(const std::string& path) -> i64
{
	auto const autoFile = AutoStdFile{}.Make(Params{}.Name(WU::ToWideString(path)));
	early_return(!autoFile, -1ll);

	return as<i64>(autoFile->size());
}

auto StdFileUtils::CleanDir(const std::filesystem::path& dirPath) -> bool
try
{
	auto result = true;

	for (const auto& dir_entry : fs::directory_iterator{ dirPath })
	{
		if (!fs::remove(dir_entry.path()))
			result &= false;
	}

	return result;
}
catch(...)
{
	return false;
}
