#pragma once

#include "api.h"

#include "rStream/iStream.h"
#include "enum_flags.h"

#include <string>

namespace rfile
{
	class IFile
		: public rstreams::IStream
	{
	public:
		rAPI ~IFile() override = default;
		rAPI virtual std::wstring  file_name() const noexcept = 0;
	};

	using UniqueFile        = std::unique_ptr<IFile>;
	using SharedFile        = std::shared_ptr<IFile>;
	using NonNullSharedFile = mem::non_null_shared<IFile>;
	using AutoFile          = mem::auto_unique_ptr<IFile>;

	inline rstreams::NonNullSharedStream ToNonNullSharedStream(NonNullSharedFile fileStream) noexcept
	{
		return mem::ConvertNonNullShared<rstreams::IStream>(fileStream);
	}
}

namespace rfile
{
	enum class rAPI FileOpenMode
	{
		Unknown  = 0,
		Read     = 1,
		Write    = 2,
		Text     = 4,
		Truncate = 8,
		Append   = 16,
		WriteAndTruncate = Write | Truncate,
		WriteAndAppend   = Write | Append
	};

	ENUM_CLASS_FLAGS( FileOpenMode, std::underlying_type<FileOpenMode>::type );

	struct OpenParams
	{
		std::wstring_view file_name;
		FileOpenMode      mode{ FileOpenMode::Read };

		OpenParams && Name(const std::wstring& name) && { file_name = name;  return std::move(*this); }
		OpenParams && Mode(FileOpenMode       amode) && { mode      = amode; return std::move(*this); }
	};
}
