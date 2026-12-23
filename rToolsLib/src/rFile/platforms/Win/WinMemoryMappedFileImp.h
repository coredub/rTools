#pragma once

#include "rFile/iMemoryMappedFile.h"
#include "rFile/fileMapping.h"

#include "common.h"

namespace rfile::rwin
{
	class WinMemoryMappedFileImp final 
		: public IMemoryMappedFile
	{
		mem::file_mapped_memory  _mem_mapped_file;
		u8*                      _memory{ nullptr };

	public:
		~WinMemoryMappedFileImp() override = default;

		WinMemoryMappedFileImp() = delete;
		WinMemoryMappedFileImp(mem::file_mapped_memory&& mem) noexcept;

		NONCOPYABLE(WinMemoryMappedFileImp);
		WinMemoryMappedFileImp(WinMemoryMappedFileImp&&) = delete;
		WinMemoryMappedFileImp& operator=(WinMemoryMappedFileImp&&) noexcept = default;

		ui64 size() const noexcept override  { return as<ui64>(_mem_mapped_file.size()); }
		ui64 pos()  const noexcept override  { return as<ui64>(std::distance(begin(), memory())); }
		bool seek(ui64 offset) noexcept override;
		i64  read(std::span<u8> data) noexcept override;
		i64  write(std::span<u8 const> data) noexcept override;

		rAPI std::wstring  file_name() const noexcept override { return _mem_mapped_file.file_name(); }

		rAPI const u8* begin()  const noexcept override { return _mem_mapped_file.begin(); };
		rAPI const u8* end()    const noexcept override { return _mem_mapped_file.end(); };
		rAPI const u8* memory() const noexcept override { return _memory; }
	};
}
