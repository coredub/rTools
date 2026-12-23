#include "rZipSourceLayered.h"
#include "rZipInternalUtils.h"

#include <algorithm>
#include <cassert>

#include "early_return.h"
#include "Expects_Ensures.h" // with assert()


// defined in zipint.h
extern "C" int         zip_source_remove  (zip_source_t*);
extern "C" zip_int64_t zip_source_supports(zip_source_t*);

using namespace rzip;

std::unique_ptr<ZipSourceBase> ZipSourceBase::MakeUnique(std::string_view fileName, bool isReadMode)
{
	early_return(fileName.empty(), nullptr);

	auto zipSource = std::make_unique<ZipSourceLayered>();
	if ( zipSource && zipSource->open(fileName, isReadMode))
		return zipSource;

	return nullptr;
}

std::unique_ptr<ZipSourceBase> ZipSourceBase::MakeUnique(std::string_view fileName, const u8 zipSignature[4], bool isReadMode)
{
	early_return(fileName.empty(), nullptr);

	auto zipSource = std::make_unique<ZipSourceLayered>();
	if ( zipSource && zipSource->open(fileName, zipSignature, isReadMode))
		return zipSource;

	return nullptr;
}

ZipSourceLayered::~ZipSourceLayered()
{
	_zipSource.reset(); // calls ZipSourceLayered::Callback() case ZIP_SOURCE_FREE: ::zip_source_free(_baseZipSource);

	assert(_baseZipSource == nullptr && "~ZipSourceLayered(): _baseZipSource != nullptr after _zipSource.reset()");
	if ( !(_baseZipSource == nullptr))
	{
		::zip_source_free(_baseZipSource); // ! very bad !
	}
}

void ZipSourceLayered::close()
{
	_zipSource.reset(); // calls ZipSourceLayered::Callback() case ZIP_SOURCE_FREE: ::zip_source_free(_baseZipSource);

	assert(_baseZipSource == nullptr && "ZipSourceLayered::close(): _baseZipSource != nullptr after _zipSource.reset()");

	_pos = 0;
}

bool ZipSourceLayered::open(std::string_view fileName, bool isReadMode)
{
	_fileName = std::string{fileName};

	return isReadMode ? open4Read()
	                  : open4Write();
}

bool ZipSourceLayered::open(std::string_view fileName, const u8 zipSignature[4], bool isReadMode)
{
	_fileName = std::string{fileName};
	std::copy(zipSignature, zipSignature + 4, _customSignature);

	return isReadMode ? open4Read()
	                  : open4Write();
}

bool ZipSourceLayered::open()
{
	auto const precondition = true
		&& _baseZipSource == nullptr
		&& _zipSource == nullptr;

	EXPECTS(precondition, false);

	_pos = 0;

	ZipInternalUtils::ZipErrorInit(&_zipError);

	zip_source_t* baseZipSource = ::zip_source_file_create(_fileName.c_str(), 0, -1, &_zipError);
	early_return(baseZipSource == nullptr, false);

	_baseZipSource = baseZipSource;

	ZipInternalUtils::ZipErrorInit(&_zipError);

	zip_source_t* zipSource = ::zip_source_function_create(callback, this, &_zipError);
	if (zipSource == nullptr)
	{
		::zip_source_free(_baseZipSource);
		_baseZipSource = nullptr;
		return false;
	}

	_zipSource = {zipSource, ::zip_source_free};

	return true;
}

bool ZipSourceLayered::open4Read()
{
	return open();
}

bool ZipSourceLayered::open4Write()
{
	return open();
}

bool ZipSourceLayered::opened()
{
	return !(_baseZipSource == nullptr && _zipSource == nullptr);
}

