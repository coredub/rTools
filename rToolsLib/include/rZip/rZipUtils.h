#pragma once

#include <rZip/rZip.h>

#include <expected>

namespace rzip
{
	struct ZipUtils
	{
		static auto OpenZipStream(rzip::NonNullSharedZipArchive zip,
		                          std::string_view fileName, std::string_view passWord) noexcept -> std::expected<rstreams::NonNullSharedStream, std::string>;
		static auto OpenZipFile(rzip::NonNullSharedZipArchive zip,
		                        std::string_view fileName, std::string_view passWord) noexcept -> std::expected<rfile::NonNullSharedFile, std::string>;

		static auto CopyZipStream(rzip::NonNullSharedZipFileStream zipStream, ui64 offset, ui64 size,
		                          rstreams::NonNullSharedStream output, ui64 copyBufferSize = 1024 * 1024 ) noexcept -> bool;
		static auto DeleteZipStream(rzip::NonNullSharedZipArchive zip, std::string_view fileName) noexcept -> bool;
	};
}
