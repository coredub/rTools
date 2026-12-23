#pragma once

#include "rFile/iFile.h"
#include "rStream/ValidateStream.h"

#include <string>
#include <fstream>

namespace std::filesystem { class path; }

namespace rfile::rstd
{
	class StdFileStreamImp final
		: public IFile
	{
		         std::wstring    _file_name;
		mutable  std::fstream    _stream;
		         ui64            _pos{ 0 };
		FileOpenMode             _mode{ FileOpenMode::Unknown };

	public:
		~StdFileStreamImp() override;
		StdFileStreamImp() = default;

		ui64          size() const noexcept override;
		ui64          pos()  const noexcept override      { return _pos; };
		bool          seek(ui64 offset) noexcept override { return rstreams::ValidateStream::check_seek(offset, size(), _pos); };
		i64           read(std::span<u8> data) noexcept override;
		i64           write(std::span<u8 const> data) noexcept override;
		std::wstring  file_name() const noexcept override { return _file_name; }

		bool          open(const std::filesystem::path& filepath, FileOpenMode mode) noexcept;

	private:
		bool is_opened() const noexcept { return _stream.is_open(); };
		bool is_error()  const noexcept;
	};
}
