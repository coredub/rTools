#include <doctest/doctest.h>

#include "rStream/ValidateStream.h"
#include "rStream/VectorStream.h"
#include "rstream/StreamUtils.h"
#include "rStream/MemoryStream.h"
#include "rStream/SubStream.h"
#include "rStream/ScopeStreamGuard.h"
#include "rStream/DataStreamer.h"

#include "rFile/platforms/rFile.hpp"
#include "rFile/platforms/rMemoryMappedFile.hpp"
#include "rFile/platforms/FileUtils.h"
#include "rFile/platforms/Win/WinFile.hpp"
#include "rFile/PatchStream.h"
#include "rFile/CommonFileUtils.h"

#include "rutil/VectorUtils.h"
#include "rutil/iTempDir.h"

#include "dbg/dbgUtils.h"

#include <string>
#include <codecvt>
#include <locale>
#include <iostream>
#include <filesystem>

#include <gsl/gsl-lite.hpp>

#pragma comment(lib, "kernel32.lib")  // ::OutputDebugStringA(*);


namespace fs = std::filesystem;

using std::move;
using std::cout;

using VU = rtools::VectorUtils;
using SU = rstreams::StreamUtils;
using FU = rfile::FileUtils;
using CFU = rfile::CommonFileUtils;

using namespace rfile;
using rfile::SharedFile;
using rfile::AutoFile;
using rfile::ScopedFileBox;
using rfile::AutoMemoryMappedFile;
using rfile::ScopedMemoryMappedFileBox;
using rfile::PatchStreamUtils;
using rstreams::SharedStream;
using rstreams::AutoSubStream;
using rstreams::SharedSubStream;
using rstreams::ScopeStreamGuard;
using rstreams::SharedVectorStream;
using rstreams::UniqueMemoryStreamMaker;
using rstreams::SharedMemoryStreamMaker;
using rstreams::AutoMemoryStream;
using rstreams::DataStreamer;


using rtools::ByteVector;
using Params = rfile::OpenParams;



static std::wstring testFileName = L"B:/Temp2/notes.md";
//static std::wstring testFileName = L"C:/tmp/notes.md";


static std::wstring _ToWideString(const std::string& s)
{
	return std::wstring_convert<std::codecvt_utf8<wchar_t>>{}.from_bytes(s);
}

struct TestStreamsFixture
{
	u8 codeO = as<u8>('o');
	u8 codeE = as<u8>('e');

	rtools::ByteVector              _byteVecForRead30, _byteVecForRead20;
	rtools::ByteVector              _byteVec30 = rtools::ByteVector(30, codeO), _byteVec20 = rtools::ByteVector(20, codeE);
	rstreams::SharedStream          _streamFromByteVec30 = SharedVectorStream::Make(FWD(_byteVec30)), 
	                                _streamFromByteVec20 = SharedVectorStream::Make(FWD(_byteVec20));
	rstreams::NonNullSharedStream   _nNullStreamVec30 = *mem::CloneToNonNullShared(_streamFromByteVec30),
	                                _nNullStreamVec20 = *mem::CloneToNonNullShared(_streamFromByteVec20);

	std::wstring                 _rootDirPath{ L"./" };
	fs::path                     _tempDirPath{ _rootDirPath };
	rutil::NonNullSharedTempDir  _tempDir = *rutil::TempDir::MakeNonNullShared(_tempDirPath);


	TestStreamsFixture()
	{
		REQUIRE_FALSE( _streamFromByteVec30 == nullptr );
		REQUIRE_FALSE( _streamFromByteVec20 == nullptr );
		REQUIRE_FALSE( _tempDir == nullptr );
	}
};

