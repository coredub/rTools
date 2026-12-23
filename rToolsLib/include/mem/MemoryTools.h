#pragma once

#include "common.h"

#include <type_traits>
#include <cstring>
#include <vector>
#include <string>
#include <cassert>

#include "Expects_Ensures.h" // with assert()

namespace rutil
{
	struct MemoryUtils final
	{
		template <typename T>
		inline static auto LoadScalar( T& object, u8** p ) -> void
		{
			static_assert(std::is_scalar_v<T>, "only scalar values");

			EXPECTS(p  != nullptr);
			EXPECTS(*p != nullptr);

			std::memcpy(&object, *p, sizeof(object));
			*p += sizeof( object );
		};

		inline static auto LoadString( std::string& str, size_t length, u8** p ) -> void
		{
			EXPECTS(p != nullptr);
			EXPECTS(*p != nullptr);
			EXPECTS(length != 0);

			str.assign( reinterpret_cast<char*>( *p ), length );
			*p += length;
		};

		template <typename T>
		inline static auto LoadVector( std::vector<T>& vec, size_t length, u8** p ) -> void
		{
			static_assert(std::is_scalar_v<T>, "only scalar values" );

			EXPECTS(p != nullptr);
			EXPECTS(*p != nullptr);
			EXPECTS(length != 0);

			auto* begin = reinterpret_cast<T*>( *p );
			auto* end   = begin + length;

			vec.resize( length );
			vec.assign( begin, end );

			*p += sizeof( T ) * length;
		}
	};

	class MemoryReader final
	{
		u8*  _memory = nullptr;
		ui64 _size   = 0;
		u8*  _end    = nullptr;

		using MU = rutil::MemoryUtils;

	public:
		explicit MemoryReader(const u8* memory, ui64 size) 
			: _memory(asBytes(memory))
			, _size(size)
			, _end(_memory + _size)
		{
			EXPECTS(_memory != nullptr);
			EXPECTS(_size != 0);
		}

		MemoryReader() = delete;
		NONCOPYABLE(MemoryReader);
		NONMOVABLE(MemoryReader);

		template<typename T>
		auto operator>>(T& value) noexcept -> MemoryReader&
		{
			MU::LoadScalar<T>(value, &_memory);
			ENSURES(_memory <= _end, *this);
			return *this;
		}

		auto operator>>(std::string& value) noexcept -> MemoryReader&
		{
			ui64 nSize = 0;
			operator>>(nSize);
			MU::LoadString(value, nSize, &_memory);
			ENSURES(_memory <= _end, *this);
			return *this;
		}

		auto operator>>(rtools::ByteVector& value) noexcept -> MemoryReader&
		{
			ui64 nSize = 0;
			operator>>(nSize);
			MU::LoadVector(value, nSize, &_memory);
			ENSURES(_memory <= _end, *this);
			return *this;
		}
	};
}
