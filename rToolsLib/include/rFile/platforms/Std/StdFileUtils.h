#pragma once

#include "types.h"

#include <string>
#include <filesystem>

namespace rfile::rstd
{
	struct StdFileUtils final
	{
		static auto ReadAllText  (const std::string& path) -> std::string;
		static auto ReadAllBytes (const std::string& path) -> rtools::ByteVector;
		static auto RemoveFile   (const std::filesystem::path& path) -> bool;
		static auto RemoveFile   (const std::string& path) -> bool;
		static auto DoesFileExist(const std::filesystem::path& path) -> bool;
		static auto DoesFileExist(const std::string& path) -> bool;
		static auto DoesDirExist (const std::filesystem::path& path) -> bool;
		static auto DoesDirExist (const std::string& path) -> bool;
		static auto CreateDir    (const std::string& path) -> bool;
		static auto RemoveDir    (const std::filesystem::path& path) -> bool;
		static auto RemoveDir    (const std::string& path) -> bool;
		static auto IsDir        (const std::filesystem::path& path) -> bool;
		static auto IsDir        (const std::string& path) -> bool;
		static auto IsFile       (const std::filesystem::path& path) -> bool;
		static auto IsFile       (const std::string& path) -> bool;
		static auto ListDir      (const std::string& path) -> std::vector<std::string>;
		static auto FreeSpace    (std::filesystem::path path)->ui64;
		static auto FreeSpace    (const std::string& path) -> ui64;
		static auto FileSize     (const std::string& path) -> i64;
		static auto CleanDir     (const std::filesystem::path& dirPath) -> bool;
	};
}