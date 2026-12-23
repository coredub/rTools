#pragma once

#include <cstdint>
#include <vector>
#include <functional>


using i8   = std::int8_t;
using u8   = std::uint8_t;
using i16  = std::int16_t;
using ui16 = std::uint16_t;
using i32  = std::int32_t;
using ui32 = std::uint32_t;
using i64  = std::int64_t;
using ui64 = std::uint64_t;

#define COPYABLE(T)        \
	T(const T&) = default; \
	T& operator=(const T&) = default

#define NONCOPYABLE(T)    \
	T(const T&) = delete; \
	void operator=(const T&) = delete

#define NONMOVABLE(T) \
	T(T&&) = delete;  \
	void operator=(T&&) = delete

#define MAKE_SCOPED(x, y)  x::MakeScoped(::alloca(x::size_of()), y);

namespace rtools
{
	using ByteVector       = std::vector<u8>;
	using ProgressCallback = std::function<void(float)>;
}
