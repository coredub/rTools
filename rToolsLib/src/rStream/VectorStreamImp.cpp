#include "VectorStreamImp.h"
#include "rStream/VectorStream.h"

#include "common.h"

#include "Expects_Ensures.h" // with assert()
#include "early_return.h"

#include <cstring>
#include <cassert>

using namespace rstreams;

auto UniqueVectorStream::Make(rtools::ByteVector && byteVector) noexcept -> UniqueStream
{
	return std::make_unique<VectorStreamImp>(&byteVector);
}

auto SharedVectorStream::Make(rtools::ByteVector && byteVector) noexcept -> SharedStream
{
	return std::make_shared<VectorStreamImp>(&byteVector);
}

VectorStreamImp::VectorStreamImp(rtools::ByteVector* vector) noexcept
	: _byteVector{ vector }
{
	EXPECTS(vector);
}

i64 VectorStreamImp::read(std::span<u8> data) noexcept
{
	EXPECTS(data.size() != 0, { -1ll });

	auto const readEnd = as<i64>(std::min(_pos + data.size(), this->size()));

	i64 readSize = readEnd - _pos;
	early_return(readSize <= 0, 0ll);

	std::memcpy(data.data(), &_byteVector->data()[_pos], as<size_t>(readSize));
	_pos += readSize;

	return readSize;
}

i64 VectorStreamImp::write(std::span<u8 const> data) noexcept
{
	auto const writeSize = data.size();
	EXPECTS(writeSize != 0, { -1ll });

	auto const writeEnd = _pos + writeSize;

	if (writeEnd > this->size())
		_byteVector->resize(writeEnd);

	std::memcpy(&_byteVector->data()[_pos], data.data(), writeSize);
	_pos += writeSize;

	return i64(writeSize);
}
