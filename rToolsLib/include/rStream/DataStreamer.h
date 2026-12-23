#pragma once

#include "rStream/iStream.h"

#include "common.h"
#include "early_return.h"

#include <type_traits>

namespace rstreams
{
	class DataStreamer final
	{
		IStream&  _stream;
		bool      _error{false};

	public:
		explicit DataStreamer(IStream & stream) : _stream(stream) {}

		DataStreamer() = delete;
		NONCOPYABLE(DataStreamer);
		NONMOVABLE(DataStreamer);

		template<typename T>
		auto operator<<(const T& value) noexcept -> DataStreamer&;
		auto operator<<(const std::string& value) noexcept -> DataStreamer&;
		auto operator<<(const rtools::ByteVector& value) noexcept -> DataStreamer&;

		template<typename T>
		auto operator>>(T& value) noexcept -> DataStreamer&;
		auto operator>>(std::string& value) noexcept -> DataStreamer&;
		auto operator>>(rtools::ByteVector& value) noexcept -> DataStreamer&;

		auto seek(ui64 pos) noexcept  -> bool;

		auto pos()   const noexcept -> ui64 { return _stream.pos(); };
		auto error() const noexcept -> bool { return _error; };
	};

	template<typename T>
	inline auto DataStreamer::operator<<(const T& value) noexcept -> DataStreamer&
	{
		static_assert(std::is_scalar_v<T>, "only scalar values");

		early_return(_error, *this);

		i64 nBytes = as<i64>(sizeof(T));
		_error = (nBytes != _stream.write(asBytesSpanConst(value)));
		return *this;
	}

	template<typename T>
	inline auto DataStreamer::operator>>(T& value) noexcept -> DataStreamer&
	{
		static_assert(std::is_scalar_v<T>, "only scalar values");

		early_return(_error, *this);

		i64 nBytes = as<i64>(sizeof(T));
		_error = (nBytes != _stream.read(asBytesSpan(value)));
		return *this;
	}
}
