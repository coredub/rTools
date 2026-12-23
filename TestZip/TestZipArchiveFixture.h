#pragma once

#include <doctest/doctest.h>

#include "common.h"
#include "rZip/rZip.h"
#include "rStream/VectorStream.h"
#include "rFile/platforms/FileUtils.h"

struct TestZipArchiveFixture
{
	u8 codeO = as<u8>('o');
	u8 codeE = as<u8>('e');

	std::string                     _tempZipName;
	rzip::SharedZipArchive          _zip;
	rtools::ByteVector              _byteVecForRead30, _byteVecForRead20;
	rtools::ByteVector              _byteVec30 = rtools::ByteVector(30, codeO), _byteVec20 = rtools::ByteVector(20, codeE);
	rstreams::SharedStream          _streamFromByteVec30 = rstreams::SharedVectorStream::Make(FWD(_byteVec30)),
	                                _streamFromByteVec20 = rstreams::SharedVectorStream::Make(FWD(_byteVec20));
	rstreams::NonNullSharedStream   _nNullStreamVec30 = *mem::CloneToNonNullShared(_streamFromByteVec30),
	                                _nNullStreamVec20 = *mem::CloneToNonNullShared(_streamFromByteVec20);


	const std::string          _zipFileName{ "testCreateZip.zip" };
	const std::string          _fileName{ "testFile01.mov" }, _subFolderFileName{ "directory/testFile02.mov" };
	const std::string          _directoryName{ "directory/" };
	const std::string          _passWord1{ "PassWord1" }, _passWord2{ "PassWord2" };

	~TestZipArchiveFixture()
	{
		CloseZipArchive();
	}

	TestZipArchiveFixture()
	{
		using FU = rfile::FileUtils;

		REQUIRE_FALSE(_streamFromByteVec30 == nullptr);
		REQUIRE_FALSE(_streamFromByteVec20 == nullptr);

		_tempZipName = GetTempFileName(_zipFileName);

		if (FU::DoesFileExist(_tempZipName))
			FU::RemoveFile(_tempZipName);

		OpenZipArchive();
	}

	std::string GetTempFileName(const std::string& zipFileName)
	{
		std::string tempFileName = "./"; // = WFU::MakeUniqueFilePath();
		tempFileName += zipFileName;
		return tempFileName;
	}

	void OpenZipArchive()
	{
		_zip = rzip::IZipArchive::make(_tempZipName);
		REQUIRE_FALSE(_zip == nullptr);
	}

	void CloseZipArchive()
	{
		_zip.reset();
	}
};
