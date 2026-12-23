#include <doctest/doctest.h>

#include "mem/non_null_shared.h"

#include "RAII/ScopeGuard.h"

#include "rStream/VectorStream.h"
#include "rstream/StreamUtils.h"
#include "rStream/MemoryStream.h"

#include "rFile/platforms/rFile.hpp"
#include "rFile/platforms/rMemoryMappedFile.hpp"
#include "rFile/platforms/FileUtils.h"
#include "rFile/PatchStream.h"

#include "rutil/VectorUtils.h"

#include "rZip/rZip.h"
#include "rZip/rZipUtils.h"

#include "dbg/dbgUtils.h"

#include "TestZipArchiveFixture.h"

#include <utility>
#include <iostream>

#include <memory>


#include <string>
#include <codecvt>
#include <locale>

using std::cout;

using rtools::ByteVector;

using VU = rtools::VectorUtils;
using SU = rstreams::StreamUtils;
using FU = rfile::FileUtils;
using ZU = rzip::ZipUtils;

using namespace rfile;
using rfile::SharedFile;
using rfile::AutoFile;
using rfile::ScopedFileBox;
using rfile::PatchStreamUtils;
using rstreams::SharedStream;
using rstreams::SharedVectorStream;
using rstreams::AutoMemoryStream;

using Params    = rfile::OpenParams;
using ZipParams = rzip::ZipEntryParams;

using RAII::Finally;


static std::wstring _ToWideString(const std::string& s)
{
	return std::wstring_convert<std::codecvt_utf8<wchar_t>>().from_bytes(s);
}


TEST_CASE_FIXTURE( TestZipArchiveFixture,
                   "[zip][Test-Create-Empty]" )
{
	REQUIRE(_zip->files_count() == 0);
}

TEST_CASE_FIXTURE( TestZipArchiveFixture,
                  "[zip][Test-Add-File]" )
{
	CHECK(_zip->add( _fileName, _streamFromByteVec30, ZipParams{}));

	CHECK(_zip->files_count() == 0);
	REQUIRE(_zip->save(nullptr));
	CHECK(_zip->files_count() == 1);
}

TEST_CASE_FIXTURE( TestZipArchiveFixture,
                   "[zip][Test-Add-Directory]" )
{
	SharedStream   streamNULL;

	//CHECK( _zip->add(_directoryName, streamNULL, ZipParams{}));
	CHECK(_zip->add(_directoryName, streamNULL, ZipParams{}.Compress()));

	CHECK(_zip->files_count() == 0);
	REQUIRE(_zip->save(nullptr));
	CHECK(_zip->files_count() == 1);

	CHECK(_zip->add( _subFolderFileName, _streamFromByteVec20, ZipParams{}.Compress()));
	REQUIRE(_zip->save(nullptr));
	CHECK(_zip->files_count() == 2);

	auto directoryName = _zip->file_name(0);
	REQUIRE(directoryName == _directoryName);

	auto zipStream = _zip->open(_directoryName, "");
	REQUIRE(zipStream == nullptr);

	REQUIRE(_zip->change(_directoryName, streamNULL, ZipParams{}));  // "Delete directory in zip archive";
	REQUIRE(_zip->save(nullptr));
	CHECK(_zip->files_count() == 1);

	auto name = _zip->file_name(0);
	REQUIRE_FALSE(name == _directoryName);
	REQUIRE(      name == _subFolderFileName);

	auto zipSubFolderStream = _zip->open(_subFolderFileName, "");
	REQUIRE_FALSE(zipSubFolderStream == nullptr);
	CHECK(zipSubFolderStream->size() == 20);
}

TEST_CASE_FIXTURE( TestZipArchiveFixture,
                   "[zip][Test-Add-Files]" )
{
	CHECK(_zip->add( _fileName, _streamFromByteVec30, ZipParams{}));
	CHECK(_zip->add( _subFolderFileName, _streamFromByteVec20, ZipParams{}));

	CHECK(_zip->files_count() == 0);
	REQUIRE(_zip->save(nullptr));
	CHECK(_zip->files_count() == 2);
}

