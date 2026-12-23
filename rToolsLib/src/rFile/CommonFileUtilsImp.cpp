#include "rFile/CommonFileUtils.h"

#include <cassert>
#include "Expects_Ensures.h" // with assert()

using namespace rfile;

std::expected<NonNullSharedFile, std::string> 
CommonFileUtils::MakeTemporaryFile(rutil::NonNullSharedTempDir tempDir) noexcept
{
	auto tempFile = tempDir->MakeTemporaryFile();
	EXPECTS(tempFile,
	        std::unexpected("CommonFileUtils::MakeTemporaryFile(): !tempFile = tempDir->MakeTemporaryFile()"));

	return *mem::ToNonNullShared(std::move(tempFile));
}
