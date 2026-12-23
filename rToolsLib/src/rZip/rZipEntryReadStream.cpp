#include "rZipEntryReadStream.h"
#include "rZipEntryWatcherDelegate.h"
#include "rZipArchiveWorker.h"

#include "WinUtils/WinUtils.h"

#include <cassert>

#include "early_return.h"
#include "Expects_Ensures.h" // with assert()

using namespace rzip;

SharedZipFileStream ZipEntryReadStream::make(std::string_view name, std::string_view decrypt_pass,
                                             rstreams::SharedStream stream, 
                                             std::shared_ptr<ZipArchiveWorker> zip_worker)
{
	auto const precondition = true
		&& !name.empty()
		&& stream  != nullptr
		&& zip_worker != nullptr;

	early_return(!precondition, nullptr);

	return std::make_shared<ZipEntryReadStream>(name, decrypt_pass, stream, zip_worker);
}

ZipEntryReadStream::ZipEntryReadStream(std::string_view name, std::string_view decrypt_pass,
	                                   rstreams::SharedStream stream,
	                                   std::shared_ptr<ZipArchiveWorker> zip_worker)
	: _stream{stream}
	, _zip{zip_worker}
	, _name{name}
	, _decrypt_pass{decrypt_pass}
{
	auto const precondition = true
		&& _stream != nullptr
		&& _zip != nullptr;

	EXPECTS(precondition);

	_watcher = std::make_shared<ZipEntryWatcherDelegate>(this);
	_zip->RegisterWatcher(_watcher);
}

ZipEntryReadStream::~ZipEntryReadStream()
{
	_zip->UnregisterWatcher(_watcher);
	_watcher.reset();
	_stream.reset();
	_zip.reset( );
}

void ZipEntryReadStream::before_save()
{
	EXPECTS(_stream != nullptr);

	_pos = _stream->pos();
	_stream.reset();
}

void ZipEntryReadStream::after_save()
{
	_stream = _zip->open(_name, _decrypt_pass);
	ENSURES(_stream != nullptr);

	_stream->seek(_pos);
}

i64 ZipEntryReadStream::write(std::span<u8 const> data) noexcept
{
	assert(!"ZipEntryReadStream::write()");
	return -1;
}

std::wstring ZipEntryReadStream::file_name() const noexcept
{
	return rtools::WinUtils::ToWideString(_name);
}

bool ZipEntryReadStream::is_compressed() const noexcept
{
	auto const  iscompressed = _zip->is_compressed_entry(_name);
	return bool(iscompressed);
}
