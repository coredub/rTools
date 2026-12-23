#pragma once

#include "rStream/iStream.h"

#include <memory>
#include <string>

#include <zip.h>

namespace rzip
{
	class ZipSourceBase
	{
	protected:
		std::unique_ptr<zip_source_t, void (*)(zip_source_t*)>  _zipSource{nullptr, nullptr};
		size_t                                                  _pos{0};
		zip_error_t                                             _zipError;
		std::string                                             _strZipError;

	public:
		static std::unique_ptr<ZipSourceBase>  MakeUnique(std::string_view fileName, bool isReadMode = true);
		static std::unique_ptr<ZipSourceBase>  MakeUnique(std::string_view fileName, const u8 zipSignature[4], bool isReadMode = true);
		static std::unique_ptr<ZipSourceBase>  MakeUnique(rstreams::SharedStream stream, bool isReadMode = true);

		virtual ~ZipSourceBase() = default;
		ZipSourceBase() = default;

		virtual void        close() = 0;
		virtual bool        open4Read() = 0;
		virtual bool        open4Write() = 0;
		virtual void        seek2Start() = 0;
		virtual auto        opened() -> bool = 0;
		virtual auto        hasError() -> bool { return !(_zipError.zip_err == 0 && _zipError.sys_err == 0); }

		void                detach();
		zip_source_t*       handle() const;
		const zip_error_t*  ZipError() const;
	};

	using SharedZipSource = std::shared_ptr<ZipSourceBase>;
}
