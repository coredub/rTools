#pragma once

#include "rStream/NullDeviceStream.h"

namespace rstreams
{
	class NullDeviceStreamImp final
		: public IStream
	{
		ui64 _pos{};

	public:
		NullDeviceStreamImp() {}

		ui64   size() const noexcept override { return _pos; };
		ui64   pos()  const noexcept override { return _pos; };
		bool   seek(ui64 offset) noexcept override { _pos = offset; return true; }
		i64    read(std::span<u8> data) noexcept override { _pos += data.size(); return i64(data.size()); };
		i64    write(std::span<u8 const> data) noexcept override { _pos += data.size(); return i64(data.size()); };
	};
}
