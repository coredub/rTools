#include <doctest/doctest.h>

#include "common.h"
#include "mem/non_null_shared.h"

#include "mem/MemoryTools.h"
#include "rStream/DataStreamer.h"
#include "rFile/CommonFileUtils.h"

#include "rFile/platforms/rMemoryMappedFile.hpp"

#include <codecvt>
#include <locale>
#include <iostream>
#include <filesystem>

namespace fs = std::filesystem;

using std::move;
using std::cout;

using CFU = rfile::CommonFileUtils;

using rtools::ByteVector;
using rstreams::DataStreamer;
using rutil::MemoryReader;
using rfile::AutoMemoryMappedFile;

using Params = rfile::OpenParams;


struct Numbers
{
	int   sizeText = 0;
	ui64  sizeByteVector = 0;
};

struct Combo
{
	Numbers      numbers;
	std::string  text{ "[TestLoadFromMemory][TestLoadFromMemory][TestLoadFromMemory]" };
	ByteVector   byteVector;
};

struct TestLoadFromMemoryFixture
{
	std::wstring                   _rootDirPath{ L"./" };
	fs::path                       _tempDirPath{ _rootDirPath };
	rutil::NonNullSharedTempDir    _tempDir = *rutil::TempDir::MakeNonNullShared(_tempDirPath);
	rfile::NonNullSharedFile       _nNullTempFile = *CFU::MakeTemporaryFile(_tempDir);
	rstreams::NonNullSharedStream  _nNullTempFileStream = rfile::ToNonNullSharedStream(_nNullTempFile);

	std::wstring                   _tempFileName = _nNullTempFile->file_name();

	std::string                    _text4ByteVector{"std::memcpy is meant to be the fastest library routine for memory-to-memory copy."};

	Combo                          _structCombo;

	TestLoadFromMemoryFixture()
	{
		REQUIRE_FALSE(_tempDir == nullptr);
		REQUIRE_FALSE(_nNullTempFileStream == nullptr);

		_structCombo.byteVector             = MakeByteVector(asBytesSpan(_text4ByteVector));
		_structCombo.numbers.sizeText       = as<int>(_structCombo.text.size());
		_structCombo.numbers.sizeByteVector = as<ui64>(_structCombo.byteVector.size());
	}
};

TEST_CASE_FIXTURE(TestLoadFromMemoryFixture, "[TestLoadFromMemory]")
{
	cout << "\nRunning [TestLoadFromMemory][TestLoadFromMemory]..." << "\n";

	auto& sc = _structCombo;

	// write Combo struct to binary file
	{
		DataStreamer  streamer(*_nNullTempFileStream);
		              streamer << sc.numbers.sizeText << sc.numbers.sizeByteVector << sc.text << sc.byteVector;
		REQUIRE_FALSE(streamer.error());
	}

	_tempDir.reset();
	_nNullTempFile.reset();
	_nNullTempFileStream.reset();

	auto const autoMemMapFile = AutoMemoryMappedFile{}.Make(Params{}.Name(_tempFileName));
	CHECK(autoMemMapFile);

	Combo fromMemoryCombo;
	      fromMemoryCombo.text = {};
	auto& fmc = fromMemoryCombo;

	// load Combo struct from memory mapped file
	{
		MemoryReader memoryReader(autoMemMapFile->begin(), autoMemMapFile->size());
		             memoryReader >> fmc.numbers.sizeText >> fmc.numbers.sizeByteVector >> fmc.text >> fmc.byteVector;
	}

	auto const rescmpNumbers1 = (sc.numbers.sizeText       == fmc.numbers.sizeText);
	auto const rescmpNumbers2 = (sc.numbers.sizeByteVector == fmc.numbers.sizeByteVector);
	auto const rescmpText     = (sc.text                   == fmc.text);
	auto const rescmpVector   = (sc.byteVector             == fmc.byteVector);
	REQUIRE( (rescmpNumbers1 && rescmpNumbers2 && rescmpText && rescmpVector) == true );

	cout << "load from memory text:" << '\n';
	cout << fromMemoryCombo.text << '\n';

	cout << "load from memory vector:" << '\n';
	cout << to_sv(asBytesSpan(fromMemoryCombo.byteVector)) << '\n';
}
