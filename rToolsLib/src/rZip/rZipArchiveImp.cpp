#include "rZipArchiveImp.h"
#include "rZipArchiveWorker.h"
#include "rZipEntryReadStream.h"

#include "rStream/iStream.h"

#include "early_return.h"


using namespace rzip;

SharedZipArchive  IZipArchive::make(std::string_view filename )
{
	early_return(filename.empty(), nullptr);

	auto zipArchive = std::make_shared<ZipArchiveImp>(std::make_shared<ZipArchiveWorker>());
	if (zipArchive && zipArchive->OpenArchive(filename))
		return zipArchive;

	return nullptr;
}

SharedZipArchive  IZipArchive::make(std::string_view filename, const u8 zipSignature[4])
{
	early_return(filename.empty(), nullptr);

	auto zipArchive = std::make_shared<ZipArchiveImp>(std::make_shared<ZipArchiveWorker>());
	if ( zipArchive && zipArchive->OpenArchive(filename, zipSignature))
		return zipArchive;

	return nullptr;
}

SharedZipArchive  IZipArchive::make(rstreams::SharedStream stream)
{
	early_return(!stream, nullptr);

	auto zipArchive = std::make_shared<ZipArchiveImp>(std::make_shared<ZipArchiveWorker>());
	if ( zipArchive && zipArchive->OpenArchive(stream))
		return zipArchive;

	return nullptr;
}

ZipArchiveImp::ZipArchiveImp(std::shared_ptr<ZipArchiveWorker> zip)
	: _zip{std::move(zip)}
{}

bool ZipArchiveImp::OpenArchive(std::string_view filename)
{
	return _zip->OpenArchive(filename);
}

bool ZipArchiveImp::OpenArchive(std::string_view filename, const u8 zipSignature[4])
{
	return _zip->OpenArchive(filename, zipSignature);
}

bool ZipArchiveImp::OpenArchive(rstreams::SharedStream stream)
{
	return _zip->OpenArchive(stream);
}

bool ZipArchiveImp::add(std::string_view name, rstreams::SharedStream inputStream, const ZipEntryParams& params)
{
	return _zip->add(name, inputStream, params);
}

bool ZipArchiveImp::change(std::string_view name, rstreams::SharedStream inputStream, const ZipEntryParams& params)
{
	return _zip->change(name, inputStream, params);
}

SharedZipFileStream ZipArchiveImp::open(std::string_view name, std::string_view decryptPass) const
{
	return ZipEntryReadStream::make(name, decryptPass, _zip->openStream(name, decryptPass), _zip);
}

bool ZipArchiveImp::save(rtools::ProgressCallback progressCallback)
{
	return _zip->save(progressCallback);
}

ui64 ZipArchiveImp::files_count() const
{
	return _zip->files_count();
}

ui64 ZipArchiveImp::index(std::string_view name) const
{
	return _zip->index(name);
}

std::string ZipArchiveImp::file_name(ui64 index) const
{
	return _zip->file_name(index);
}

std::vector<std::string>  ZipArchiveImp::file_names() const
{
	return _zip->file_names();
}

int ZipArchiveImp::is_compressed_entry(ui64 index) const
{
	return _zip->is_compressed_entry(index);
}

int ZipArchiveImp::is_compressed_entry(std::string_view name) const
{
	return _zip->is_compressed_entry(name);
}