i64 ZipSourceLayered::callback(void* userData, void* data, ui64 len, zip_source_cmd cmd)
{
	EXPECTS(userData != nullptr, -1);

	auto* self        = reinterpret_cast<ZipSourceLayered*>(userData);

	auto& zipError    = self->_zipError;
	auto& strZipError = self->_strZipError;

	ZipInternalUtils::ZipErrorInit(&zipError);

	auto* zipSource = self->_baseZipSource;
	assert(zipSource != nullptr);
	if ( !(zipSource != nullptr))
	{
		strZipError = "ZipSourceLayered::Callback(): zipSource == nullptr !";
		return -1;
	}

	auto& position        = self->_pos;
	auto& zipSignature    = self->_zipSignature;
	auto& customSignature = self->_customSignature;

	switch (cmd)
	{
	case ZIP_SOURCE_SUPPORTS:
		return ::zip_source_supports(zipSource);

	case ZIP_SOURCE_OPEN:
	{
		auto const res =  ::zip_source_open(zipSource);
		zipError       = *::zip_source_error(zipSource);
		strZipError    = ZipInternalUtils::ZipError2String(&zipError);
		return res;
	}

	case ZIP_SOURCE_REMOVE:
	{
		auto const res =  ::zip_source_remove(zipSource);
		zipError       = *::zip_source_error(zipSource);
		strZipError    = ZipInternalUtils::ZipError2String(&zipError);
		return res;
	}

	case ZIP_SOURCE_CLOSE:
	{
		auto const res =  ::zip_source_close(zipSource);
		zipError       = *::zip_source_error(zipSource);
		strZipError    = ZipInternalUtils::ZipError2String(&zipError);
		return res;
	}

	case ZIP_SOURCE_FREE:
	{
		::zip_source_free(zipSource);
		self->_baseZipSource = nullptr;
		return 0;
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

		auto* zipStat  = reinterpret_cast<zip_stat_t*>(data);
		auto const res =  ::zip_source_stat(zipSource, zipStat);
		zipError       = *::zip_source_error(zipSource);
		strZipError    = ZipInternalUtils::ZipError2String(&zipError);
		return res;
	}

	case ZIP_SOURCE_READ:
	{
		assert(data != nullptr);
		if ( !(data != nullptr))
		{
			::zip_error_set(&zipError, ZIP_ER_OPNOTSUPP, 0);
			strZipError = ZipInternalUtils::ZipError2String(&zipError);
			return -1;
		}

		auto const res = ::zip_source_read(zipSource, data, len);
		if (res > -1)
		{
			auto* u8data = reinterpret_cast<uint8_t*>(data);

			auto const dataLastIndex = position + len - 1;
			decltype(  dataLastIndex ) zipSignatureLastIndex = 3;

			auto const patchedIntervalLastIndex = std::min(dataLastIndex, zipSignatureLastIndex);

			for (size_t i = position; i <= patchedIntervalLastIndex; ++i)
			{
				u8data[i] = zipSignature[i];
			}

			position += len;
		}

		zipError    = *::zip_source_error(zipSource);
		strZipError = ZipInternalUtils::ZipError2String(&zipError);
		return res;
	}

	case ZIP_SOURCE_TELL:
	{
		position    =  ::zip_source_tell (zipSource);
		zipError    = *::zip_source_error(zipSource);
		strZipError = ZipInternalUtils::ZipError2String(&zipError);
		return position;
	}

	case ZIP_SOURCE_SEEK:
	{
		assert(data != nullptr);
		if ( !(data != nullptr))
		{
			::zip_error_set(&zipError, ZIP_ER_OPNOTSUPP, 0);
			strZipError = ZipInternalUtils::ZipError2String(&zipError);
			return -1;
		}

		const zip_source_args_seek_t* argsSeek = ZIP_SOURCE_GET_ARGS(zip_source_args_seek_t, data, len, &zipError);
		if (argsSeek == nullptr)
			return -1;

		auto const offset = argsSeek->offset;
		auto const whence = argsSeek->whence;

		auto const res =  ::zip_source_seek (zipSource, offset, whence);
		position       =  ::zip_source_tell (zipSource);
		zipError       = *::zip_source_error(zipSource);
		strZipError    = ZipInternalUtils::ZipError2String(&zipError);
		return res;
	}

	case ZIP_SOURCE_BEGIN_WRITE:
	{
		auto const res =  ::zip_source_begin_write(zipSource);
		zipError       = *::zip_source_error(zipSource);
		strZipError    = ZipInternalUtils::ZipError2String(&zipError);
		return res;
	}

	case ZIP_SOURCE_COMMIT_WRITE:
	{
		auto const res =  ::zip_source_commit_write(zipSource);
		zipError       = *::zip_source_error(zipSource);
		strZipError    = ZipInternalUtils::ZipError2String(&zipError);
		return res;
	}

	case ZIP_SOURCE_ROLLBACK_WRITE:
	{
		::zip_source_rollback_write(zipSource);
		zipError    = *::zip_source_error(zipSource);
		strZipError = ZipInternalUtils::ZipError2String(&zipError);
		return 0;
	}

	case ZIP_SOURCE_SEEK_WRITE:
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

		auto const res =  ::zip_source_seek_write(zipSource, offset, whence);
		position       =  ::zip_source_tell_write(zipSource);
		zipError       = *::zip_source_error(zipSource);
		strZipError    = ZipInternalUtils::ZipError2String(&zipError);
		return res;
	}

	case ZIP_SOURCE_TELL_WRITE:
	{
		position    =  ::zip_source_tell_write(zipSource);
		zipError    = *::zip_source_error(zipSource);
		strZipError = ZipInternalUtils::ZipError2String(&zipError);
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

		auto* u8data = reinterpret_cast<uint8_t*>(data);

		auto const dataLastIndex = position + len - 1;
		decltype(  dataLastIndex ) zipSignatureLastIndex = 3;

		auto const patchedIntervalLastIndex = std::min(dataLastIndex, zipSignatureLastIndex);

		for (size_t i = position; i <= patchedIntervalLastIndex; ++i)
		{
			u8data[i] = customSignature[i];
		}

		auto const res = ::zip_source_write(zipSource, data, len);
		if (res > -1)
		{
			position += len;
		}

		zipError    = *::zip_source_error(zipSource);
		strZipError = ZipInternalUtils::ZipError2String(&zipError);
		return res;
	}

	case ZIP_SOURCE_ERROR:
	{
		assert(data != nullptr);

		auto const res = ::zip_error_to_data(&zipError, data, len);
		strZipError    = ZipInternalUtils::ZipError2String(&zipError);
		return res;
	}

	default:
		::zip_error_set(&zipError, ZIP_ER_OPNOTSUPP, 0);
		strZipError = ZipInternalUtils::ZipError2String(&zipError);
		return -1;
	}
}
