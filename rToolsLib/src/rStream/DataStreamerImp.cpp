#include "rStream/DataStreamer.h"
#include "rStream/StreamUtils.h"

using namespace rstreams;
using SU   = rstreams::StreamUtils;

auto DataStreamer::operator<<(const std::string& value) noexcept -> DataStreamer&
{
	early_return(_error, *this);

	_error = !SU::WriteString(_stream, value);
	return *this;
}

auto DataStreamer::operator<<(const rtools::ByteVector& value) noexcept -> DataStreamer&
{
	early_return(_error, *this);

	_error = !SU::WriteVector(_stream, value);
	return *this;
}

auto DataStreamer::operator>>(std::string& value) noexcept -> DataStreamer&
{
	early_return(_error, *this);

	_error = !SU::ReadString(_stream, value);
	return *this;
}

auto DataStreamer::operator>>(rtools::ByteVector& value) noexcept -> DataStreamer&
{
	early_return(_error, *this);

	_error = !SU::ReadVector(_stream, value);
	return *this;
}

auto DataStreamer::seek(ui64 pos) noexcept -> bool
{
	early_return(_error, false);

	_error = !_stream.seek(pos);
	return !_error;
}
