#include "rZipSourceStreamed.h"
#include "rZipInternalUtils.h"

#include "common.h"

#include <cassert>

#include "early_return.h"
#include "Expects_Ensures.h" // with assert()


using namespace rzip;

std::unique_ptr<ZipSourceBase>  ZipSourceBase::MakeUnique(rstreams::SharedStream stream, bool isReadMode)
{
	early_return(stream == nullptr, nullptr);

	auto zipSource = std::make_unique<ZipSourceStreamed>();
	if (zipSource && zipSource->open(stream, isReadMode))
		return zipSource;

	return nullptr;
}

ZipSourceStreamed::~ZipSourceStreamed()
{
	_zipSource.reset(); // before _stream
	_stream.reset();
}

void ZipSourceStreamed::close()
{
	_zipSource.reset();
	_pos = 0;
}

bool ZipSourceStreamed::open(rstreams::SharedStream steram, bool isReadMode)
{
	_stream = steram;

	return isReadMode ? open4Read() 
	                  : open4Write();
}

bool ZipSourceStreamed::open4Read()
{
	assert(_stream    != nullptr && "ZipSourceStreamed::open4Read(): _stream    != nullptr");
	assert(_zipSource == nullptr && "ZipSourceStreamed::open4Read(): _zipSource == nullptr");

	auto const precondition = _stream != nullptr && _zipSource == nullptr;
	early_return(!precondition, false);

	_pos = 0;
	early_return(!_stream->seek(0), false);

	ZipInternalUtils::ZipErrorInit(&_zipError);

	zip_source_t* zipSource = ::zip_source_function_create(&ZipSourceStreamed::ReadCallback, this, &_zipError);
	early_return( zipSource == nullptr, false);

	_zipSource = {zipSource, ::zip_source_free};

	return true;
}

bool ZipSourceStreamed::open4Write()
{
	assert(_stream    != nullptr && "ZipSourceStreamed::open4Write(): _stream    != nullptr");
	assert(_zipSource == nullptr && "ZipSourceStreamed::open4Write(): _zipSource == nullptr");

	auto const precondition = _stream != nullptr && _zipSource == nullptr;
	early_return(!precondition, false);

	_pos = 0;
	early_return(!_stream->seek(0), false);

	ZipInternalUtils::ZipErrorInit(&_zipError);

	zip_source_t* zipSource = ::zip_source_function_create(&ZipSourceStreamed::WriteCallback, this, &_zipError);
	early_return( zipSource == nullptr, false);

	_zipSource = {zipSource, ::zip_source_free};

	return true;
}

void ZipSourceStreamed::seek2Start()
{
	_pos = 0;
	_stream->seek(0);
}

bool ZipSourceStreamed::opened()
{
	return _zipSource != nullptr;
}

i64 ZipSourceStreamed::ReadCallback(void* userData, void* data, ui64 len, zip_source_cmd cmd)
{
	EXPECTS(userData != nullptr, -1);

	auto* self        = reinterpret_cast<ZipSourceStreamed*>(userData);

	auto& zipError    = self->_zipError;
	auto& strZipError = self->_strZipError;

	auto*  stream     = self->_stream.get();
	assert(stream != nullptr);
	if ( !(stream != nullptr))
	{
		strZipError = "ZipSourceStreamed::ReadCallback(): stream == nullptr!";
		return -1;
	}

	auto& position = self->_pos;

	switch (cmd)
	{
	case ZIP_SOURCE_SUPPORTS:
		return ZIP_SOURCE_SUPPORTS_SEEKABLE;

	case ZIP_SOURCE_OPEN:
		return 0;

	case ZIP_SOURCE_READ:
	{
		assert(data != nullptr);
		if ( !(data != nullptr))
		{
			::zip_error_set(&zipError, ZIP_ER_OPNOTSUPP, 0);
			strZipError = ZipInternalUtils::ZipError2String(&zipError);
			return -1;
		}

		auto const readLen = stream->read(std::span(asBytes(data), len));
		return readLen;
	}

	case ZIP_SOURCE_CLOSE:
		return 0;

	case ZIP_SOURCE_SEEK:
	{
		assert(data != nullptr);
		if ( !(data != nullptr))
		{
			::zip_error_set(&zipError, ZIP_ER_OPNOTSUPP, 0);
			strZipError = ZipInternalUtils::ZipError2String(&zipError);
			return -1;
		}

		zip_source_args_seek_t* argsSeek = ZIP_SOURCE_GET_ARGS(zip_source_args_seek_t, data, len, &zipError);
		if (argsSeek == nullptr)
		{
			::zip_error_set(&zipError, ZIP_ER_SEEK, 0);
			strZipError = ZipInternalUtils::ZipError2String(&zipError);
			return -1;
		}

		auto const offset = argsSeek->offset;
		auto const whence = argsSeek->whence;

		if (seek(stream, offset, whence) < 0)
		{
			::zip_error_set(&zipError, ZIP_ER_SEEK, 0);
			strZipError = ZipInternalUtils::ZipError2String(&zipError);
			return -1;
		}

		return 0;
	}

	case ZIP_SOURCE_TELL:
	{
		position = stream->pos();
		return position;
	}

	case ZIP_SOURCE_STAT:
	{
		assert(data != nullptr);
		if ( !(data != nullptr))
		{
			::zip_error_set(&zipError, ZIP_ER_OPNOTSUPP, 0);
			strZipError = ZipInternalUtils::ZipError2String(&zipError);
			return -1;
		}

		auto* zipStat = reinterpret_cast<zip_stat_t*>(data);

		::zip_stat_init(zipStat);
		zipStat->size = static_cast<zip_uint64_t>(stream->size());
		zipStat->valid |= ZIP_STAT_SIZE;

		return sizeof(zip_stat_t);
	}

	case ZIP_SOURCE_ERROR:
	{
		assert(data != nullptr);

		auto const res = ::zip_error_to_data(&zipError, data, len);
		strZipError    = ZipInternalUtils::ZipError2String(&zipError);
		return res;
	}

	case ZIP_SOURCE_FREE:
		return 0;

	default:
		::zip_error_set(&zipError, ZIP_ER_OPNOTSUPP, 0);
		strZipError = ZipInternalUtils::ZipError2String(&zipError);
		return -1;
	}
}

