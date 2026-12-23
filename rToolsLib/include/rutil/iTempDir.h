#pragma once

#include "rFile/iFile.h"

namespace std::filesystem { class path; }

namespace rutil
{
	class ITempDir
	{
	public:
		rAPI virtual ~ITempDir() = default;
		rAPI virtual auto MakeTemporaryFile() noexcept -> rfile::SharedFile = 0;
	};

	using SharedTempDir        = std::shared_ptr<ITempDir>;
	using NonNullSharedTempDir = mem::non_null_shared<ITempDir>;

	struct TempDir final
	{
		static auto MakeShared       (const std::filesystem::path& path) noexcept -> SharedTempDir;
		static auto MakeNonNullShared(const std::filesystem::path& path) noexcept -> std::expected<NonNullSharedTempDir, std::string>;
	};
}
