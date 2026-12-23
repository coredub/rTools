#pragma once

#include <memory>
#include <iterator>
#include <string>

#include "types.h"

namespace mem
{
	class file_mapped_memory final
	{
		struct mem_map_data_impl;
		using  mem_map_data_unique_ptr = std::unique_ptr<file_mapped_memory::mem_map_data_impl>;

		mem_map_data_unique_ptr  _mem_data;
		const u8*                _begin{ nullptr };
		const u8*                _end{ nullptr };
		std::wstring             _file_name;

		file_mapped_memory(mem_map_data_unique_ptr io_data, const u8* b, const u8* e, std::wstring_view file_name) noexcept;

	public:
		~file_mapped_memory();
		file_mapped_memory() noexcept;

		NONCOPYABLE(file_mapped_memory);

		file_mapped_memory(file_mapped_memory&& r) noexcept;
		file_mapped_memory& operator=(file_mapped_memory&& r) noexcept;

		static file_mapped_memory map_file(std::wstring_view file_name) noexcept;

		void swap(file_mapped_memory& r) && noexcept;

		const u8*    begin()     const noexcept { return _begin; }
		const u8*    end()       const noexcept { return _end; }
		size_t       size()      const noexcept { return std::distance(begin(), end()); }
		std::wstring file_name() const noexcept { return _file_name; }

		explicit operator bool() const noexcept { return _begin != _end; }
	};
}
