#pragma once

#include "rFile/platforms/Win/WinMemoryMappedFile.hpp"

namespace rfile
{
	using UniqueMemoryMappedFile = rfile::rwin::UniqueWinMemMappedFile;
	using SharedMemoryMappedFile = rfile::rwin::SharedWinMemMappedFile;
	using AutoMemoryMappedFile   = rfile::rwin::AutoWinMemMappedFile;
	using ScopedMemoryMappedFileBox = rfile::rwin::ScopedWinMemMappedFileBox;
}
