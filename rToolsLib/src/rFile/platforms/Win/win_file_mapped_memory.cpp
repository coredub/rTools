#include "rFile/fileMapping.h"
#include "RAII/handle_holder.h"
#include "common.h"
#include "early_return.h"

#include <new>
#include <utility>
#include <string>
#include <sstream>
#include <cassert>

#include <win32/io.h>
#include <win32/file.h>

#include "WinUtils/WinUtils.h"


using namespace mem;
using WU = rtools::WinUtils;

struct win32_handle_traits
{
	using type = ::HANDLE;
	static void destroy(type v) { ::CloseHandle(v); }
};

struct file_handle_traits final : public win32_handle_traits
{
	static constexpr type default_value() { return INVALID_HANDLE_VALUE; }
};

struct memory_handle_traits final : public win32_handle_traits
{
	// yes, NULL, not INVALID_HANDLE_VALUE, see MSDN
	static constexpr type default_value() { return NULL; }
};

struct memory_view_handle_traits final
{
	using type = const u8 *;
	static constexpr type  default_value() { return nullptr; }
	static void            destroy(type v) { ::UnmapViewOfFile(v); }
};

using file_handle        = RAII::handle_holder<file_handle_traits>;
using memory_handle      = RAII::handle_holder<memory_handle_traits>;
using memory_view_handle = RAII::handle_holder<memory_view_handle_traits>;

/////////////////////////////////////////////////////////////////////////

struct file_mapped_memory::mem_map_data_impl final
{
	file_handle         _file;
	memory_handle       _mapping;
	memory_view_handle  _mapped_ptr;
};

file_mapped_memory::~file_mapped_memory() = default;

file_mapped_memory::file_mapped_memory() noexcept = default;

file_mapped_memory::file_mapped_memory(mem_map_data_unique_ptr mem_data, const u8 * b, const u8 * e, std::wstring_view file_name) noexcept
	: _mem_data{ std::move(mem_data) }
	, _begin{ b }
	, _end  { e }
	, _file_name(file_name.begin(), file_name.end())
{}

file_mapped_memory::file_mapped_memory(file_mapped_memory&& r) noexcept
	: _mem_data{ std::move(r._mem_data) }
	, _begin{ std::exchange(r._begin, nullptr) }
	, _end  { std::exchange(r._end, nullptr) }
	, _file_name( std::move(r._file_name) )
{}

file_mapped_memory& file_mapped_memory::operator=(file_mapped_memory&& r) noexcept
{
	assert(this != std::addressof(r) && "file_mapped_memory::operator=(r): ! this == &r");
	file_mapped_memory(std::move(r)).swap(*this);
	return *this;
}

void file_mapped_memory::swap(file_mapped_memory& r) && noexcept
{
	using std::swap;

	swap(_mem_data,  r._mem_data);
	swap(_begin,     r._begin);
	swap(_end,       r._end);
	swap(_file_name, r._file_name);
}

file_mapped_memory file_mapped_memory::map_file(std::wstring_view file_name) noexcept
try
{
	auto handle_error = [file_name](std::string_view what)
	{
		std::ostringstream   ss;
		ss << "map_file(): - " << what << " failed, fname = " << WU::FromWideString(file_name) 
		   << ", last_error: " << WU::GetLastErrorAsString();
		assert(!"file_mapped_memory::map_file(): !handle_error()");
		return file_mapped_memory{ nullptr, nullptr, nullptr, WU::ToWideString(ss.str()) };
	};

	auto h = mem_map_data_unique_ptr{ new mem_map_data_impl() }; //auto h = std::make_unique<mem_map_data_impl>(); ???????

	DWORD AccessMode  = GENERIC_READ;
	DWORD ShareMode   = 0;
	DWORD HowToCreate = OPEN_EXISTING;
	DWORD Attributes  = FILE_ATTRIBUTE_NORMAL; // FILE_FLAG_SEQUENTIAL_SCAN;

	h->_file = file_handle{ ::CreateFileW(std::wstring(file_name).c_str(), AccessMode, ShareMode, nullptr, HowToCreate, Attributes, nullptr)};
	early_return( !h->_file, 
	              handle_error("::CreateFileW()") );

	LARGE_INTEGER  li_file_size{ 0 };
	auto const     resSize = ::GetFileSizeEx(h->_file, &li_file_size);
	early_return( !resSize, 
	              handle_error("::GetFileSizeEx()") );

	auto const file_size = as<size_t>(li_file_size.QuadPart);

	h->_mapping = memory_handle{ ::CreateFileMappingW(h->_file, nullptr, PAGE_READONLY, 0, 0, nullptr) };
	early_return( !h->_mapping, 
	              handle_error("::CreateFileMappingW()") );

	h->_mapped_ptr = memory_view_handle{ as<const u8*>(::MapViewOfFile(h->_mapping, FILE_MAP_READ, 0, 0, 0)) };
	early_return( !h->_mapped_ptr, 
	              handle_error("::MapViewOfFile()") );

	auto const b = h->_mapped_ptr.get();
	auto const e = b + file_size;

	return { std::move(h), b, e, std::wstring{file_name} };
}
catch (...)
{
	return { nullptr, nullptr, nullptr, L"file_mapped_memory::map_file(): exception!" };
}
