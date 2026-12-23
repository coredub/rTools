#pragma once

#include "rStream/iStream.h"

namespace rstreams
{
	using UniqueMemoryStreamMaker = mem::UniqueMaker4Impl<struct UniqueMemoryStreamTag, IStream>;
	using SharedMemoryStreamMaker = mem::SharedMaker4Impl<struct SharedMemoryStreamTag, IStream>;

	constexpr inline auto alignof_MemoryStreamImp = 8Ui64;
	constexpr inline auto size_of_MemoryStreamImp = 48Ui64;

	using AutoMemoryStream   = mem::StackSpaceStorage4Impl<struct AutoMemoryStreamTag, IStream,
	                                                       alignof_MemoryStreamImp, size_of_MemoryStreamImp>;
}