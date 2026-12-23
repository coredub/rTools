#include "rZipSourceBase.h"

using namespace rzip;

void ZipSourceBase::detach()
{
	_zipSource.release();
}

zip_source_t* ZipSourceBase::handle() const
{
	return _zipSource.get();
}

const zip_error_t* ZipSourceBase::ZipError() const
{
	return &_zipError;
}