struct TestPatchStreamFixture
{
	rfile::SharedFile           _fileStream;
	std::vector<rfile::Patch>   _originalPatches, _modifiedPatches, _randomPatches;
	std::string                 _strHelloWorld,  _strHelloApple;
	u8                          *mU8HelloWorld,  *mU8HelloApple;
	ByteVector                  _byteVec4Read;

};
/*
TEST_CASE( "[streambuf][VS_OutputDebug_streambuf 4 cout]" )
{
cout << "\nRunning [streambuf][VS_OutputDebug_streambuf 4 cout]..." << "\n\n";

	using char_type = decltype(std::cout)::char_type;

	{
		dbg::vs_dbg_streambuf<char_type>   vssb;
		auto *cout_buff = std::cout.rdbuf(&vssb);                     // hook

		auto __ = gsl::finally([&] { std::cout.rdbuf(cout_buff); });  // unhook

		cout << "std::cout.rdbuf(&vssb) - text to the OutputDebug...\n";

		gsl::index i = 42;

		std::ignore = i;

		ByteVector  vecSignature = {'c','c','c','c','c','c','c'};

		cout << "\nsignature ==" << asString(vecSignature) << std::endl;
	}

	cout << "Some text to the comsole\n";
}

TEST_CASE( "[streambuf][VS_OutputDebug_streambuf]" )
{
cout << "\nRunning [streambuf][VS_OutputDebug_streambuf]..." << "\n\n";

	using char_type = decltype(std::cout)::char_type;

	{
		dbg::vs_dbg_streambuf<char_type>   vssb;
		std::ostream               dbgout(&vssb);  // hook


		dbgout << "std::ostream  dbgout(&vssb)...\n";

		ByteVector  vecSignature = {'c','c','c','c','c','c','c'};

		dbgout << "\nsignature ==" << asString(vecSignature) << std::endl;
	}

	cout << "Some text to the comsole\n";
}
*/
TEST_CASE( "[single-file][ScopeStreamGuard]" )
{
cout << "\nRunning [single-file][ScopeStreamGuard]..." << "\n\n";

	auto const autoFile = AutoFileMaker{}.Make(Params{}.Name(testFileName));
	REQUIRE_FALSE(autoFile == nullptr);

	std::ignore = autoFile->size();
	auto pos1 = autoFile->pos();
	REQUIRE( pos1 == 0 );

	{
		ScopeStreamGuard _(*autoFile);
		CHECK( autoFile->seek(1000) );
		CHECK( autoFile->pos() == 1000 );
	}

	auto pos2 = autoFile->pos();
	REQUIRE( pos1 == pos2 );
}

TEST_CASE( "[single-file][ScopeStreamGuard 4 MemoryMappedFile]" )
{
cout << "\nRunning [single-file][ScopeStreamGuard 4 MemoryMappedFile]..." << "\n\n";

	auto const autoMemMapFile = AutoMemoryMappedFile{}.Make(Params{}.Name(testFileName));
	REQUIRE_FALSE(autoMemMapFile == nullptr);

	std::ignore = autoMemMapFile->size();
	auto pos1   = autoMemMapFile->pos();
	REQUIRE( pos1 == 0 );

	{
		ScopeStreamGuard _(*autoMemMapFile);
		CHECK( autoMemMapFile->seek(1000) );
		CHECK( autoMemMapFile->pos() == 1000 );
	}

	auto pos2 = autoMemMapFile->pos();
	REQUIRE( pos1 == pos2 );

	std::ignore    = autoMemMapFile->size();
	auto const sz2 = autoMemMapFile->size();
	auto pos       = autoMemMapFile->pos();

	auto const sz3 = autoMemMapFile->end() - autoMemMapFile->begin();
	REQUIRE(sz2 == sz3);

	auto const sz4 = std::distance(std::begin(*autoMemMapFile), std::end(*autoMemMapFile));
	REQUIRE(sz2 == sz4);
}

TEST_CASE( "[single-file][ScopedFileBox]" )
{
cout << "\nRunning [single-file][ScopedFileBox]..." << "\n\n";

	ScopedFileBox  file(Params{}.Name(testFileName));
	CHECK( bool( file ) );

	std::ignore    = file().size();
	auto const sz2 = file().size();
	auto pos       = file().pos();

	CHECK( file().seek(1000) );
	REQUIRE( file().pos() == 1000 );

	//CHECK( SU::SeekBegin( *file.get() ) );
	CHECK(SU::SeekBegin(file()));
	REQUIRE(file().pos() == 0);

	CHECK(SU::SeekEnd(file()));
	REQUIRE(file().pos() == sz2);
}

TEST_CASE( "[single-file][ScopedMemoryMappedFileBox]" )
{
cout << "\nRunning [single-file][ScopedMemoryMappedFileBox]..." << "\n\n";

	ScopedMemoryMappedFileBox  memMapFile(Params{}.Name(testFileName));
	CHECK( bool( memMapFile ) );

	auto sz1       = memMapFile().size();
	auto const sz2 = memMapFile().size();
	auto pos       = memMapFile().pos();

	auto const sz3 = memMapFile().end() - memMapFile().begin();
	REQUIRE( sz2 == sz3 );

	CHECK( memMapFile().seek(1000) );
	REQUIRE( memMapFile().pos() == 1000 );

	CHECK(SU::SeekBegin(*memMapFile.get()));
	REQUIRE(memMapFile().pos() == 0);

	CHECK(SU::SeekEnd(*memMapFile.get()));
	REQUIRE(memMapFile().pos() == sz2);

	std::string_view sv(asCharsConst(memMapFile().begin() + 100), asCharsConst(memMapFile().begin() + 200));

cout << "\nmemMapFile as text ==" << std::flush << sv << std::flush << "\n\n";
}

