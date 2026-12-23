#pragma once

#include "rStream/SubStream.h"

namespace rstreams
{
	class SubStreamImp final 
		: public IStream
	{
		NonNullSharedStream  _parentStream;
		ui64                 _offset{0};
		ui64                 _size{0};
		ui64                 _pos{0};

	public:
		SubStreamImp( NonNullSharedStream stream, ui64 offset, ui64 size );

		ui64   size() const noexcept override { return _size; };
		ui64   pos()  const noexcept override { return _pos;  };
		bool   seek(ui64 offset) noexcept override;
		i64    read(std::span<u8> data) noexcept override;
		i64    write(std::span<u8 const> data) noexcept override;
	};
}