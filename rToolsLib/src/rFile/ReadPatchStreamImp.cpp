#include "ReadPatchStreamImp.h"

//#include <gsl/gsl-lite.hpp>
#include <cassert>
#include "Expects_Ensures.h"

using namespace rstreams;
using namespace rfile;

auto ReadPatchStream::MakeShared(NonNullSharedStream stream, const std::vector<Patch>& patches) -> rstreams::SharedStream
{
	auto const precondition = !patches.empty();
	EXPECTS(precondition, nullptr);

	return std::make_shared<ReadPatchStreamImp>(stream, patches);
}

auto ReadPatchStream::MakeNonNullShared(rstreams::NonNullSharedStream stream, const std::vector<Patch>& patches) noexcept
	-> std::expected<rstreams::NonNullSharedStream, std::string>
{
	auto expected = mem::ToNonNullShared(MakeShared(stream, patches));
	EXPECTS(expected, 
	        std::unexpected("ReadPatchStream::MakeNonNullShared(stream, patches): error MakeShared(stream, patches)"));

	return *expected;
}

auto ReadPatchFileStream::MakeShared(NonNullSharedFile fileStream, const std::vector<Patch>& patches) -> SharedFile
{
	auto const precondition = !patches.empty();
	EXPECTS(precondition, nullptr);

	return std::make_shared<ReadPatchFileStreamImp>(fileStream, patches);
}

auto ReadPatchFileStream::MakeNonNullShared(NonNullSharedFile fileStream, const std::vector<Patch>& patches) noexcept
	-> std::expected<rfile::NonNullSharedFile, std::string>
{
	auto expected = mem::ToNonNullShared(MakeShared(fileStream, patches));
	EXPECTS(expected,
	        std::unexpected("ReadPatchFileStream::MakeNonNullShared(fileStream, patches): error MakeShared(fileStream, patches)"));

	return *expected;
}

auto ReadPatchZipFileStream::MakeShared(rzip::NonNullSharedZipFileStream zipFileStream, const std::vector<Patch>& patches)
	-> rzip::SharedZipFileStream
{
	auto const precondition = !patches.empty();
	EXPECTS(precondition, nullptr);

	return std::make_shared<ReadPatchZipFileStreamImp>(zipFileStream, patches);
}

auto ReadPatchZipFileStream::MakeNonNullShared(rzip::NonNullSharedZipFileStream zipFileStream, const std::vector<Patch>& patches) noexcept
	-> std::expected<rzip::NonNullSharedZipFileStream, std::string>
{
	auto expected = mem::ToNonNullShared(MakeShared(zipFileStream, patches));
	EXPECTS(expected,
	        std::unexpected("ReadPatchZipFileStream::MakeNonNullShared(zipFileStream, patches): error MakeShared(zipFileStream, patches)"));

	return *expected;
}
