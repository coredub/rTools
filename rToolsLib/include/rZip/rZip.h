#pragma once

#include "rFile/iFile.h"
#include "common.h"

#include <string>

namespace rzip
{
	class IZipFileStream : public rfile::IFile
	{
	public:
		rAPI ~IZipFileStream() override = default;
		rAPI virtual bool is_compressed() const noexcept = 0;
	};

	using SharedZipFileStream        = std::shared_ptr<IZipFileStream>;
	using NonNullSharedZipFileStream = mem::non_null_shared<IZipFileStream>;

	inline rstreams::NonNullSharedStream ToNonNullSharedStream(NonNullSharedZipFileStream zipStream)
	{
		return mem::ConvertNonNullShared<rstreams::IStream>(zipStream);
	}

	inline rfile::NonNullSharedFile ToNonNullSharedFile(NonNullSharedZipFileStream zipStream)
	{
		return mem::ConvertNonNullShared<rfile::IFile>(zipStream);
	}

	struct ZipEntryParams
	{
		bool               compress{ false };
		uint32_t           compressLevel{ 0 };
		std::string_view   password;

		ZipEntryParams&&   Compress()                      && { compress = true; compressLevel = 6;  return std::move(*this); }
		ZipEntryParams&&   CompressLevel(unsigned level)   && { compressLevel = as<uint32_t>(level); return std::move(*this); }
		ZipEntryParams&&   Password(std::string_view pass) && { password = pass; return std::move(*this); }
		bool               Validate() const                   { return !(compress && compressLevel > 9); }
	};

	class IZipArchive;
	using SharedZipArchive        = std::shared_ptr<IZipArchive>;
	using NonNullSharedZipArchive = mem::non_null_shared<IZipArchive>;

	class IZipArchive
	{
	public:
		virtual ~IZipArchive() = default;

		static SharedZipArchive  make(std::string_view fileName);
		static SharedZipArchive  make(std::string_view fileName, const u8 zipSignature[4]);
		static SharedZipArchive  make(rstreams::SharedStream stream);

		virtual bool                      add   (std::string_view name, rstreams::SharedStream inputStream, const ZipEntryParams& params) = 0;
		virtual bool                      change(std::string_view name, rstreams::SharedStream inputStream, const ZipEntryParams& params) = 0;
		virtual SharedZipFileStream       open  (std::string_view name, std::string_view decryptPass) const = 0;
		virtual bool                      save(rtools::ProgressCallback progressCallback) = 0;
		virtual ui64                      files_count() const = 0;
		virtual ui64                      index(std::string_view name) const = 0;
		virtual std::string               file_name(ui64 index) const = 0;
		virtual std::vector<std::string>  file_names() const = 0;
		virtual int                       is_compressed_entry(ui64 index) const = 0;
		virtual int                       is_compressed_entry(std::string_view name) const = 0;
	};
}
