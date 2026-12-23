#pragma once

#include "rStream/iStream.h"

namespace rstreams
{
	using UniqueVectorStream = mem::UniqueMaker4Impl<struct UniqueVectorStreamTag, IStream, rtools::ByteVector>;
	using SharedVectorStream = mem::SharedMaker4Impl<struct SharedVectorStreamTag, IStream, rtools::ByteVector>;
}
