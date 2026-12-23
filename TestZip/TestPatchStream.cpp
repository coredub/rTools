#include <doctest/doctest.h>

#include "TestZipArchiveFixture.h"

#include "common.h"
#include "mem/non_null_shared.h"

#include "rstream/StreamUtils.h"

#include "rFile/PatchStream.h"
#include "rFile/CommonFileUtils.h"

#include "rZip/rZipUtils.h"

#include <iostream>
#include <filesystem>

namespace fs = std::filesystem;

using std::cout;

using SU  = rstreams::StreamUtils;
using CFU = rfile::CommonFileUtils;

using rtools::ByteVector;
using rfile::ReadPatchStream;
using rfile::Patch;
using rfile::PatchStreamUtils;

using ZipParams = rzip::ZipEntryParams;
using ZU = rzip::ZipUtils;


struct TestPatchStreamFixture
{
	std::wstring                   _rootDirPath{ L"./" };
	fs::path                       _tempDirPath{ _rootDirPath };
	rutil::NonNullSharedTempDir    _tempDir = *rutil::TempDir::MakeNonNullShared(_tempDirPath);
	rstreams::NonNullSharedStream  _nNullTempFileStream = rfile::ToNonNullSharedStream(*CFU::MakeTemporaryFile(_tempDir));

	std::vector<rfile::Patch>      _originalPatches, _modifiedPatches, _randomPatches;
	std::string                    _strHelloWorld{ "Hello World" }, 
	                               _strHelloPatch{ "Hello Patch" };
	std::span<u8>                  _u8HelloWorld, _u8HelloPatch;
	ByteVector                     _byteVec4Read;

	const char* originalData = "World";
	const char* patchData    = "Patch";

	TestPatchStreamFixture()
	{
		REQUIRE_FALSE(_tempDir == nullptr);
		REQUIRE_FALSE(_nNullTempFileStream == nullptr);

		_u8HelloWorld = asBytesSpan(_strHelloWorld);
		_u8HelloPatch = asBytesSpan(_strHelloPatch);

		Patch originalPatch{.offset = 6};
		      originalPatch.bytes.resize(5);

		Patch modifiedPatch{.offset = 6};
		      modifiedPatch.bytes.resize(5);

		Patch randomPatch{.offset = 6};
		      randomPatch.bytes.resize(5);

		std::memcpy(originalPatch.bytes.data(), originalData, 5);
		std::memcpy(modifiedPatch.bytes.data(), patchData,    5);

		PatchStreamUtils::RandomFill(randomPatch);

		_originalPatches = { originalPatch };
		_modifiedPatches = { modifiedPatch };
		_randomPatches   = { randomPatch };

	}
};

struct TestZipPatchStreamFixture
	: public TestZipArchiveFixture
	, public TestPatchStreamFixture
{};


TEST_CASE_FIXTURE(TestPatchStreamFixture, "[TestPatchStream]")
{
cout << "\nRunning [TestPatchStream][TestPatchStream]..." << "\n";

	_nNullTempFileStream->write(_u8HelloWorld);

	SU::SeekBegin(*_nNullTempFileStream);
	REQUIRE(SU::ReadVectorData(*_nNullTempFileStream, _nNullTempFileStream->size(), _byteVec4Read));
	auto rescmp = memcmp(_u8HelloWorld.data(), _byteVec4Read.data(), 11);
	REQUIRE(rescmp == 0);

	cout << to_sv(asBytesSpan(_byteVec4Read)) << '\n'; // "Hello World"

	auto const signature = PatchStreamUtils::ExtractSignature(*_nNullTempFileStream, 5);
	CHECK(bool(signature));

	cout << "\nsignature ==" << std::flush << to_sv(asBytesSpan(*signature)) << std::flush << "\n\n";

	auto  expectedPatchStream = ReadPatchStream::MakeNonNullShared(_nNullTempFileStream, _modifiedPatches);
	CHECK(expectedPatchStream);

	auto patchStream = std::move(*expectedPatchStream);

	SU::SeekBegin(*patchStream);
	REQUIRE(SU::ReadVectorData(*patchStream, patchStream->size(), _byteVec4Read));
	rescmp = memcmp(_u8HelloPatch.data(), _byteVec4Read.data(), 11);
	REQUIRE(rescmp == 0);

	cout << to_sv(asBytesSpan(_byteVec4Read)) << '\n'; // "Hello Patch"

	auto  expectedRandomPatchStream = ReadPatchStream::MakeNonNullShared(_nNullTempFileStream, _randomPatches);
	CHECK(expectedRandomPatchStream);

	auto randomPatchStream = std::move(*expectedRandomPatchStream);

	SU::SeekBegin(*randomPatchStream);
	REQUIRE(SU::ReadVectorData(*randomPatchStream, randomPatchStream->size(), _byteVec4Read));
	cout << to_sv(asBytesSpan(_byteVec4Read)) << '\n'; // "Hello *****"
}


/*
// Сделать - "[TestPatchZipFileStream]"  !!!!!!!!!
TEST_CASE_FIXTURE(TestZipPatchStreamFixture, "[TestPatchZipFileStream]")
{
	cout << "\nRunning [TestPatchZipFileStream][TestPatchZipFileStream]..." << "\n";

	_nNullTempFileStream->write(_u8HelloWorld);

	SU::SeekBegin(*_nNullTempFileStream);
	auto const size = _nNullTempFileStream->size();

	auto const inZipfileName = _fileName;

	//////////////////////////////////////////////////////////////////
	// Make Zip file
	REQUIRE(_zip);
	auto nNullZip = *mem::CloneToNonNullShared(_zip);

	CHECK(nNullZip->add(_fileName, _nNullTempFileStream, ZipParams{}));

	CHECK(nNullZip->files_count() == 0);
	REQUIRE(nNullZip->save(nullptr));
	CHECK(nNullZip->files_count() == 1);
	//////////////////////////////////////////////////////////////////

	auto zipStreamExpected = ZU::OpenZipStream(nNullZip, inZipfileName, "");
	CHECK(bool(zipStreamExpected));

	auto nNullZipStream = std::move(*zipStreamExpected);

	nNullZip.reset();
	CloseZipArchive();

	auto  expectedPatchStream = ReadPatchStream::MakeNonNullShared(nNullZipStream, _modifiedPatches);
	CHECK(expectedPatchStream);

	auto patchStream = std::move(*expectedPatchStream);
	auto const sz = patchStream->size();

	SU::SeekBegin(*patchStream);
	REQUIRE(SU::ReadVectorData(*patchStream, patchStream->size(), _byteVec4Read));
	auto rescmp = memcmp(_u8HelloPatch.data(), _byteVec4Read.data(), 11);
	REQUIRE(rescmp == 0);

	cout << to_sv(asBytesSpan(_byteVec4Read)) << '\n'; // "Hello Patch"

	auto  expectedRandomPatchStream = ReadPatchStream::MakeNonNullShared(nNullZipStream, _randomPatches);
	CHECK(expectedRandomPatchStream);

	auto randomPatchStream = std::move(*expectedRandomPatchStream);

	SU::SeekBegin(*randomPatchStream);
	REQUIRE(SU::ReadVectorData(*randomPatchStream, randomPatchStream->size(), _byteVec4Read));
	cout << to_sv(asBytesSpan(_byteVec4Read)) << '\n'; // "Hello *****"
}
*/