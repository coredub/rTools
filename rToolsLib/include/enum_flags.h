#pragma once

#include <cstdint>

#define ENUM_CLASS_FLAGS( EnumType, IntegerType ) \
	inline bool     operator !  (EnumType  value)             { return bool    ( ! IntegerType(value) ); } \
	inline EnumType operator ~  (EnumType  value)             { return EnumType( ~ IntegerType(value) ); } \
	inline EnumType operator |  (EnumType  lhs, EnumType rhs) { return EnumType( IntegerType(lhs) | IntegerType(rhs) ); } \
	inline EnumType operator &  (EnumType  lhs, EnumType rhs) { return EnumType( IntegerType(lhs) & IntegerType(rhs) ); } \
	inline EnumType operator ^  (EnumType  lhs, EnumType rhs) { return EnumType( IntegerType(lhs) ^ IntegerType(rhs) ); } \
	inline EnumType operator |= (EnumType& lhs, EnumType rhs) { return lhs = lhs | rhs; } \
	inline EnumType operator &= (EnumType& lhs, EnumType rhs) { return lhs = lhs & rhs; } \
	inline EnumType operator ^= (EnumType& lhs, EnumType rhs) { return lhs = lhs ^ rhs; }

namespace rutil
{
	template <typename EnumType>
	struct EnumFlags final
	{
		static bool     HasFlag   ( EnumType value,  EnumType flags ) { return ( value & flags ) == flags; }
		static bool     HasAnyFlag( EnumType value,  EnumType flags ) { return ( value & flags ) != EnumType( 0 ); }
		static EnumType SetFlag   ( EnumType& value, EnumType flags ) { return value = ( value | flags ); }
		static EnumType UnsetFlag ( EnumType& value, EnumType flags ) { return value = ( value & ( ~( flags ) ) ); }
		static EnumType ToggleFlag( EnumType& value, EnumType flags ) { return value = ( value ^ flags ); }
	};
}