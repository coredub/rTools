#pragma once

#include "rFile/iFile.h"

#include "early_return.h"

#include <win32/file.h>

#include <cassert>

namespace rfile::rwin
{
	struct WinFileStreamMode final
	{
		using file_mode = DWORD;

		static file_mode AccessMode(FileOpenMode mode)
		{
			file_mode flags{0};

			early_return((FileOpenMode::Unknown == mode), flags);

			if ( rutil::EnumFlags<FileOpenMode>::HasFlag( mode, FileOpenMode::Write ) &&
				 rutil::EnumFlags<FileOpenMode>::HasFlag( mode, FileOpenMode::Read))
				flags |= GENERIC_READ | GENERIC_WRITE;
			else if ( rutil::EnumFlags<FileOpenMode>::HasFlag( mode, FileOpenMode::Read ) )
				flags |= GENERIC_READ;
			else if ( rutil::EnumFlags<FileOpenMode>::HasFlag( mode, FileOpenMode::Write ) )
				flags |= GENERIC_WRITE;

			return flags;
		}

		static file_mode HowToCreate(FileOpenMode mode)
		{
			file_mode flags{0};

			early_return((FileOpenMode::Unknown == mode), flags);

			if ( rutil::EnumFlags<FileOpenMode>::HasFlag( mode, FileOpenMode::Truncate ) )
				flags |= CREATE_ALWAYS;
			else if ( rutil::EnumFlags<FileOpenMode>::HasFlag( mode, FileOpenMode::Append ) )
				flags |= OPEN_ALWAYS;
			else if ( rutil::EnumFlags<FileOpenMode>::HasFlag( mode, FileOpenMode::Write ) && 
				     !rutil::EnumFlags<FileOpenMode>::HasFlag( mode, FileOpenMode::Read))
				flags |= CREATE_ALWAYS;
			else
				flags |= OPEN_ALWAYS;

			return flags;
		}
	};
}
