#pragma once

#include <zip.h>
#include "rStream/iStream.h"
#include <string>

namespace rzip
{
	struct ZipInternalUtils
	{
		static void        ZipErrorInit(zip_error_t* zipError);
		static std::string ZipError2String(zip_error_t* zipError);
		static std::string ZipError2String(int zerror);
	};
}
