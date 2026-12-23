#pragma once

#include "rStream/iStream.h"

namespace rstreams
{
	using SharedSubStream = mem::SharedMaker4Impl<struct SharedSubStreamTag, IStream, NonNullSharedStream, ui64, ui64>;

	constexpr inline auto alignof_SubStreamImp = 8Ui64;
	constexpr inline auto size_of_SubStreamImp = 48Ui64;

	using AutoSubStream   = mem::StackSpaceStorage4Impl<struct ScoupExitStreamTag, IStream,
	                                                    alignof_SubStreamImp, size_of_SubStreamImp, 
	                                                    NonNullSharedStream, ui64, ui64>;
}