#include "MemoryStreamImp.h"
#include "rStream/MemoryStream.h"
#include "rStream/VectorStream.h"
#include "common.h"

#include <new>

using namespace rstreams;

template<>
auto UniqueMemoryStreamMaker::Make() noexcept -> UniqueStream
{
	return std::make_unique<MemoryStreamImp>();
}

template<>
auto SharedMemoryStreamMaker::Make() noexcept -> SharedStream
{
	return std::make_shared<MemoryStreamImp>();
}

constexpr inline auto __alignof_MemoryStreamImp = alignof(MemoryStreamImp);
constexpr inline auto __size_of_MemoryStreamImp = sizeof(MemoryStreamImp);

template<> 
auto AutoMemoryStream::Make() noexcept -> AutoStream
{
	Validate<MemoryStreamImp>();

	return AutoStream( ::new(&_space) MemoryStreamImp );
}


MemoryStreamImp::~MemoryStreamImp()
{
	_stream.reset();
}

MemoryStreamImp::MemoryStreamImp() noexcept
{
	_stream = UniqueVectorStream::Make(FWD(_dataVector));
}
