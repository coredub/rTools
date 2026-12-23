#pragma once

#include "rZip/rZipSourceBase.h"

namespace rzip
{
	class ZipSourceLayered final 
		: public ZipSourceBase
	{
		zip_source_t*  _baseZipSource{nullptr};
		std::string    _fileName;
		u8             _zipSignature   [4]{0x50, 0x4B, 0x03, 0x04};
		u8             _customSignature[4]{0x50, 0x4B, 0x03, 0x04};

	public:
		~ZipSourceLayered();
		ZipSourceLayered() = default;

		void close() override;
		bool open4Read() override;
		bool open4Write() override;
		void seek2Start() override {};
		bool opened() override;

		bool open(std::string_view fileName, bool isReadMode);
		bool open(std::string_view fileName, const u8 zipSignature[4], bool isReadMode);

	private:
		static i64 callback(void* userData, void* data, ui64 len, zip_source_cmd cmd);

		bool open();
	};
}
