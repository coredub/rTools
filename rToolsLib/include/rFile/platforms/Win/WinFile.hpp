#pragma once

#include "rFile/iFile.h"

namespace rfile::rwin
{
	using UniqueWinFile             = mem::UniqueMaker4Impl<struct UniqueWinFileTag, IFile, OpenParams>;
	using SharedWinFile             = mem::SharedMaker4Impl<struct SharedWinFileTag, IFile, OpenParams>;
	using SharedWinTempFileInMemory = mem::SharedMaker4Impl<struct SharedTempWinFileInMemoryTag, IFile, OpenParams>;

	constexpr inline auto alignof_WinFileImp = 8Ui64;
	constexpr inline auto size_of_WinFileImp = 112Ui64;

	using AutoWinFile = mem::StackSpaceStorage4Impl<struct AutoWinFileTag, IFile,
	                                                alignof_WinFileImp, size_of_WinFileImp, OpenParams>;

	using ScopedWinFileBox   = mem::StackSpaceStorageBox4Impl<struct AutoWinFileTag, IFile,
	                                                          alignof_WinFileImp, size_of_WinFileImp, OpenParams>;

	using AutoWinTempFileInMemory = mem::StackSpaceStorage4Impl<struct AutoTempWinFileInMemoryTag, IFile,
	                                                            alignof_WinFileImp, size_of_WinFileImp>;
}