TEST_CASE_FIXTURE( TestZipArchiveFixture,
                   "[zip][Test-Add-Files-Equal-Name]" )
{
	CHECK(_zip->add( _fileName, _streamFromByteVec30, ZipParams{}));
	CHECK(_zip->add( _fileName, _streamFromByteVec20, ZipParams{}));

	CHECK(_zip->files_count() == 0);
	REQUIRE(_zip->save( nullptr ) );
	CHECK(_zip->files_count() == 1);

	auto zipStream = _zip->open(_fileName, "");
	REQUIRE_FALSE(zipStream == nullptr);
	CHECK(zipStream->size() == 20);
}

TEST_CASE_FIXTURE( TestZipArchiveFixture,
                   "[zip][Test-Open-File]" )
{
	REQUIRE(_zip);
	auto nNullZip = *mem::CloneToNonNullShared(_zip);

	CHECK(nNullZip->add( _fileName, _streamFromByteVec30, ZipParams{}));

	CHECK(nNullZip->files_count() == 0);
	REQUIRE(nNullZip->save( nullptr ) );
	CHECK(nNullZip->files_count() == 1);

	auto const inZipfileName = _fileName;

	auto zipStreamExpected = mem::ToNonNullShared(nNullZip->open(inZipfileName, ""));
	CHECK(bool(zipStreamExpected));

	auto nNullZipStream = std::move(*zipStreamExpected);

	nNullZip.reset();
	CloseZipArchive();

	CHECK(nNullZipStream->pos() ==  0);

	//auto nNullStream = rzip::ToNonNullSharedStream(nNullZipStream);

	REQUIRE(SU::ReadVectorData(*nNullZipStream, nNullZipStream->size( ), _byteVecForRead30));

	auto const rescmp = ::memcmp( _byteVec30.data(), _byteVecForRead30.data(), _byteVecForRead30.size());
	REQUIRE(rescmp == 0);

	REQUIRE(nNullZipStream->size()   == 30);
	REQUIRE(nNullZipStream->seek(0) == true);
	REQUIRE(nNullZipStream->pos()    == 0);
}

TEST_CASE_FIXTURE( TestZipArchiveFixture,
                   "[zip][Test-Copy-File]" )
{
	REQUIRE(_zip);
	auto nNullZip = *mem::CloneToNonNullShared(_zip);

	CHECK(nNullZip->add(_fileName, _streamFromByteVec30, ZipParams{}));

	CHECK(nNullZip->files_count() == 0);
	REQUIRE(nNullZip->save(nullptr));
	CHECK(nNullZip->files_count() == 1);

	auto const autoMemoryStream = AutoMemoryStream{}.Make();
	REQUIRE_FALSE(autoMemoryStream == nullptr);

	auto nNullMemoryStream = *mem::MakeNonNullPaleShared(autoMemoryStream.get());

	auto zipStreamExpected = mem::ToNonNullShared(nNullZip->open(_fileName, ""));
	CHECK(bool(zipStreamExpected));

	auto nNullZipBinStream = std::move(*zipStreamExpected);

	bool resCopy = ZU::CopyZipStream(nNullZipBinStream, 0, nNullZipBinStream->size(), nNullMemoryStream);
	REQUIRE(resCopy == true);

	auto const streamSize = nNullMemoryStream->size();
	REQUIRE(streamSize == 30);

	nNullMemoryStream->seek(0);

	REQUIRE(SU::ReadVectorData(*nNullMemoryStream, nNullMemoryStream->size(), _byteVecForRead30));

	auto const rescmp = ::memcmp(_byteVec30.data(), _byteVecForRead30.data(), _byteVecForRead30.size());
	REQUIRE(rescmp == 0);
}

