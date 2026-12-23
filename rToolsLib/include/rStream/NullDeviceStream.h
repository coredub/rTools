#pragma once

#include "rStream/iStream.h"

namespace rstreams
{
	using SharedNullDeviceStream = mem::SharedMaker4Impl<struct SharedNullDeviceStreamTag, IStream>;

	constexpr inline auto alignof_NullDeviceStreamImp = 8Ui64;
	constexpr inline auto size_of_NullDeviceStreamImp = 16Ui64;

	using AutoNullDeviceStream = mem::StackSpaceStorage4Impl<struct AutoNullDeviceStreamTag, IStream,
	                                                         alignof_NullDeviceStreamImp, size_of_NullDeviceStreamImp>;
}