#pragma once

#include "rFile/iFile.h"

namespace rfile
{
	class IMemoryMapped
	{
	public:
		rAPI virtual const u8* begin()  const noexcept = 0;
		rAPI virtual const u8* end()    const noexcept = 0;
		rAPI virtual const u8* memory() const noexcept = 0;
	};

	class IMemoryMappedFile
		: public IFile
		, public IMemoryMapped
	{};

	using UniqueMemMappedFile        = std::unique_ptr<IMemoryMappedFile>;
	using SharedMemMappedFile        = std::shared_ptr<IMemoryMappedFile>;
	using AutoMemMappedFile          = mem::auto_unique_ptr<IMemoryMappedFile>;
	using NonNullSharedMemMappedFile = mem::non_null_shared<IMemoryMappedFile>;

	struct MemMappedRef
	{
		[[nodiscard]] static std::string_view mem_string_view(IMemoryMappedFile& memMapFile);
		[[nodiscard]] static std::span<u8>    mem_span(IMemoryMappedFile& memMapFile);
	};
}