TEST_CASE_FIXTURE( TestZipArchiveFixture,
                  "[zip][Test-MediumSizedCopyFile-WithDeflate]" )
{
	auto const codeZ = as<u8>('z');
	
	auto mediumSizedData = ByteVector(10 * 1024 * 1024, codeZ);
	VU::RandomFill( std::begin(mediumSizedData), std::end(mediumSizedData));

	auto const mediumSizedStream = rstreams::SharedVectorStream::Make(FWD(mediumSizedData));
	REQUIRE_FALSE(mediumSizedStream == nullptr);

	REQUIRE(_zip);
	auto nNullZip = *mem::CloneToNonNullShared(_zip);

	auto const inZipFileName = std::string{"mediumSizedFile.bin"};

	CHECK( nNullZip->add(inZipFileName, mediumSizedStream, ZipParams{}.Compress().CompressLevel(9)));

	CHECK(nNullZip->files_count() == 0);
	REQUIRE(nNullZip->save(nullptr));
	CHECK(nNullZip->files_count() == 1);

	auto const autoMemoryStream = AutoMemoryStream{}.Make();
	REQUIRE_FALSE(autoMemoryStream == nullptr);

	auto nNullMemoryStream = *mem::MakeNonNullPaleShared(autoMemoryStream.get());

	auto zipStreamExpected = mem::ToNonNullShared(nNullZip->open(inZipFileName, ""));
	CHECK(bool(zipStreamExpected));

	auto nNullZipBinStream = std::move(*zipStreamExpected);

	bool resCopy = ZU::CopyZipStream(nNullZipBinStream, 10, nNullZipBinStream->size() - 20, nNullMemoryStream);
	REQUIRE(resCopy == true);

	auto const streamSize = nNullMemoryStream->size();
	REQUIRE( streamSize == ui64(mediumSizedData.size() - 20));

	nNullMemoryStream->seek(0);

	ByteVector readData;
	REQUIRE(SU::ReadVectorData(*nNullMemoryStream, nNullMemoryStream->size(), readData));

	auto const rescmp = ::memcmp(mediumSizedData.data() + 10, readData.data(), mediumSizedData.size() - 20);
	REQUIRE(rescmp == 0);
}

TEST_CASE_FIXTURE( TestZipArchiveFixture,
                  "[zip][Test-Change-File]" )
{
	REQUIRE(_zip);
	auto nNullZip = *mem::CloneToNonNullShared(_zip);

	CHECK(nNullZip->add(_fileName, _streamFromByteVec30, ZipParams{}));

	CHECK(nNullZip->files_count() == 0);
	REQUIRE(nNullZip->save(nullptr));
	CHECK(nNullZip->files_count() == 1);

	CHECK(nNullZip->change(_fileName, _streamFromByteVec20, ZipParams{}));
	REQUIRE(nNullZip->save(nullptr));
	CHECK(nNullZip->files_count() == 1);

	CHECK(nNullZip->add(_subFolderFileName, _streamFromByteVec30, ZipParams{}));
	REQUIRE(nNullZip->save(nullptr));
	CHECK(nNullZip->files_count() == 2);

	auto zipStreamExpected = ZU::OpenZipStream(nNullZip,_fileName, "");
	CHECK(bool(zipStreamExpected));

	auto nNullZipStream = std::move(*zipStreamExpected);

	nNullZip.reset();
	CloseZipArchive();

	CHECK(nNullZipStream->size() == 20);
	CHECK(nNullZipStream->pos() == 0);

	REQUIRE(SU::ReadVectorData(*nNullZipStream, nNullZipStream->size(), _byteVecForRead20));

	auto const rescmp = ::memcmp(_byteVec20.data(), _byteVecForRead20.data(), _byteVecForRead20.size());
	REQUIRE(rescmp == 0);
}

