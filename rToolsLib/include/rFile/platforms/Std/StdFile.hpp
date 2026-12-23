#pragma once

#include "rFile/iFile.h"

namespace rfile::rstd
{
	using UniqueStdFile = mem::UniqueMaker4Impl<struct UniqueStdFileTag, IFile, OpenParams>;
	using SharedStdFile = mem::SharedMaker4Impl<struct SharedStdFileTag, IFile, OpenParams>;

	constexpr inline auto alignof_StdFileImp = 8Ui64;
	constexpr inline auto size_of_StdFileImp = 344Ui64;

	using AutoStdFile   = mem::StackSpaceStorage4Impl<struct AutoStdFileTag, IFile,
	                                                  alignof_StdFileImp, size_of_StdFileImp, OpenParams>;

	using ScopedStdFileBox = mem::StackSpaceStorageBox4Impl<struct AutoStdFileTag, IFile,
	                                                        alignof_StdFileImp, size_of_StdFileImp, OpenParams>;
}
