#pragma once

#include "rutil/ITempDir.h"

#include <string>
#include <filesystem>

namespace rutil
{
	class TempDirImpl final 
		: public ITempDir
	{
		ui64                   _counter{ 0 };
		std::filesystem::path  _root_path;

	public:
		~TempDirImpl() override;
		explicit TempDirImpl(const std::filesystem::path& path) noexcept;

		rAPI auto MakeTemporaryFile() noexcept -> rfile::SharedFile override;

	private:
		auto GenerateUniquePath() -> std::filesystem::path;
	};
}
