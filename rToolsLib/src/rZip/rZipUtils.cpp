#include "rZip/rZipUtils.h"
#include "rStream/NullDeviceStream.h"
#include "rstream/StreamUtils.h"

#include "mem/non_null_shared.h"

#include <cassert>

#include "early_return.h"
#include "Expects_Ensures.h" // with assert()


using namespace rzip;
using SU = rstreams::StreamUtils;
using rstreams::AutoNullDeviceStream;

auto ZipUtils::OpenZipStream(rzip::NonNullSharedZipArchive zip,
                             std::string_view fileName, 
                             std::string_view passWord) noexcept -> std::expected<rstreams::NonNullSharedStream, std::string>
{
	auto zipFileExpected = mem::ToNonNullShared(zip->open(fileName, passWord));
	EXPECTS(zipFileExpected,
	        std::unexpected("ZipUtils::OpenZipStream(): !zipFileExpected"));

	auto nNullZipFile = move(*zipFileExpected);

	return rzip::ToNonNullSharedStream(nNullZipFile);
}

auto ZipUtils::OpenZipFile(rzip::NonNullSharedZipArchive zip,
                           std::string_view fileName, std::string_view passWord) noexcept -> std::expected<rfile::NonNullSharedFile, std::string>
{
	auto zipFileExpected = mem::ToNonNullShared(zip->open(fileName, passWord));
	EXPECTS(zipFileExpected,
	        std::unexpected("ZipUtils::OpenZipFile(): !zipFileExpected"));

	auto nNullZipFile = move(*zipFileExpected);

	return rzip::ToNonNullSharedFile(nNullZipFile);
}

bool ZipUtils::CopyZipStream(NonNullSharedZipFileStream zipStream, ui64 offset, ui64 size,
                             rstreams::NonNullSharedStream output, ui64 copyBufferSize) noexcept
{
	auto const precondition = true
		&& size != 0
		&& copyBufferSize != 0;

	early_return(!precondition, false);

	auto result         = false;
	auto nNullZipStream = rzip::ToNonNullSharedStream(zipStream);

	auto const is_compressed_zip_entry = zipStream->is_compressed();

	if (!is_compressed_zip_entry)
		result = SU::CopyStream(nNullZipStream, offset, size, output, copyBufferSize);
	else
	{
		if (offset != 0)
		{
			auto const streamNul = AutoNullDeviceStream().Make();

			result = SU::CopyStreamNoSeek(nNullZipStream, offset, *mem::MakeNonNullPaleShared(streamNul.get()), copyBufferSize);
			early_return(!result, false);
		}

		result = SU::CopyStreamNoSeek(nNullZipStream, size, output, copyBufferSize);
	}

	return result;
}

bool ZipUtils::DeleteZipStream(rzip::NonNullSharedZipArchive zip, std::string_view fileName) noexcept
{
	return    zip->change(fileName, {}, {})
	       && zip->save(nullptr);
}