i64 ZipSourceStreamed::WriteCallback(void* userData, void* data, ui64 len, zip_source_cmd cmd)
{
	EXPECTS(userData != nullptr, -1);

	auto* self        = reinterpret_cast<ZipSourceStreamed*>(userData);

	auto& zipError    = self->_zipError;
	auto& strZipError = self->_strZipError;

	auto*  stream     = self->_stream.get();
	assert(stream != nullptr);
	if ( !(stream != nullptr))
	{
		strZipError = "ZipSourceStreamed::WriteCallback(): stream == nullptr!";
		return -1;
	}

	auto& position = self->_pos;

	switch (cmd)
	{
	case ZIP_SOURCE_SUPPORTS:
		return ZIP_SOURCE_SUPPORTS_SEEKABLE | ZIP_SOURCE_SUPPORTS_WRITABLE;

	case ZIP_SOURCE_OPEN:
	case ZIP_SOURCE_READ:
	case ZIP_SOURCE_CLOSE:
	case ZIP_SOURCE_STAT:
	case ZIP_SOURCE_ERROR:
	case ZIP_SOURCE_FREE:
	case ZIP_SOURCE_SEEK:
	case ZIP_SOURCE_TELL:
		return ZipSourceStreamed::ReadCallback(userData, data, len, cmd);

	case ZIP_SOURCE_BEGIN_WRITE:
		return 0;

	case ZIP_SOURCE_COMMIT_WRITE:
		return 0;

	case ZIP_SOURCE_ROLLBACK_WRITE:
		return 0;

	case ZIP_SOURCE_SEEK_WRITE:
	{
		assert(data != nullptr);
		if ( !(data != nullptr))
		{
			::zip_error_set(&zipError, ZIP_ER_OPNOTSUPP, 0);
			strZipError = ZipInternalUtils::ZipError2String(&zipError);
			return -1;
		}

		struct zip_source_args_seek* argsSeek = ZIP_SOURCE_GET_ARGS(struct zip_source_args_seek, data, len, &zipError);
		if (argsSeek == nullptr)
		{
			::zip_error_set(&zipError, ZIP_ER_SEEK, 0);
			strZipError = ZipInternalUtils::ZipError2String(&zipError);
			return -1;
		}

		auto const offset = argsSeek->offset;
		auto const whence = argsSeek->whence;

		if (seek(stream, offset, whence) < 0)
		{
			::zip_error_set(&zipError, ZIP_ER_SEEK, 0);
			strZipError = ZipInternalUtils::ZipError2String(&zipError);
			return -1;
		}

		return 0;
	}

	case ZIP_SOURCE_TELL_WRITE:
	{
		position = stream->pos();
		return position;
	}

	case ZIP_SOURCE_WRITE:
	{
		assert(data != nullptr);
		if ( !(data != nullptr))
		{
			::zip_error_set(&zipError, ZIP_ER_OPNOTSUPP, 0);
			strZipError = ZipInternalUtils::ZipError2String(&zipError);
			return -1;
		}

		auto const writeCount = stream->write(std::span<u8>(asBytes(data), len));
		return writeCount;
	}

	case ZIP_SOURCE_REMOVE:
		return 0;

	default:
		::zip_error_set(&zipError, ZIP_ER_OPNOTSUPP, 0);
		strZipError = ZipInternalUtils::ZipError2String(&zipError);
		return -1;
	}
}

i64 ZipSourceStreamed::seek(rstreams::IStream* stream, i64 offset, int whence)
{
	EXPECTS(stream != nullptr, -1);

	if (whence == SEEK_SET)
	{
		return stream->seek(as<ui64>(offset)) ? offset : -1;
	}
	else if (whence == SEEK_CUR)
	{
		auto const next_pos = as<i64>(stream->pos()) + offset;
		if (next_pos >= 0ll)
		{
			return stream->seek(as<ui64>(next_pos)) ? next_pos : -1;
		}
	}
	else if (whence == SEEK_END)
	{
		EXPECTS(!(offset > 0), -1);

		auto const next_pos = offset + as<i64>(stream->size());
		EXPECTS(!(next_pos < 0), -1);

		return stream->seek(as<ui64>(next_pos)) ? next_pos : -1;
	}

	return -1;
}
