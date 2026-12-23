#pragma once

#include "types.h"

#include <string>

namespace rfile::rwin::WinFileUtils
{
	auto ReadAllText  ( const std::string& path) noexcept -> std::string;
	auto ReadAllBytes ( const std::string& path) noexcept -> rtools::ByteVector;
	auto RemoveFile   ( const std::string& path) noexcept -> bool;
	auto DoesFileExist( const std::string& path) noexcept -> bool;
	auto DoesFileExist(const std::wstring& path) noexcept -> bool;
	auto DoesDirExist ( const std::string& path) noexcept -> bool;
	auto DoesDirExist (const std::wstring& path) noexcept -> bool;
	auto CreateDir    ( const std::string& path) noexcept -> bool;
	auto RemoveDir    ( const std::string& path) noexcept -> bool;
	auto RemoveDir    (const std::wstring& path) noexcept -> bool;
	auto FileSize     (const std::string& path) noexcept -> i64;
	auto Rename       (const std::string& path, const std::string& newpath) noexcept -> bool;
	auto MakeUniqueFilePath() noexcept -> std::wstring;
}