#pragma once

#include "rFile/iFile.h"
#include "common.h"
#include "early_return.h"

#include <xiosbase>

namespace rfile::rstd
{
	struct StdFileStreamMode final
	{
		static std::ios_base::openmode get_flags(FileOpenMode mode)
		{
			using file_mode = decltype(std::fstream::in);
			using rutil::EnumFlags;

			//return std::ios::in | std::ios::out | std::ios_base::binary;
			int flags{ 0 };

			early_return(FileOpenMode::Unknown == mode, as<file_mode>(0));

			if (EnumFlags<FileOpenMode>::HasFlag(mode, FileOpenMode::Read))
				flags |= as<int>(std::fstream::in);

			if (EnumFlags<FileOpenMode>::HasFlag(mode, FileOpenMode::Write))
				flags |= as<int>(std::fstream::out);

			if (!EnumFlags<FileOpenMode>::HasFlag(mode, FileOpenMode::Text))
				flags |= as<int>(std::fstream::binary);

			if (EnumFlags<FileOpenMode>::HasFlag(mode, FileOpenMode::Truncate))
				flags |= as<int>(std::fstream::trunc);
			else if (EnumFlags<FileOpenMode>::HasFlag(mode, FileOpenMode::Append))
				flags |= as<int>(std::fstream::app);
			else if (EnumFlags<FileOpenMode>::HasFlag(mode, FileOpenMode::Write) &&
				    !EnumFlags<FileOpenMode>::HasFlag(mode, FileOpenMode::Read))
				flags |= as<int>(std::fstream::trunc);

			return as<file_mode>(flags);
		}
	};
}
