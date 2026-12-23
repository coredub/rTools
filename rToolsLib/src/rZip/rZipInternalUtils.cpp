#include "rZipInternalUtils.h"

using namespace rzip;

void ZipInternalUtils::ZipErrorInit(zip_error_t* zipError)
{
	zipError->str = nullptr;
	zipError->sys_err = 0;
	zipError->zip_err = 0;

	::zip_error_init( zipError );
}

std::string ZipInternalUtils::ZipError2String(zip_error_t* zipError)
{
	return std::string(::zip_error_strerror(zipError));
}

std::string ZipInternalUtils::ZipError2String(int zerror)
{
	zip_error_t zipError;

	::zip_error_init_with_code(&zipError, zerror);

	return ZipError2String(&zipError);
}
