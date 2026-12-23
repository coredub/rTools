#pragma once

#include "rZip/rZipSourceBase.h"

namespace rzip
{
	class ZipSourceStreamed final 
		: public ZipSourceBase
	{
		rstreams::SharedStream  _stream;

	public:
		~ZipSourceStreamed();
		ZipSourceStreamed() = default;

		void close() override;
		bool open4Read() override;
		bool open4Write() override;
		void seek2Start() override;
		bool opened() override;

		bool open(rstreams::SharedStream stream, bool isReadMode);

	private:
		static i64 ReadCallback (void* userData, void* data, ui64 len, zip_source_cmd cmd);
		static i64 WriteCallback(void* userData, void* data, ui64 len, zip_source_cmd cmd);

		static i64 seek(rstreams::IStream* stream, i64 offset, int whence);
	};
}
