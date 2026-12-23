#pragma once

#include "rFile/iFile.h"
#include "rutil/ITempDir.h"

namespace rfile
{
	struct CommonFileUtils final
	{
		static auto MakeTemporaryFile(rutil::NonNullSharedTempDir tempDir) noexcept -> std::expected<NonNullSharedFile, std::string>;
	};
}
