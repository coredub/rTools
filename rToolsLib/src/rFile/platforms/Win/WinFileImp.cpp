#include "rFile/platforms/Win/WinFileImp.h"
#include "rFile/platforms/Win/WinFile.hpp"
#include "rFile/platforms/Win/WinFileStreamMode.hpp"
#include "rFile/platforms/Win/WinFileUtils.h"
#include "WinUtils/WinUtils.h"
#include "RAII/ScopeGuard.h"

#include <win32/misc.h>
#include <win32/file.h>

#include <new>
#include <filesystem>
#include <cstring>
#include <iostream>


#include <gsl/gsl-lite.hpp>  //#include <cassert>
//#include <gsl/assert>      // Ensures/Expects

#include "Expects_Ensures.h"

#include "dbg/dbgUtils.h"

using namespace rfile;
using namespace rfile::rwin;

namespace FU = rfile::rwin::WinFileUtils;
using     WU = rtools::WinUtils;

namespace fs = std::filesystem;


constexpr inline auto __alignof_WinFileImp = alignof(WinFileImp);
constexpr inline auto __size_of_WinFileImp = sizeof(WinFileImp);


template<>
void rfile::rwin::RAIIWinHandle::CloseResource() noexcept
{
	::CloseHandle(_resource);
}


template<>
auto AutoWinFile::Make(OpenParams && params) noexcept -> AutoFile
try
{
	Validate<WinFileImp>();

	AutoFile autoptr{ ::new((void*)&_space) WinFileImp };

	if (auto* pFileImp = dynamic_cast<WinFileImp*>(autoptr.get());
		pFileImp && pFileImp->open(fs::path{ params.file_name }, params.mode))
		return autoptr;

	return nullptr;
}
catch (...)
{
	std::cerr << "AutoWinFile::Make() -> AutoFile: catch exception!" << "\n";
	return nullptr;
}

template<>
auto UniqueWinFile::Make(OpenParams && params)  noexcept -> UniqueFile
try
{
	if (auto file = std::make_unique<WinFileImp>();
		file && file->open(fs::path{ params.file_name }, params.mode))
		return file;

	return nullptr;
}
catch (...)
{
	std::cerr << "UniqueWinFile::Make() -> UniqueFile: catch exception!" << "\n";
	return nullptr;
}

template<>
auto SharedWinFile::Make(OpenParams && params)  noexcept -> SharedFile
try
{
	if (auto file = std::make_shared<WinFileImp>();
		file && file->open(fs::path{ params.file_name }, params.mode))
		return file;

	return nullptr;
}
catch (...)
{
	std::cerr << "SharedWinFile::Make() -> SharedFile: catch exception!" << "\n";
	return nullptr;
}

template<>
auto SharedWinTempFileInMemory::Make(OpenParams&& params)  noexcept -> SharedFile
try
{
	if (auto file = std::make_shared<WinFileImp>();
		file && file->openTemporaryInMemory(fs::path{ params.file_name }))
		return file;

	return nullptr;
}
catch (...)
{
	std::cerr << "SharedWinTempFileInMemory::Make() -> SharedFile: catch exception!" << "\n";
	return nullptr;
}


template<>
auto AutoWinTempFileInMemory::Make( ) noexcept -> AutoFile
try
{
	Validate<WinFileImp>();

	AutoFile autoptr(::new(&_space) WinFileImp);

	if (auto* pFileImp = dynamic_cast<WinFileImp*>(autoptr.get());
		pFileImp&& pFileImp->openTemporaryInMemory())
		return autoptr;

	return nullptr;
}
catch (...)
{
	std::cerr << "AutoWinTempFileInMemory::Make() -> AutoFile: catch exception!" << "\n";
	return nullptr;
}

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

bool WinFileImp::open(const std::filesystem::path& filepath, FileOpenMode mode) noexcept
{
	auto constexpr isWindows = std::is_same_v<fs::path::value_type, wchar_t>;
	static_assert(isWindows, "WinFileImp::open(): !static_assert( isWindows )");

	DWORD AccessMode  = WinFileStreamMode::AccessMode(mode);
	//DWORD ShareMode   = 0; // do not share
	DWORD ShareMode = FILE_SHARE_READ | FILE_SHARE_WRITE;
	DWORD HowToCreate = WinFileStreamMode::HowToCreate(mode);
	DWORD Attributes = FILE_ATTRIBUTE_NORMAL;

	auto const precondition = true
		&& !filepath.native().empty()
		&& AccessMode  != 0
		&& HowToCreate != 0;

	EXPECTS(precondition, false);

	auto onError = [&filepath, this](const std::string& message)
	{
		_lastError = ::GetLastError();
		_strLastError = WU::GetLastErrorAsString();
		std::cerr << "\nrFileImp::Open(): fail "
			      << message << "(" << WU::FromWideString(filepath.native().c_str()) << ")\n";
		std::cerr << "\nrFileImp::Open(): lastError == " << _strLastError << "\n";
	};

	::HANDLE handle = ::CreateFileW(filepath.native().c_str(), AccessMode, ShareMode, nullptr, HowToCreate, Attributes, nullptr);

	auto const postCondition = handle != INVALID_HANDLE_VALUE;
	if (!postCondition)
	{
		onError("::CreateFile()");
		Ensures(false);
		return false;
	}

	_hFile     = RAIIWinHandle{ handle };
	_file_name = filepath.native();

	auto __ = RAII::defer([&]()
	{
		_hFile.reset();
	});

	LARGE_INTEGER   size{};
	if(!::GetFileSizeEx(_hFile, &size))
	{
		//_hFile.reset();
		onError("::GetFileSize()");
		Ensures(false);
		return false;
	}

	__.commit();

	return true;
}

