#pragma once

#include "rFile/PatchStream.h"

namespace rfile
{
	template <typename StreamInterface, typename StreamImplementation>
	class ReadPatchStreamImplementation : public StreamInterface
	{
	protected:
		StreamImplementation _stream{nullptr};
		std::vector<Patch>   _patches;

	public:
		using SharedStreamType = StreamImplementation;

		rAPI ~ReadPatchStreamImplementation( ) = default;
		ReadPatchStreamImplementation( StreamImplementation stream, const std::vector<Patch>& patches )
			: _stream{ stream }, _patches{ patches } {}

		rAPI ui64   size() const noexcept override                    { return _stream->size( ); }
		rAPI ui64   pos()  const noexcept override                    { return _stream->pos();   }
		rAPI bool   seek(ui64 offset) noexcept override               { return _stream->seek(offset); }
		rAPI i64    write(std::span<u8 const> data) noexcept override { return _stream->write(data); }
		rAPI i64    read(std::span<u8> data) noexcept override
		{
			auto const pos = _stream->pos();
			auto const res = _stream->read(data);
			if (res < 0)
				return res;

			if (data.size() != 0)
			{
				for (auto& patch : _patches)
					if (!PatchStreamUtils::Apply(patch, pos, data))
						return -1;
			}

			return res;
		}
	};

	using ReadPatchStreamImp              = ReadPatchStreamImplementation<rstreams::IStream, rstreams::SharedStream>;
	using ReadPatchFileStreamSemiAbstract = ReadPatchStreamImplementation<IFile, SharedFile>;

	class ReadPatchFileStreamImp final : public ReadPatchFileStreamSemiAbstract
	{
	public:
		ReadPatchFileStreamImp( ReadPatchFileStreamSemiAbstract::SharedStreamType stream, const std::vector<Patch>& patches )
			: ReadPatchFileStreamSemiAbstract( stream, patches )
		{}

		rAPI std::wstring  file_name() const noexcept override { return _stream->file_name( ); }
	};

	using ReadPatchZipFileStreamSemiAbstract = ReadPatchStreamImplementation<rzip::IZipFileStream, rzip::SharedZipFileStream>;

	class ReadPatchZipFileStreamImp final : public ReadPatchZipFileStreamSemiAbstract
	{
	public:
		ReadPatchZipFileStreamImp( ReadPatchZipFileStreamSemiAbstract::SharedStreamType stream, const std::vector<Patch>& patches )
			: ReadPatchZipFileStreamSemiAbstract( stream, patches )
		{}

		rAPI std::wstring  file_name()     const noexcept override { return _stream->file_name( ); }
		rAPI bool          is_compressed() const noexcept override { return _stream->is_compressed(); };
	};
}