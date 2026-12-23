#pragma once

#if defined USE_WIN_FILE && !defined( USE_STD_FILE )
#include "rFile/platforms/Win/WinFileUtils.h"
#else
#include "rFile/platforms/Std/StdFileUtils.h"
#endif

namespace rfile
{
#if defined USE_WIN_FILE && !defined( USE_STD_FILE )
	using FileUtils = rwin::WinFileUtils;
#else
	using FileUtils = rstd::StdFileUtils;
#endif
}