bool WinFileImp::openTemporaryInMemory( ) noexcept
{
	auto constexpr isWindows = std::is_same_v<fs::path::value_type, wchar_t>;
	static_assert( isWindows, "WinFileImp::openTemporaryInMemory(): !static_assert( isWindows )" );

	std::wstring tempFileName = FU::MakeUniqueFilePath();

	EXPECTS( !tempFileName.empty(), false );

	auto onError = [&tempFileName, this](const std::string& message)
	{
		_lastError = ::GetLastError();
		_strLastError = WU::GetLastErrorAsString();
		std::cerr << "\nrFileImp::openTemporaryInMemory(): fail "
		          << message << "(" << WU::FromWideString(tempFileName.c_str()) << ")\n";
		std::cerr << "\nrFileImp::openTemporaryInMemory(): lastError == " << _strLastError << "\n";
	};

	DWORD AccessMode  = GENERIC_READ    | GENERIC_WRITE;
	DWORD ShareMode   = FILE_SHARE_READ | FILE_SHARE_WRITE; // | FILE_SHARE_DELETE;
	                                   // Note: FILE_FLAG_DELETE_ON_CLOSE will also block readers, unless they specify FILE_SHARE_DELETE
	DWORD HowToCreate = CREATE_NEW; // CREATE_ALWAYS ???
	DWORD Attributes  = FILE_ATTRIBUTE_TEMPORARY |   // optimize access for temporary file
	                    FILE_FLAG_DELETE_ON_CLOSE;   // delete once the last handle has been closed

	::HANDLE handle = ::CreateFileW(tempFileName.c_str(), AccessMode, ShareMode, nullptr, HowToCreate, Attributes, nullptr);

	auto const postCondition = handle != INVALID_HANDLE_VALUE;
	if (!postCondition)
	{
		onError("::CreateFile()");
		Ensures(postCondition);
		return false;
	}

	_hFile     = RAIIWinHandle{ handle };
	_file_name = tempFileName;

	return true;
}

bool WinFileImp::openTemporaryInMemory(const std::filesystem::path& filepath) noexcept
{
	auto constexpr isWindows = std::is_same_v<fs::path::value_type, wchar_t>;
	static_assert( isWindows, "WinFileImp::openTemporaryInMemory(*): !static_assert( isWindows )");

	auto const precondition = !filepath.native().empty();
	EXPECTS( precondition, false );

	auto onError = [&filepath, this](const std::string& message)
	{
		_lastError = ::GetLastError();
		_strLastError = WU::GetLastErrorAsString();
		std::cerr << "\nrFileImp::openTemporaryInMemory(*): fail "
		          << message << "(" << WU::FromWideString(filepath.native().c_str()) << ")\n";
		std::cerr << "\nrFileImp::openTemporaryInMemory(*): lastError == " << _strLastError << "\n";
		//assert(!"WinFileImp::openTemporaryInMemory(*): onError()!");
	};

	DWORD AccessMode  = GENERIC_READ    | GENERIC_WRITE;
	DWORD ShareMode   = FILE_SHARE_READ | FILE_SHARE_WRITE; // | FILE_SHARE_DELETE;
	                                   // Note: FILE_FLAG_DELETE_ON_CLOSE will also block readers, unless they specify FILE_SHARE_DELETE
	DWORD HowToCreate = CREATE_NEW; // CREATE_ALWAYS ???
	DWORD Attributes  = FILE_ATTRIBUTE_TEMPORARY |    // optimize access for temporary file
	                    FILE_FLAG_DELETE_ON_CLOSE;    // delete once the last handle has been closed

	::HANDLE handle = ::CreateFileW(filepath.native().c_str(), AccessMode, ShareMode, nullptr, HowToCreate, Attributes, nullptr);

	auto const postCondition = handle != INVALID_HANDLE_VALUE;
	if (!postCondition)
	{
		onError("::CreateFile()");
		Ensures(postCondition);
		return false;
	}

	_hFile     = RAIIWinHandle{ handle };
	_file_name = filepath.native();

	return true;
}

ui64 WinFileImp::size() const noexcept
{
	LARGE_INTEGER   size{};
	if (!::GetFileSizeEx(handle(), &size))
	{
		assert(!"WinFileImp::Size(): !::GetFileSizeEx(handle(), &size)");
		return 0;
	}

	return ui64(size.QuadPart);
}

i64 WinFileImp::read(std::span<u8> data) noexcept
{
	EXPECTS(data.size() != 0, { -1ll });

	LARGE_INTEGER offset{ 0 };
	              offset.QuadPart = _pos;

	DWORD readBytes, dSize{ static_cast<DWORD>(data.size()) };
	if (!(::SetFilePointerEx(handle(), offset, NULL, FILE_BEGIN) &&
	      ::ReadFile(handle(), data.data(), dSize, &readBytes, NULL)))
	{
		_lastError = ::GetLastError();
		return -1ll;
	}

	_pos += ui64(readBytes);

	return i64(readBytes);
}

i64 WinFileImp::write(std::span<u8 const> data) noexcept
{
	EXPECTS(data.size() != 0, { -1ll });

	LARGE_INTEGER offset{ 0 };
	offset.QuadPart = _pos;

	DWORD written, dSize{ static_cast<DWORD>(data.size()) };
	if (!(::SetFilePointerEx(handle(), offset, NULL, FILE_BEGIN) &&
	      ::WriteFile(handle(), data.data(), dSize, &written, NULL)))
	{
		_lastError = ::GetLastError();
		return -1ll;
	}

	_pos += ui64(written);

	return i64(written);
}