TEST_CASE( "[utils][PatchStreamUtils::ExtractSignature]" )
{
cout << "\nRunning [utils][PatchStreamUtils::ExtractSignature]..." << "\n\n";

	auto const autoFile = AutoFileMaker{}.Make(Params{}.Name(testFileName));
	CHECK_NE(autoFile, nullptr);

	auto const signature = PatchStreamUtils::ExtractSignature(*autoFile);
	CHECK( bool(signature) );

	auto const isSignatureOk = bool(signature) == true;
	auto const vecSignature  = *signature;

//cout << "\nsignature ==" << std::flush << asString(*signature) << std::flush << "\n\n";
cout << "\nsignature ==" << std::flush << to_sv(asBytesSpan(*signature)) << std::flush << "\n\n";
}

TEST_CASE_FIXTURE( TestStreamsFixture,
				  "[streams][StreamUtils::CopyStreamNoSeek]" )
{
cout << "\nRunning [streams][StreamUtils::CopyStreamNoSeek]..." << "\n\n";

	auto pos = _nNullStreamVec30->pos();
	_nNullStreamVec30->seek(20);
	pos = _nNullStreamVec30->pos();

	auto const resCopy = SU::CopyStreamNoSeek(_nNullStreamVec30, _nNullStreamVec20->size( ),
	                                          _nNullStreamVec20 );

	REQUIRE( resCopy == true );

cout << "_byteVec20==" << asString(_byteVec20) << "\n\n";
}

TEST_CASE_FIXTURE( TestStreamsFixture,
                  "[streams][Test-DataStreamer-ByteVector]")
{
cout << "\nRunning [streams][Test-DataStreamer-ByteVector]..." << "\n";

	auto const autoMemoryStream = AutoMemoryStream{}.Make();
	CHECK_NE(autoMemoryStream, nullptr);

	auto nNullMemoryStream = *mem::MakeNonNullPaleShared(autoMemoryStream.get());

	DataStreamer   streamer(*nNullMemoryStream);

	ui64 nSize = as<ui64>(_nNullStreamVec30->size());

	//nNullMemoryStream->write(asBytesSpan(nSize));

	streamer << nSize;
	REQUIRE_FALSE(streamer.error());

	auto const resCopy = SU::CopyStreamNoSeek(_nNullStreamVec30, _nNullStreamVec30->size(), nNullMemoryStream);
	REQUIRE(resCopy == true);

	CHECK(nNullMemoryStream->seek(0));

cout << "Read from DataStreamer==";

	ByteVector vec;
	streamer >> vec;
	REQUIRE_FALSE(streamer.error());

	auto const rescmp = ::memcmp(_byteVec30.data(), vec.data(), _byteVec30.size());
	REQUIRE(rescmp == 0);

cout << "\n\n";
}

TEST_CASE_FIXTURE( TestStreamsFixture,
				  "[streams][ReadAllText(stream)]" )
{
cout << "\nRunning [streams][ReadAllText(stream)]..." << "\n";

	auto const autoMemoryStream = AutoMemoryStream{}.Make();
	REQUIRE_FALSE(autoMemoryStream == nullptr);

	auto nNullMemoryStream = *mem::MakeNonNullPaleShared(autoMemoryStream.get());

	auto const resCopy = SU::CopyStreamNoSeek( _nNullStreamVec30, _nNullStreamVec30->size( ), nNullMemoryStream);
	REQUIRE( resCopy == true );

	auto const postCondition = SU::ReadAllText(*nNullMemoryStream) == SU::ReadAllText(*_nNullStreamVec30);
	REQUIRE(postCondition == true);
}

TEST_CASE_FIXTURE( TestStreamsFixture,	"[SubStream]" )
{
cout << "\nRunning [SubStream]..." << "\n";

	auto const autoSubStream = AutoSubStream{}.Make(FWD(_nNullStreamVec30), 10, 10);
	REQUIRE_FALSE(autoSubStream == nullptr);

	auto const resCopy = SU::CopyStreamNoSeek(*mem::MakeNonNullPaleShared(autoSubStream.get()), 10, _nNullStreamVec20);
	REQUIRE(resCopy == true);

	auto const postCondition = SU::ReadAllText(*_nNullStreamVec20) == std::string("ooooooooooeeeeeeeeee");
	REQUIRE(postCondition == true);

cout << SU::ReadAllText(*_nNullStreamVec20) << "\n\n";;
}

