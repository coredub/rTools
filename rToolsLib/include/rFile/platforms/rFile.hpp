#pragma once

#if defined USE_WIN_FILE && !defined( USE_STD_FILE )
#include "rFile/platforms/Win/WinFile.hpp"
#else
#include "rFile/platforms/Std/StdFile.hpp"
#endif

namespace rfile
{
#if defined USE_WIN_FILE && !defined( USE_STD_FILE )
	using UniqueFileMaker = rfile::rwin::UniqueWinFile;
	using SharedFileMaker = rfile::rwin::SharedWinFile;
	using AutoFileMaker   = rfile::rwin::AutoWinFile;
	using ScopedFileBox   = rfile::rwin::ScopedWinFileBox;

	using SharedTempFileInMemory = rfile::rwin::SharedWinTempFileInMemory;
	using AutoTempFileInMemory   = rfile::rwin::AutoWinTempFileInMemory;
#else
	using UniqueFileMaker = rfile::rstd::UniqueStdFile;
	using SharedFileMaker = rfile::rstd::SharedStdFile;
	using AutoFileMaker   = rfile::rstd::AutoStdFile;
	using ScopedFileBox   = rfile::rstd::ScopedStdFileBox;
#endif
}
