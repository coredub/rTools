#include "rStream/StreamUtils.h"
#include "rStream/ValidateStream.h"
#include "rStream/ScopeStreamGuard.h"
#include "common.h"

#include "Expects_Ensures.h" // with assert()
#include "early_return.h"

#include <cassert>

using namespace rtools;
using namespace rstreams;

using VS = rstreams::ValidateStream;

auto StreamUtils::ReadAllText(IStream& stream) noexcept -> std::string
{
	//return asString(ReadAllBytes(stream));
	return as_string(to_sv(asBytesSpan(ReadAllBytes(stream))));
}

auto StreamUtils::ReadAllBytes(IStream& stream) noexcept -> ByteVector
{
	EXPECTS( VS::CheckReadStream(stream), {} );

	ScopeStreamGuard _(stream);

	SeekBegin(stream);

	auto const   streamsize = stream.size();

	ByteVector   data(stream.size());
	auto const   readed = stream.read(data);
	early_return(readed != streamsize, {});

	return data;
}

auto StreamUtils::WriteString(IStream& stream, const std::string& s) noexcept -> bool
{
	ui64 nBytes = as<ui64>(s.size());
	auto const   nWrite = stream.write(asBytesSpanConst(nBytes));
	early_return(nWrite != sizeof(nBytes), false);
	return WriteStringData(stream, s);
}

auto StreamUtils::WriteStringData(IStream& stream, const std::string& s) noexcept -> bool
{
	ui64   nBytes = as<ui64>(s.size());
	return nBytes == stream.write(asBytesSpan(s));
}

auto StreamUtils::ReadString(IStream& stream, std::string& outputString) noexcept -> bool
{
	ui64 nBytes{};
	auto const   nRead = stream.read(asBytesSpan(nBytes));
	early_return(nRead != sizeof(nBytes), false);
	return ReadStringData(stream, nBytes, outputString);
}

auto StreamUtils::ReadStringData(IStream & stream, ui64 size, std::string& outputString) noexcept -> bool
{
	EXPECTS( VS::CheckReadStream(stream), false );

	ByteVector data(as<size_t>(size));

	auto readed = stream.read(data);
	early_return(readed <= 0, false);

	outputString.resize(as<size_t>(size));

	std::copy( data.begin( ), data.end( ), outputString.begin( ) );

	return true;
}

auto StreamUtils::CopyStream(NonNullSharedStream instream, ui64 offset, ui64 size,
                             NonNullSharedStream stream, ui64 bufferSize) noexcept -> bool
{
	auto const precondition = true
		&& size != 0
		&& bufferSize != 0;

	EXPECTS(precondition, false);

	//ScopeStreamGuard _(instream); ???

	early_return(!instream->seek(offset), false);

	auto const endPos    = std::min(instream->pos() + size, instream->size());
	auto  remainingBytes = VS::RemainingBytes(instream->pos(), size, instream->size());

	early_return(remainingBytes <= 0, false);

	ByteVector buffer(std::min(size, bufferSize));

	while ( remainingBytes > 0 )
	{
		remainingBytes = as<ui64>(endPos) - instream->pos( );

		i64 const readWriteSize = std::min(as<i64>(buffer.size()), remainingBytes);
		std::span span(buffer.data(), readWriteSize);

		if (instream->read(span) != readWriteSize)  return false;
		if (stream->write(span)  != readWriteSize)  return false;

		remainingBytes -= readWriteSize;
	}

	return true;
}

auto StreamUtils::CopyStreamNoSeek(NonNullSharedStream instream,  ui64 size,
                                   NonNullSharedStream stream, ui64 bufferSize) noexcept -> bool
{
	auto const precondition = true
		&& size != 0
		&& bufferSize != 0;

	EXPECTS(precondition, false);

	auto const endPos   = std::min(instream->pos() + size, instream->size());
	auto remainingBytes = VS::RemainingBytes(instream->pos(), size, instream->size());

	early_return(remainingBytes <= 0, false);

	ByteVector buffer(std::min(size, bufferSize));

	while ( remainingBytes > 0 )
	{
		remainingBytes = as<ui64>(endPos) - instream->pos( );

		i64 const readWriteSize = std::min(as<i64>(buffer.size()), remainingBytes);
		std::span span(buffer.data(), readWriteSize);

		if (instream->read(span) != readWriteSize)  return false;
		if (stream->write(span)  != readWriteSize)  return false;

		remainingBytes -= readWriteSize;
	}

	return true;
}
