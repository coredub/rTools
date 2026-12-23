#pragma once

#include "rZip/rZip.h"
#include "rZip/IZipEntryWatcherDelegate.h"

#include <string>

namespace rzip
{
	class ZipArchiveWorker;

	class ZipEntryReadStream final 
		: public rzip::IZipFileStream
	{
		rstreams::SharedStream             _stream;
		ui64                               _pos{0};

		std::shared_ptr<ZipArchiveWorker>  _zip;
		SharedZipEntryWatcherDelegate      _watcher;

		std::string                        _name;
		std::string                        _decrypt_pass;

	public:
		~ZipEntryReadStream() override;
		ZipEntryReadStream(std::string_view name, std::string_view decrypt_pass,
		                   rstreams::SharedStream stream, 
		                   std::shared_ptr<ZipArchiveWorker> zip_worker);

		static auto make(std::string_view name, std::string_view decrypt_pass,
		                 rstreams::SharedStream stream, std::shared_ptr<ZipArchiveWorker> zip_worker) -> rzip::SharedZipFileStream;

		ui64          size() const noexcept override               { return _stream->size(); }
		ui64          pos() const noexcept override                { return _stream->pos(); }
		bool          seek(ui64 offset) noexcept override          { return _stream->seek(offset); }
		i64           read(std::span<u8> data) noexcept override   { return _stream->read(data); }
		i64           write(std::span<u8 const> data) noexcept override;

		rAPI
		std::wstring  file_name()     const noexcept override;
		rAPI bool     is_compressed() const noexcept override;

		void          before_save();
		void          after_save();
	};
}