TEST_CASE_FIXTURE(TestStreamsFixture, "[TempWinFile]")
{
	using AutoTempFileInMemory = rfile::rwin::AutoWinTempFileInMemory;

	auto const autoWinTempFile = AutoTempFileInMemory{}.Make();
	REQUIRE_FALSE( !autoWinTempFile);

	auto nNullWinTempFileStream = *mem::MakeNonNullPaleShared<rstreams::IStream>(autoWinTempFile.get());

	auto const sz = nNullWinTempFileStream->size();
	REQUIRE(sz == 0);

	auto const resCopy = SU::CopyStreamNoSeek(_nNullStreamVec30, _nNullStreamVec30->size(), nNullWinTempFileStream);
	REQUIRE(resCopy == true);

	auto const vec = SU::ReadAllBytes(*nNullWinTempFileStream);

	auto const rescmp = ::memcmp(_byteVec30.data(), vec.data(), _byteVec30.size());
	REQUIRE(rescmp == 0);
}
/*
TEST_CASE_FIXTURE(TestStreamsFixture, "[TempWinFileAutoRef]")
{
	auto& autoWinTempFile  = *AutoTempFileInMemory{}.Make().release(); // MS VS C++ extension ...
	auto  nNullWinTempFileStream = *mem::MakeNonNullPaleShared<rstreams::IStream>(&autoWinTempFile);

	auto const sz = nNullWinTempFileStream->size();
	REQUIRE(sz == 0);

	std::ignore = nNullWinTempFileStream->pos();
}
*/
TEST_CASE_FIXTURE(TestStreamsFixture, "[MemMappedRef::mem_string_view]")
{
	auto const memFile = SharedMemoryMappedFile{}.Make(Params{}.Name(testFileName));
	REQUIRE_FALSE(memFile == nullptr);
	auto nNullMemFile = *mem::CloneToNonNullShared(memFile);

	auto const  strMemory = MemMappedRef::mem_string_view(*nNullMemFile);
	auto const* bytes     = asBytesConst(strMemory.data());

	rtools::ByteVector byteVector(bytes, bytes + strMemory.size( ));

	auto const vecStream = SharedVectorStream::Make(FWD(byteVector));
	REQUIRE_FALSE(vecStream == nullptr);
}

TEST_CASE_FIXTURE(TestStreamsFixture, "[MemMappedRef::mem_span]")
{
	auto const memFile = SharedMemoryMappedFile{}.Make(Params{}.Name(testFileName));
	REQUIRE_FALSE(memFile == nullptr);
	auto nNullMemFile = *mem::CloneToNonNullShared(memFile);

	auto const  memspan = MemMappedRef::mem_span(*nNullMemFile);
	auto const* bytes = memspan.data();

	rtools::ByteVector byteVector(bytes, bytes + memspan.size());

	auto const vecStream = SharedVectorStream::Make(FWD(byteVector));
	REQUIRE_FALSE(vecStream == nullptr);
}

TEST_CASE_FIXTURE(TestStreamsFixture, "[TempFile]")
{
cout << "\nRunning [TempFile]..." << "\n";

	////////// Sub Stream //////////////////////////////////////////////////////////////////////////

	auto const autoSubStream = AutoSubStream().Make(*mem::CloneToNonNullShared(_streamFromByteVec30), 10, 10);
	REQUIRE_FALSE(autoSubStream == nullptr);

	auto const nNullSubStream = *mem::MakeNonNullPaleShared(autoSubStream.get());

	////////// Temp File ///////////////////////////////////////////////////////////////////////////

	auto const nNullTempFileExpected = CFU::MakeTemporaryFile(_tempDir);
	CHECK(bool(nNullTempFileExpected));
	auto const nNullTempFile = move(*nNullTempFileExpected);
	auto const nNullTempFileStream = mem::ConvertNonNullShared<rstreams::IStream>(nNullTempFile);

	auto const resCopy = SU::CopyStream(nNullSubStream, 0 , nNullSubStream->size(), nNullTempFileStream);
	REQUIRE(resCopy == true);

	auto const postCondition = SU::ReadAllText(*nNullTempFileStream) == std::string("oooooooooo");
	REQUIRE(postCondition == true);

	////////////////////////////////////////////////////////////////////////////////////////////////
	int ii = 2;
	gsl::not_null<int*> oo = gsl::make_not_null<int*>(&ii);

	////////////////////////////////////////////////////////////////////////////////////////////////
	rfile::SharedFile nullFileTest;
	auto nNullNullFileTestExpected = mem::ToNonNullShared(FWD(nullFileTest));
	if (!nNullNullFileTestExpected)
	{
		//auto nNullNull = *nNullNullFileTestExpected;
		std::ignore = 42;
	}
	////////////////////////////////////////////////////////////////////////////////////////////////
}
