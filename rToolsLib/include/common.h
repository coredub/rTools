#pragma once

#include "types.h"

#include <string>
#include <span>

//#include <stdexcept>
//#include <utility>

#include <gsl/gsl-lite.hpp>


#define  FWD(x) std::forward<decltype(x)>(x)


template<typename R, typename I>
[[nodiscard]] inline
R as(const I& param) noexcept { return static_cast<R>(param); }

template<typename I>
[[nodiscard]] inline
const u8* asBytesConst(const I* ptr) noexcept { return reinterpret_cast<const u8*>(ptr); }
//inline const u8* asBytesConst(const I* ptr) noexcept { return std::as_const<u8*>(ptr); }

template<typename I>
[[nodiscard]] inline
u8* asBytes(const I* ptr) noexcept { return const_cast<u8*>(asBytesConst(ptr)); }

template<typename I>
[[nodiscard]] inline
u8* asBytes(I* ptr) noexcept { return reinterpret_cast<u8*>(ptr); }

template<typename I>
[[nodiscard]] inline
const char* asCharsConst(const I* ptr) noexcept { return reinterpret_cast<const char*>(ptr); }

template<typename I>
[[nodiscard]] inline
char* asChars(const I* ptr) noexcept { return const_cast<char*>(asCharsConst(ptr)); }

template<class C>
[[nodiscard]] inline
std::string asString(const C& container) noexcept
{
	auto constexpr sizeOfValue = sizeof(C::value_type);
	static_assert( sizeOfValue == 1, "asString(container): !(sizeof(C::value_type) == 1)" );

	auto const nBytes = container.size() * sizeOfValue;

	return std::string(asCharsConst(container.data()), nBytes);
}

[[nodiscard]] inline
std::string as_string(std::string_view v) noexcept
{
	return { v.data(), v.size() };
}

template<typename T>
[[nodiscard]] inline
std::span<u8> asBytesSpan(const T& v) noexcept
{
	static_assert(std::is_scalar_v<T>, "only scalar values");

	return { asBytes<T>(&v), sizeof(v) };
}

template<typename T>
[[nodiscard]] inline
std::span<const u8> asBytesSpanConst(const T& v) noexcept
{
	static_assert(std::is_scalar_v<T>, "only scalar values");

	return { asBytesConst<T>(&v), sizeof(v) };
}

[[nodiscard]] inline
std::span<u8> asBytesSpan(const std::string& s) noexcept
{
	return { asBytes(s.data()), s.size() };
}

[[nodiscard]] inline
std::span<u8> asBytesSpan(std::string_view v) noexcept
{
	return { asBytes(v.data()), v.size() };
}

[[nodiscard]] inline
std::span<u8> asBytesSpan(const rtools::ByteVector& vec) noexcept
{
	return { asBytes(vec.data()), vec.size() };
}

// from facebook_momentum\io_common\gsl_utils.h

template <typename T>
[[nodiscard]] inline
std::span<T> cast_span(std::span<std::byte> bs)
{
	auto ptr = reinterpret_cast<T*>(bs.data());
	auto tsize = gsl::narrow<decltype(bs)::size_type>(sizeof(T));
	return { ptr, bs.size_bytes() / tsize };
}

template <typename T>
[[nodiscard]] inline
std::span<const T> cast_span(std::span<const std::byte> bs)
{
	auto ptr = reinterpret_cast<const T*>(bs.data());
	auto tsize = gsl::narrow<decltype(bs)::size_type>(sizeof(T));
	return { ptr, bs.size_bytes() / tsize };
}

[[nodiscard]] inline
rtools::ByteVector MakeByteVector(std::span<u8> s) noexcept
{
	return { s.data(), s.data() + s.size() };
}

[[nodiscard]] inline
std::pair<const char* const, const char* const> from_sv(std::string_view sv) noexcept
{
	return std::make_pair(sv.data(), sv.data() + sv.size());
}

[[nodiscard]] inline
std::string_view to_sv(const char* const begin, const char* const end) noexcept
{
	return std::string_view{ begin, as<std::size_t>(end - begin) };
}

[[nodiscard]] inline
std::string_view to_sv(std::span<u8> s) noexcept
{
	return std::string_view{ asChars(s.data()), s.size() };
}

template <typename C, typename E>
[[nodiscard]] inline
bool Contains(const C& container, const E& element) noexcept
{
	auto const itEnd  = std::cend(container);
	auto const itFind = std::find(std::cbegin(container), itEnd, element);

	return itFind != itEnd;
}



template <typename A, typename X = std::exception>
inline void Assert(A assertion)
{
	if( !assertion )
		throw X();
}

///\usd_from_gltf\common\common_util.h
//                       ~~~~~~~~~~~~~

template <typename Vector>
[[nodiscard]] inline
typename Vector::value_type*        GetDataOrNull(Vector& v) noexcept       { return v.empty() ? nullptr : v.data(); }

template <typename Vector>
[[nodiscard]] inline
const typename Vector::value_type*  GetDataOrNull(const Vector& v) noexcept { return v.empty() ? nullptr : v.data(); }
