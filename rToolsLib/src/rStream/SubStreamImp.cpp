#include "SubStreamImp.h"
#include "rStream/ValidateStream.h"

#include <gsl/gsl-lite.hpp>
#include "Expects_Ensures.h"

#include "early_return.h"

#include <new>

using namespace rstreams;

using VS = rstreams::ValidateStream;

constexpr inline auto _alignof_SubStreamImp = alignof(SubStreamImp);
constexpr inline auto _size_of_SubStreamImp = sizeof(SubStreamImp);


template<>
auto AutoSubStream::Make( NonNullSharedStream && stream, ui64 && offset, ui64 && size ) noexcept -> AutoStream
{
	auto const precondition = true
		&& size != 0
		&& stream->size() >= offset + size;

	EXPECTS( precondition, nullptr );

	Validate<SubStreamImp>();

	return AutoStream(::new(&_space) SubStreamImp{ stream, offset, size });
}

template<>
auto SharedSubStream::Make( NonNullSharedStream&& stream, ui64 && offset, ui64 && size ) noexcept -> SharedStream
{
	auto const precondition = true
		&& size != 0
		&& stream->size() >= offset + size;

	EXPECTS( precondition, nullptr );

	return std::make_shared<SubStreamImp>(stream, offset, size);
}

SubStreamImp::SubStreamImp( NonNullSharedStream stream, ui64 offset, ui64 size )
	: _parentStream{ stream }
	, _offset{ offset }
	, _size{ size }
{}

auto SubStreamImp::seek( ui64 offset ) noexcept -> bool
{
	auto const subOffset = offset;

	early_return( subOffset > _size,                           false );
	early_return( _offset + subOffset > _parentStream->size(), false );

	_pos = subOffset;

	return true;
}

auto SubStreamImp::read(std::span<u8> data) noexcept -> i64
{
	EXPECTS(data.size() != 0, { -1ll });

	auto const remainingSubBytes = VS::RemainingBytes(_pos, data.size(), _size);
	early_return(!(remainingSubBytes > 0), 0ll);

	auto const remainingBytes = VS::RemainingBytes(_offset + _pos, remainingSubBytes, _parentStream->size());
	early_return(!(remainingBytes > 0), 0ll);

	early_return(!_parentStream->seek(_offset + _pos), -1ll);

	auto subspan  = data.subspan(0, remainingBytes);
	i64 readBytes = _parentStream->read(subspan);
	early_return(readBytes < 0, -1ll);

	_pos += readBytes;

	return readBytes;
}

auto SubStreamImp::write(std::span<u8 const> data) noexcept -> i64
{
	EXPECTS(data.size() != 0, { -1ll });

	auto const remainingSubBytes = VS::RemainingBytes(_pos, data.size(), _size);
	early_return(!(remainingSubBytes > 0), 0ll);

	auto const remainingBytes = VS::RemainingBytes(_offset + _pos, remainingSubBytes, _parentStream->size());
	early_return(!(remainingBytes > 0), 0ll);

	early_return(!_parentStream->seek(_offset + _pos), -1ll);

	auto const subspan = data.subspan(0, remainingBytes);
	i64 writtenBytes = _parentStream->write(subspan);
	early_return(writtenBytes < 0, -1ll);

	_pos += writtenBytes;

	return writtenBytes;
}
