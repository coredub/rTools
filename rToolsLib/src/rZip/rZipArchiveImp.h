#pragma once

#include "rZip/rZip.h"

namespace rzip
{
	class ZipArchiveWorker;

	class ZipArchiveImp final 
		: public IZipArchive
	{
		std::shared_ptr<ZipArchiveWorker> _zip;

	public:
		~ZipArchiveImp() = default;
		ZipArchiveImp(std::shared_ptr<ZipArchiveWorker> zip);

		bool                      add   (std::string_view name, rstreams::SharedStream inputStream, const ZipEntryParams& params) override;
		bool                      change(std::string_view name, rstreams::SharedStream inputStream, const ZipEntryParams& params) override;
		SharedZipFileStream       open  (std::string_view name, std::string_view decryptPass) const override;
		bool                      save(rtools::ProgressCallback progressCallback) override;
		ui64                      files_count() const override;
		ui64                      index(std::string_view name) const override;
		std::string               file_name(ui64 index) const override;
		std::vector<std::string>  file_names() const override;
		int                       is_compressed_entry(ui64 index) const override;
		int                       is_compressed_entry(std::string_view name) const override;

		bool OpenArchive(std::string_view filename);
		bool OpenArchive(std::string_view filename, const uint8_t zipSignature[4]);
		bool OpenArchive(rstreams::SharedStream stream);
	};
}
