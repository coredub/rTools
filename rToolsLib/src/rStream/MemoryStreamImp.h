#pragma once

#include "rStream/iStream.h"

namespace rstreams
{
	class MemoryStreamImp final
		: public IStream
	{
		rtools::ByteVector    _dataVector;
		UniqueStream          _stream;

	public:
		~MemoryStreamImp() override;
		MemoryStreamImp() noexcept;

		ui64   size() const noexcept override                     { return _stream->size(); }
		ui64   pos()  const noexcept override                     { return _stream->pos(); };
		bool   seek(ui64 offset) noexcept override                { return _stream->seek(offset); }
		i64    read(std::span<u8> data) noexcept override         { return _stream->read(data); }
		i64    write(std::span<u8 const> data) noexcept override  { return _stream->write(data); }
	};
}