TEST_CASE_FIXTURE(TestZipArchiveFixture,
                  "[zip][ZipUtils::OpenZipStream]")
{
	REQUIRE(_zip);
	auto nNullZip = *mem::CloneToNonNullShared(_zip);

	CHECK(nNullZip->add(_fileName, _streamFromByteVec20, ZipParams{}));

	CHECK(nNullZip->files_count() == 0);
	REQUIRE(nNullZip->save(nullptr));
	CHECK(nNullZip->files_count() == 1);

	auto zipStreamExpected = ZU::OpenZipStream(nNullZip, _fileName, "");
	CHECK(bool(zipStreamExpected));

	auto nNullZipStream = std::move(*zipStreamExpected);

	nNullZip.reset();
	CloseZipArchive();

	CHECK(nNullZipStream->size() == 20);
	CHECK(nNullZipStream->pos() == 0);

	REQUIRE(SU::ReadVectorData(*nNullZipStream, nNullZipStream->size(), _byteVecForRead20));

	auto const rescmp = ::memcmp(_byteVec20.data(), _byteVecForRead20.data(), _byteVecForRead20.size());
	REQUIRE(rescmp == 0);
}

TEST_CASE_FIXTURE( TestZipArchiveFixture,
                  "[zip][Test-Delete-File]" )
{
	REQUIRE(_zip);
	auto nNullZip = *mem::CloneToNonNullShared(_zip);

	CHECK(nNullZip->add( _fileName, _streamFromByteVec30, {}) );

	CHECK(nNullZip->files_count() == 0);
	REQUIRE(nNullZip->save(nullptr));
	CHECK(nNullZip->files_count() == 1);

	CHECK(nNullZip->add( _subFolderFileName, _streamFromByteVec20, {}) );
	REQUIRE(nNullZip->save(nullptr));
	CHECK(nNullZip->files_count() == 2);

	//REQUIRE( _zip->change(_fileName, {}, {} ));
	REQUIRE(nNullZip->change(_fileName, rstreams::SharedStream{}, ZipParams{}) );

	CHECK(nNullZip->files_count() == 2);
	REQUIRE(nNullZip->save(nullptr));
	CHECK_MESSAGE(nNullZip->files_count() == 1, "Success delete file from zip archive");
}

TEST_CASE_FIXTURE( TestZipArchiveFixture,
                  "[zip][ZipUtils::DeleteZipStream]" )
{
	REQUIRE(_zip);
	auto nNullZip = *mem::CloneToNonNullShared(_zip);

	CHECK(nNullZip->add(_fileName, _streamFromByteVec30, ZipParams{}));

	CHECK(nNullZip->files_count() == 0);
	REQUIRE(nNullZip->save(nullptr));
	CHECK(nNullZip->files_count() == 1);

	CHECK(nNullZip->add(_subFolderFileName, _streamFromByteVec20, ZipParams{}));
	REQUIRE(nNullZip->save(nullptr));
	CHECK(nNullZip->files_count() == 2);

	REQUIRE(ZU::DeleteZipStream(nNullZip,_fileName) == true);
	CHECK_MESSAGE(nNullZip->files_count() == 1, "Success delete file from zip archive");
}

TEST_CASE_FIXTURE( TestZipArchiveFixture,
                  "[zip][Test-ProgressCallback]" )
{
	float commonProgress = 0;

	auto progressCallback = [&]( float progress ) {
		const float currProgress = progress * 100;
		commonProgress = currProgress;
		cout << commonProgress << ",";
	};

	REQUIRE(_zip);
	auto nNullZip = *mem::CloneToNonNullShared(_zip);

	CHECK(nNullZip->files_count() == 0);

	CHECK(nNullZip->add(_fileName, _streamFromByteVec30, ZipParams{}));
	REQUIRE(nNullZip->save(progressCallback));
	CHECK(nNullZip->files_count() == 1);

	auto strCommonProgress = std::to_string(commonProgress);
	     strCommonProgress = strCommonProgress.substr(0,5);

cout << "\ncommonProgress==" << strCommonProgress << "\n\n";

	REQUIRE(strCommonProgress == std::string("100.0"));
}

