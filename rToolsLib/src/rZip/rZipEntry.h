#pragma once

#include "types.h"

#include <zip.h>
#include <memory>

namespace rzip
{
	class ZipEntry final
	{
		std::unique_ptr<zip_file_t, int (*)(zip_file_t*)>  _zipFile{nullptr, nullptr};
		zip_stat_t                                         _stat;

	public:
		~ZipEntry() = default;
		ZipEntry(zip_file_t* zipfile, zip_stat_t stat);

		ui64 size()  const { return _stat.size; }
		bool seek( i64 pos, int whence );
		i64  read( void* data, ui64 length ) const;

		bool opened() const { return _zipFile != nullptr; }
	};
}