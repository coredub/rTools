#pragma once

#include "rFile/iFile.h"
#include "rStream/ValidateStream.h"

#include "RAII/RAII_Resource.h"

#include <win32/io.h>  //#include <windows.h>

#include <string>

namespace std::filesystem { class path; }

namespace rfile::rwin
{
	// Windows handle.
	using RAIIWinHandle = RAII::UniqueResource<struct WinHandleTag, ::HANDLE, INVALID_HANDLE_VALUE>;

	class WinFileImp final
		: public IFile
	{
		RAIIWinHandle _hFile;
		std::wstring  _file_name;
		ui64          _pos{ 0 };

		DWORD         _lastError{ 0 };
		std::string   _strLastError;

	public:
		rAPI ~WinFileImp( ) override = default;

		WinFileImp() noexcept = default;

		ui64          size() const noexcept override;
		ui64          pos() const noexcept override       { return _pos; };
		bool          seek(ui64 offset) noexcept override { return  rstreams::ValidateStream::check_seek(offset, size(), _pos); };
		i64           read(std::span<u8> data) noexcept override;
		i64           write(std::span<u8 const> data) noexcept override;

		//rAPI
		std::wstring  file_name() const noexcept override { return _file_name; }

		bool          open(const std::filesystem::path& filepath, FileOpenMode mode) noexcept;
		bool          openTemporaryInMemory(const std::filesystem::path& filepath) noexcept;

		bool          openTemporaryInMemory( ) noexcept;

		::HANDLE      handle()       const noexcept { return _hFile; }
		DWORD         getLastError() const noexcept { return _lastError; }
	};
}
