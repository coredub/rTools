#include "rFile/platforms/Win/WinMemoryMappedFileImp.h"
#include "rFile/platforms/Win/WinMemoryMappedFile.hpp"

#include "common.h"

//#include <win32/misc.h>

#include <new>
#include <iostream>
#include <cassert>

#include "Expects_Ensures.h" // with assert()
#include "early_return.h"

//////////////////////////////////////////////////////////////////////////////////////
//
// https://www.sublimetext.com/blog/articles/use-mmap-with-care
// Use mmap With Care
// ==================

#include <windows.h>
//#include <winnt.h>
#include <excpt.h>
#include <minwinbase.h>

template<typename F>
static bool safe_mmap_try(F fn)
{
	__try
	{
		fn();
		return true;
	}
	__except (GetExceptionCode() == EXCEPTION_IN_PAGE_ERROR
				? EXCEPTION_EXECUTE_HANDLER
				: EXCEPTION_CONTINUE_SEARCH)
	{
		std::cerr << "safe_mmap_try(fn): catch Windows exception __except()!" << "\n";
		return false;
	}
}

//////////////////////////////////////////////////////////////////////////////////////

using namespace rfile;
using namespace rfile::rwin;


constexpr inline auto __alignof_WinMemoryMappedFileImp = alignof(WinMemoryMappedFileImp);
constexpr inline auto __size_of_WinMemoryMappedFileImp = sizeof(WinMemoryMappedFileImp);


template<> 
auto AutoWinMemMappedFile::Make(OpenParams && params) noexcept -> AutoMemMappedFile
try
{
	Validate<WinMemoryMappedFileImp>();

	auto mm = mem::file_mapped_memory::map_file(params.file_name);
	early_return(!mm, nullptr);

	return AutoMemMappedFile(::new(&_space) WinMemoryMappedFileImp(std::move(mm)));
}
catch (...)
{
	std::cerr << "AutoWinMemMappedFile::Make() -> AutoMemMappedFile: catch exception!" << "\n";
	return nullptr;
}

template<>
auto UniqueWinMemMappedFile::Make(OpenParams&& params)  noexcept -> UniqueMemMappedFile
try
{
	auto mm = mem::file_mapped_memory::map_file(params.file_name);
	early_return(!mm, nullptr);

	return std::make_unique<WinMemoryMappedFileImp>(std::move(mm));
}
catch (...)
{
	std::cerr << "UniqueWinMemMappedFile::Make() -> UniqueMemMappedFile: catch exception!" << "\n";
	return nullptr;
}


template<>
auto SharedWinMemMappedFile::Make(OpenParams && params)  noexcept -> SharedMemMappedFile
try
{
	auto mm = mem::file_mapped_memory::map_file(params.file_name);
	early_return(!mm, nullptr);

	return std::make_shared<WinMemoryMappedFileImp>(std::move(mm));
}
catch (...)
{
	std::cerr << "SharedWinMemMappedFile::Make() -> SharedMemMappedFile: catch exception!" << "\n";
	return nullptr;
}

std::string_view MemMappedRef::mem_string_view(IMemoryMappedFile& memMapFile)
{
	auto const * begin = asCharsConst(memMapFile.begin());
	auto const * end   = asCharsConst(memMapFile.end());

	return { begin, as<std::size_t>(std::distance(begin, end)) };
}

std::span<u8> MemMappedRef::mem_span(IMemoryMappedFile& memMapFile)
{
	auto * begin = asBytes(memMapFile.begin());
	auto * end   = asBytes(memMapFile.end());

	return { begin, as<std::size_t>(std::distance(begin, end)) };
}

//////////////////////////////////////////////////////////////////////////////////////

WinMemoryMappedFileImp::WinMemoryMappedFileImp(mem::file_mapped_memory&& mem) noexcept
	: _mem_mapped_file{ std::move(mem) }
	, _memory{ asBytes(_mem_mapped_file.begin()) }
{}

bool WinMemoryMappedFileImp::seek(ui64 offset) noexcept
{
	u8* begin    = asBytes(_mem_mapped_file.begin());
	u8* end_mem  = asBytes(_mem_mapped_file.end());
	u8* end_seek = begin + offset;

	early_return(end_seek > end_mem, false);

	_memory = begin + offset;

	return true;
}

i64 WinMemoryMappedFileImp::read(std::span<u8> data) noexcept
{
	EXPECTS(data.size() != 0, { -1ll });

	u8* end_mem = const_cast<u8*>(end());
	u8* current = const_cast<u8*>(memory());

	auto end_read = current + data.size();
	     end_read = std::min(end_read, end_mem);

	auto const readSize = end_read - current;
	early_return(readSize <= 0, 0ll);

	auto const try_result = safe_mmap_try([&]()
	{
		std::memcpy(data.data(), current, as<size_t>(readSize));
		_memory += readSize;
	});

	return try_result ? readSize : -1ll;
}

i64 WinMemoryMappedFileImp::write(std::span<u8 const> data) noexcept
{
	assert(!"WinMemoryMappedFileImp::Write(span) call !");
	return -1ll; // !!! not implemented
}
