#pragma once

#include "rStream/iStream.h"
#include "common.h"
#include "early_return.h"

#include <string>
#include <type_traits>

namespace rstreams
{
	struct StreamUtils final
	{
		static auto IsEOF    (IStream& stream) noexcept -> bool;
		static auto SeekBegin(IStream& stream) noexcept -> bool;
		static auto SeekEnd  (IStream& stream) noexcept -> bool;

		static auto ReadAllText (IStream& stream) noexcept -> std::string;
		static auto ReadAllBytes(IStream& stream) noexcept -> rtools::ByteVector;
		static auto WriteString(IStream& stream, const std::string& s) noexcept -> bool;
		static auto WriteStringData(IStream& stream, const std::string& s) noexcept -> bool;
		template<typename T>
		static auto WriteVector(IStream& stream, const std::vector<T>& vec) noexcept -> bool;
		template<typename T>
		static auto WriteVectorData(const std::vector<T>& vec, IStream& output) noexcept -> bool;
		static auto ReadString(IStream& stream, std::string& outputString) noexcept -> bool;
		static auto ReadStringData(IStream & stream, ui64 size, std::string& outputString) noexcept -> bool;
		template<typename T>
		static auto ReadVector(IStream& stream, std::vector<T>& vec) noexcept -> bool;
		template<typename T>
		static auto ReadVectorData(IStream& stream, ui64 size, std::vector<T>& vec) noexcept -> bool;
		template <typename T>
		static auto ReadValue(IStream& stream, const T& defaultValue, T& Value) noexcept -> bool;

		static auto CopyStream(NonNullSharedStream instream, ui64 offset, ui64 size,
		                       NonNullSharedStream stream, ui64 bufferSize = 1024 * 1024) noexcept -> bool;
		static auto CopyStreamNoSeek(NonNullSharedStream instream, ui64 size,
		                             NonNullSharedStream stream, ui64 bufferSize = 1024 * 1024) noexcept -> bool;
	};

	inline auto StreamUtils::IsEOF    (IStream& stream) noexcept -> bool { return stream.pos( ) >= stream.size( ); }
	inline auto StreamUtils::SeekBegin(IStream& stream) noexcept -> bool { return stream.seek( 0 ); }
	inline auto StreamUtils::SeekEnd  (IStream& stream) noexcept -> bool { return stream.seek( stream.size( ) ); }

	template<typename T>
	inline auto StreamUtils::WriteVector(IStream& stream, const std::vector<T>& vec) noexcept -> bool
	{
		static_assert(std::is_scalar_v<T>, "T must be scalar");

		auto const nBytes = as<ui64>(vec.size( ) * sizeof(T));
		auto const nWrite = stream.write(asBytesSpanConst(nBytes));
		early_return(nWrite != sizeof(nBytes), false);

		return nBytes == stream.write(vec);
	}

	template<typename T>
	inline auto StreamUtils::WriteVectorData(const std::vector<T>& vec, IStream& stream) noexcept -> bool
	{
		static_assert(std::is_scalar_v<T>, "T must be scalar");

		ui64   nBytes = as<ui64>(vec.size() * sizeof(T));
		return nBytes == stream.write(vec);
	}

	template<typename T>
	inline auto StreamUtils::ReadVector(IStream& stream, std::vector<T>& vec) noexcept -> bool
	{
		static_assert(std::is_scalar_v<T>, "T must be scalar");

		ui64 nBytes{}, sizeof_T{ as<ui64>(sizeof(T)) };

		auto const   nRead = stream.read(asBytesSpan(nBytes));
		early_return(nRead != sizeof(nBytes), false);

		early_return(nBytes == 0,       true);
		early_return(nBytes < sizeof_T, false);

		ui64 nElements = nBytes / sizeof_T;

		vec.resize(nElements);

		return nBytes == stream.read(vec);
	}

	template<typename T>
	inline auto StreamUtils::ReadVectorData(IStream& stream, ui64 size, std::vector<T>& vec) noexcept -> bool
	{
		static_assert(std::is_scalar_v<T>, "T must be scalar");

		vec.resize(as<size_t>(size));

		i64    nBytes  = as<i64>(vec.size( )  * sizeof(T));
		return nBytes == stream.read(vec);
	}

	template <typename T>
	inline auto StreamUtils::ReadValue(IStream& stream, const T& defaultValue, T& value) noexcept -> bool
	{
		static_assert(std::is_scalar_v<T>, "T must be scalar");

		value = defaultValue;

		T result;

		auto const   nRead = stream.read(asBytesSpan(result));
		early_return(nRead != sizeof(T), false);

		value = result;

		return true;
	}
}