TEST_CASE_FIXTURE( TestZipArchiveFixture,
                  "[zip][Test-Compression]" )
{
	REQUIRE(_zip);
	auto nNullZip = *mem::CloneToNonNullShared(_zip);

	CHECK(nNullZip->add(_fileName, _streamFromByteVec30, ZipParams{}.Compress().CompressLevel(9)));

	REQUIRE_FALSE(nNullZip->add(_subFolderFileName, _streamFromByteVec20, ZipParams{}.Compress().CompressLevel(12)));
	CHECK(nNullZip->add(_subFolderFileName, _streamFromByteVec20, ZipParams{}.Compress().CompressLevel(3)));

	CHECK(nNullZip->files_count() == 0);
	REQUIRE(nNullZip->save(nullptr));
	CHECK(nNullZip->files_count() == 2);

	auto zipFileExpected    = mem::ToNonNullShared(nNullZip->open(_fileName, _passWord1));
	auto zipSubFileExpected = mem::ToNonNullShared(nNullZip->open(_subFolderFileName, _passWord2));

	CHECK(bool(zipFileExpected));
	CHECK(bool(zipSubFileExpected));

	auto nNullZipFile    = std::move(*zipFileExpected);
	auto nNullZipSubFile = std::move(*zipSubFileExpected);

	nNullZip.reset();
	CloseZipArchive();

	REQUIRE(nNullZipFile->pos()  == 0);
	REQUIRE(nNullZipFile->size() == 30);

	REQUIRE(nNullZipSubFile->pos()  == 0);
	REQUIRE(nNullZipSubFile->size() == 20);

	REQUIRE(SU::ReadVectorData( *nNullZipFile, 20, _byteVecForRead30));

	auto rescmp = ::memcmp(_byteVec30.data(), _byteVecForRead30.data(), 20);
	REQUIRE(rescmp == 0);

	REQUIRE(SU::ReadVectorData(*nNullZipSubFile, nNullZipSubFile->size(), _byteVecForRead20));

	rescmp = ::memcmp(_byteVec20.data(), _byteVecForRead20.data(), _byteVecForRead20.size());
	REQUIRE(rescmp == 0);
}

TEST_CASE_FIXTURE( TestZipArchiveFixture,
                 "[zip][Test-Encryption]" )
{
	CHECK(_zip->add(_fileName,          _streamFromByteVec30, ZipParams{}.Compress().Password(_passWord1)));
	CHECK(_zip->add(_subFolderFileName, _streamFromByteVec20, ZipParams{}.Compress().Password(_passWord2)));

	CHECK(_zip->files_count() == 0);
	REQUIRE(_zip->save(nullptr));
	CHECK(_zip->files_count() == 2);

	auto zipFileExpected    = mem::ToNonNullShared(_zip->open(_fileName, _passWord1));
	auto zipSubFileExpected = mem::ToNonNullShared(_zip->open(_subFolderFileName, _passWord2));
	CHECK(bool(zipFileExpected));
	CHECK(bool(zipSubFileExpected));

	auto nNullZipFile    = std::move(*zipFileExpected);
	auto nNullZipSubFile = std::move(*zipSubFileExpected);

	CloseZipArchive();

	REQUIRE(nNullZipFile->pos()  == 0);
	REQUIRE(nNullZipFile->size() == 30);

	REQUIRE(nNullZipSubFile->pos()  == 0);
	REQUIRE(nNullZipSubFile->size() == 20);

	REQUIRE(SU::ReadVectorData(*nNullZipFile, 20, _byteVecForRead30));

	auto rescmp = ::memcmp(_byteVec30.data(), _byteVecForRead30.data(), 20);
	REQUIRE(rescmp == 0);

	REQUIRE(SU::ReadVectorData(*nNullZipSubFile, nNullZipSubFile->size(), _byteVecForRead20));

	rescmp = ::memcmp(_byteVec20.data(), _byteVecForRead20.data(), _byteVecForRead20.size());
	REQUIRE(rescmp == 0);
}

