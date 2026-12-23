#pragma once

#include "rFile/iFile.h"
#include "rZip/rZip.h"

#include <expected>

namespace rfile
{
	struct Patch
	{
		ui64               offset{0};
		rtools::ByteVector bytes;
	};

	struct ReadPatchStream final
	{
		static auto MakeShared(rstreams::NonNullSharedStream stream, const std::vector<Patch>& patches) -> rstreams::SharedStream;
		static auto MakeNonNullShared(rstreams::NonNullSharedStream stream, const std::vector<Patch>& patches) noexcept -> std::expected<rstreams::NonNullSharedStream, std::string>;
	};

	struct ReadPatchFileStream final
	{
		static auto MakeShared(NonNullSharedFile fileStream, const std::vector<Patch>& patches) -> SharedFile;
		static auto MakeNonNullShared(NonNullSharedFile fileStream, const std::vector<Patch>& patches) noexcept -> std::expected<rfile::NonNullSharedFile, std::string>;
	};

	struct ReadPatchZipFileStream final
	{
		static auto MakeShared(rzip::NonNullSharedZipFileStream zipFileStream, const std::vector<Patch>& patches) -> rzip::SharedZipFileStream;
		static auto MakeNonNullShared(rzip::NonNullSharedZipFileStream zipFileStream, const std::vector<Patch>& patches) noexcept -> std::expected<rzip::NonNullSharedZipFileStream, std::string>;
	};

	struct PatchStreamUtils final
	{
		static auto ExtractSignature(rstreams::IStream& stream,
		                             ui64 originalSignatureLen = 256, ui64 offset = 0) -> std::expected<rtools::ByteVector, std::string>;
		static auto GenerateRandomPatch(const std::vector<ui64>& offsets,
		                                ui64 originalSignatureLen = 256) -> std::vector<Patch>;
		static auto Apply(const Patch& patch, const ui64 dataPos, std::span<u8> data) -> bool;
		static auto RandomFill(Patch& patch) -> void;
	};
}