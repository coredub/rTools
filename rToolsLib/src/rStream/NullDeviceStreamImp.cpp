#include "NullDeviceStreamImp.h"

#include <new>

using namespace rstreams;

constexpr inline auto _alignof_NullDeviceStreamImp = alignof(NullDeviceStreamImp);
constexpr inline auto _size_of_NullDeviceStreamImp = sizeof(NullDeviceStreamImp);

template<>
auto AutoNullDeviceStream::Make() noexcept -> AutoStream
{
	Validate<NullDeviceStreamImp>();

	return AutoStream(::new(&_space) NullDeviceStreamImp());
}

template<>
auto SharedNullDeviceStream::Make() noexcept -> SharedStream
{
	return std::make_shared<NullDeviceStreamImp>();
}