TEST_CASE_FIXTURE( TestZipArchiveFixture,
                   "[zip][Test-Zip-Signature]" )
{
	CHECK(_zip->add(_fileName,          _streamFromByteVec30, ZipParams{}));
	CHECK(_zip->add(_subFolderFileName, _streamFromByteVec20, ZipParams{}));

	CHECK(_zip->files_count() == 0);
	REQUIRE(_zip->save(nullptr));
	CHECK(_zip->files_count() == 2);

	CloseZipArchive();

	auto const autoZipFile = AutoFileMaker{}.Make(Params{}.Name(_ToWideString(_tempZipName)));
	CHECK_NE(autoZipFile, nullptr);

	CHECK(autoZipFile->seek(0));

	ByteVector byteVecForRead;
	REQUIRE(SU::ReadVectorData(*autoZipFile, 4, byteVecForRead));

cout << "\nbyteVecForRead==" << asString(byteVecForRead) << "\n\n";

	//const u8 zipSignature[4]{'R', 'R', 'R', 'R'};

	//auto const rescmp = memcmp(byteVecForRead.data(), zipSignature, 4);
	//REQUIRE(rescmp == 0);
}

TEST_CASE_FIXTURE( TestZipArchiveFixture,
                   "[zip][Test-Open-Zip-Streamed]" )
{
	CHECK(_zip->add(_fileName, _streamFromByteVec30, ZipParams{}));
	CHECK(_zip->add(_subFolderFileName, _streamFromByteVec20, ZipParams{}));

	CHECK(_zip->files_count() == 0);
	REQUIRE(_zip->save(nullptr));
	CHECK(_zip->files_count() == 2);

	CloseZipArchive();

	auto const autoZipFile = AutoFileMaker{}.Make(Params{}.Name(_ToWideString(_tempZipName))
	                                                      .Mode(FileOpenMode::Read | FileOpenMode::WriteAndAppend));
	CHECK_NE(autoZipFile, nullptr);

	auto  nNullZipFileStream = *mem::MakeNonNullPaleShared<rstreams::IStream>(autoZipFile.get());
	CHECK(nNullZipFileStream->seek(0));

	ByteVector byteVecForRead;
	REQUIRE(SU::ReadVectorData( *nNullZipFileStream, 4, byteVecForRead));

cout << "\nbyteVecForRead==" << asString(byteVecForRead) << "\n\n";

	//const u8 zipSignature[4]{'R', 'R', 'R', 'R'};

	//auto const rescmp = memcmp(byteVecForRead.data(), zipSignature, 4);
	//REQUIRE(rescmp == 0);

	CHECK(nNullZipFileStream->seek(0));

	auto zipFromStream = rzip::IZipArchive::make(nNullZipFileStream);
	CHECK_NE(zipFromStream, nullptr);

	auto zipFileExpected = mem::ToNonNullShared(zipFromStream->open(_fileName, ""));
	CHECK(bool(zipFileExpected));

	auto nNullZipFile = std::move(*zipFileExpected);

	//CloseZipArchive( ); ???

	CHECK(nNullZipFile->pos() == 0);

	REQUIRE(SU::ReadVectorData(*nNullZipFile, nNullZipFile->size(), _byteVecForRead30));

	auto const rescmp = ::memcmp(_byteVec30.data(), _byteVecForRead30.data(), _byteVecForRead30.size());
	REQUIRE(rescmp == 0);

	CHECK(nNullZipFile->size() == 30);
	CHECK(nNullZipFile->seek(0));
	CHECK(nNullZipFile->pos() == 0);
}

