#pragma once

#include "api.h"
#include "types.h"
#include "mem/rmemory.h"
#include "mem/non_null_shared.h"
#include <span>

namespace rstreams
{
	class IStream
	{
	public:
		rAPI virtual ~IStream() = default;

		rAPI virtual ui64   size() const noexcept = 0;
		rAPI virtual ui64   pos() const noexcept = 0;
		rAPI virtual bool   seek(ui64 offset) noexcept = 0;
		rAPI virtual i64    read(std::span<u8> data) noexcept = 0;
		rAPI virtual i64    write(std::span<u8 const> data) noexcept = 0;
	};

	using UniqueStream        = std::unique_ptr<IStream>;
	using SharedStream        = std::shared_ptr<IStream>;
	using NonNullSharedStream = mem::non_null_shared<IStream>;
	using AutoStream          = mem::auto_unique_ptr<IStream>;
}
