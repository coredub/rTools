#pragma once

#include "rStream/iStream.h"
#include "common.h"

#include <algorithm>
#include <cassert>

namespace rstreams
{
	struct ValidateStream final
	{
		static bool check_seek(ui64 offset, ui64 size, ui64& pos)
		{
			pos = (std::min)(offset, size);
			return true;
		}

		static bool check_data_size(const u8* data, ui64 size)
		{
			auto const precondition = (data && size != 0);
			assert( precondition && "check_data_size(): !( data && size != 0 )");

			return precondition;
		}

		static bool CheckReadStream(IStream& stream)
		{
			return stream.size() > 0ull;
		}

		static bool CheckReadStream(IStream* stream)
		{
			return stream 
				&& CheckReadStream(*stream);
		}

		static bool CheckReadStream(SharedStream stream)
		{
			return stream 
				&& CheckReadStream(*stream);
		}

		static bool CheckWriteStream(SharedStream stream)
		{
			return stream != nullptr;
		}

		static bool CheckReadStreamOffset(IStream& stream, ui64 offset)
		{
			return true
				&& stream.size() > 0ull
				&& offset <= stream.size();
		}

		static bool CheckReadStreamOffset(SharedStream stream, ui64 offset)
		{
			return stream 
				&& CheckReadStreamOffset(*stream, offset);
		}

		static i64 RemainingBytes(ui64 pos, ui64 blockDataSize, ui64 streamSize)
		{
			auto   endPos         = (std::min)(pos + blockDataSize, streamSize);
			i64    remainingBytes = as<ui64>(endPos) - pos;
			return remainingBytes;
		}
	};
}