TEST_CASE_FIXTURE( TestZipArchiveFixture,
                  "[zip][Test-Open-Zip-File-Stream]" )
{
	REQUIRE(_zip);
	auto nNullZip = *mem::CloneToNonNullShared(_zip);

	CHECK(nNullZip->add(_fileName, _streamFromByteVec30, ZipParams{}));

	CHECK(nNullZip->files_count() == 0);
	REQUIRE(nNullZip->save(nullptr));
	CHECK(nNullZip->files_count() == 1);

	auto zipFileExpected = ZU::OpenZipFile(nNullZip, _fileName, "");
	CHECK(bool(zipFileExpected));

	auto nNullZipFile = std::move(*zipFileExpected);

	nNullZip.reset();
	CloseZipArchive();

	CHECK(nNullZipFile->pos() == 0);

	REQUIRE(SU::ReadVectorData(*nNullZipFile, nNullZipFile->size(), _byteVecForRead30));

	auto const rescmp = ::memcmp(_byteVec30.data(), _byteVecForRead30.data(), _byteVecForRead30.size());
	REQUIRE(rescmp == 0);

	CHECK(nNullZipFile->size() == 30);
	CHECK(nNullZipFile->seek(0));
	CHECK(nNullZipFile->pos() == 0);

	auto const zipFileName = nNullZipFile->file_name();

	REQUIRE(zipFileName == _ToWideString(_fileName));

	Finally __ = [&]()
	{
		nNullZipFile->seek( nNullZipFile->size() );
		auto const zipPos = nNullZipFile->pos();

cout << "RAII::Finally:\n";
cout << "zipPos==" << zipPos << "\n\n";
	};
}

TEST_CASE_FIXTURE( TestZipArchiveFixture,
                  "[zip][ZipUtils::CopyZipStream]" )
{
cout << "\nRunning [zip][ZipUtils::CopyZipStream]..." << "\n\n";

	//WHEN( "OpenZipArchive" )
	//{
	//	OpenZipArchive();

	//	THEN( "check Opened" ) 
	//	{
	//		REQUIRE_FALSE(_zip == nullptr);
	//	}
	//}

	//SUBCASE("subcase")
	//{
	//	CHECK(1);
	//}

	REQUIRE(_zip);
	auto nNullZip = *mem::CloneToNonNullShared(_zip);

	CHECK(nNullZip->add(_fileName, _streamFromByteVec30, ZipParams{}.Compress()));
//	CHECK(nNullZip->add( _fileName, _streamFromByteVec30, ZipParams{}));
	CHECK(nNullZip->save(nullptr));

	nNullZip.reset();
	CloseZipArchive();
	OpenZipArchive();

	auto const autoMemoryStream = AutoMemoryStream{}.Make();
	REQUIRE_FALSE(autoMemoryStream == nullptr);

	REQUIRE(_zip);
	nNullZip = *mem::CloneToNonNullShared(_zip);

	CHECK(nNullZip->files_count() > 0);

	auto const inZipfileName = nNullZip->file_name(0);
	REQUIRE_FALSE(inZipfileName.empty());

	auto zipStreamExpected = mem::ToNonNullShared(nNullZip->open(inZipfileName, ""));
	CHECK(bool(zipStreamExpected));

	auto nNullZipStream = std::move(*zipStreamExpected);

	bool resCopy = ZU::CopyZipStream(nNullZipStream, 10, nNullZipStream->size() - 20,
	                                 *mem::MakeNonNullPaleShared(autoMemoryStream.get()));
	CHECK(resCopy == true);

	auto const zipPos = nNullZipStream->pos();

cout << "inZipfileName==" << inZipfileName << "\n";
cout << "zipPos=="        << zipPos << "\n\n";

	autoMemoryStream->seek(0);
///	REQUIRE(SU::ReadAllText(*autoMemoryStream) == std::string("oooooooooo"));
	REQUIRE(SU::ReadVectorData(*autoMemoryStream, autoMemoryStream->size(), _byteVecForRead30));
	auto const rescmp = ::memcmp(_byteVec30.data(), _byteVecForRead30.data(), _byteVecForRead30.size());
	REQUIRE(rescmp == 0);

	autoMemoryStream->seek(0);
cout << "\nMemoryStream ==" << SU::ReadAllText(*autoMemoryStream) << "\n\n";

	////////////////////////////////////////////////////////////////////////////////////////

	auto optOfOpt   = std::make_optional(std::make_optional(3));
	auto whatIsThis = optOfOpt.and_then(std::identity{});
}
