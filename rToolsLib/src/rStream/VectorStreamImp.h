#pragma once

#include "rStream/iStream.h"
#include "rStream/ValidateStream.h"

namespace rstreams
{
	class VectorStreamImp final
		: public IStream
	{
	private:
		rtools::ByteVector*  _byteVector;
		ui64                 _pos{ 0 };

	public:
		virtual ~VectorStreamImp() override = default;
		VectorStreamImp(rtools::ByteVector* vector) noexcept;

		ui64   size() const noexcept override      { return ui64(_byteVector->size()); }
		ui64   pos()  const noexcept override      { return _pos; }
		bool   seek(ui64 offset) noexcept override { return ValidateStream::check_seek(offset, _byteVector->size(), _pos); }
		i64    read(std::span<u8> data) noexcept override;
		i64    write(std::span<u8 const> data) noexcept override;
	};
}
