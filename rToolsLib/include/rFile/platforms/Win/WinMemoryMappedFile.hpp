#pragma once

#include "rFile/iMemoryMappedFile.h"

namespace rfile::rwin
{
	using UniqueWinMemMappedFile = mem::UniqueMaker4Impl<struct UniqueWinMemoryMappedFileTag, IMemoryMappedFile, OpenParams>;
	using SharedWinMemMappedFile = mem::SharedMaker4Impl<struct SharedWinMemoryMappedFileTag, IMemoryMappedFile, OpenParams>;

	constexpr inline auto alignof_WinMemoryMappedFileImp = 8Ui64;
	constexpr inline auto size_of_WinMemoryMappedFileImp = 88Ui64;

	using AutoWinMemMappedFile = mem::StackSpaceStorage4Impl<struct AutoWinMemoryMappedFileTag, IMemoryMappedFile,
	                                                   alignof_WinMemoryMappedFileImp, size_of_WinMemoryMappedFileImp, OpenParams>;

	using ScopedWinMemMappedFileBox = mem::StackSpaceStorageBox4Impl<struct AutoWinMemoryMappedFileTag, IMemoryMappedFile,
	                                                   alignof_WinMemoryMappedFileImp, size_of_WinMemoryMappedFileImp, OpenParams>;
}
