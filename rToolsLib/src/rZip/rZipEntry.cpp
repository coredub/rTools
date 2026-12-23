#include "rZipEntry.h"

using namespace rzip;

ZipEntry::ZipEntry(zip_file_t* zipfile, zip_stat_t stat)
	: _zipFile{zipfile, ::zip_fclose}
	, _stat{stat}
{}

bool ZipEntry::seek(i64 pos, int whence)
{
	return ::zip_fseek(_zipFile.get(), pos, whence) == 0;
}

i64 ZipEntry::read(void* data, ui64 length) const
{
	return ::zip_fread(_zipFile.get( ), data, length);
}
