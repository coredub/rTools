#pragma once

#include <zip.h>
#include "rStream/iStream.h"

namespace rzip
{
	class ZipEntry;

	class ZipEntryReadStreamImp final 
		: public rstreams::IStream
	{
		std::unique_ptr<ZipEntry>  _zipEntry;
		zip_stat_t                 _stat;
		ui64                       _pos{0};

	public:
		~ZipEntryReadStreamImp() override;
		ZipEntryReadStreamImp(zip_file_t* zipfile, zip_stat_t stat);

		static auto Make(zip_file_t* zipfile, zip_stat_t zipEntryStat) -> rstreams::SharedStream;

		ui64     size() const noexcept override;
		ui64     pos() const noexcept override  { return _pos; }
		bool     seek(ui64 offset) noexcept override;
		i64      read(std::span<u8> data) noexcept override;
		i64      write(std::span<u8 const> data) noexcept override;

		bool     opened() const noexcept;
	};
}
