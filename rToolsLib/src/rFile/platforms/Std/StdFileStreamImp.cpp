#include "rFile/platforms/Std/StdFileStreamImp.hpp"
#include "rFile/platforms/Std/StdFile.hpp"
#include "rFile/platforms/Std/StdFileStreamMode.hpp"

#include "common.h"

#include "Expects_Ensures.h" // with assert()
#include "early_return.h"

#include <new>
#include <iostream>
#include <filesystem>

using namespace rfile;
using namespace rfile::rstd;

namespace fs = std::filesystem;

constexpr inline auto __alignof_StdFileImp = alignof(StdFileStreamImp);
constexpr inline auto __size_of_StdFileImp = sizeof(StdFileStreamImp);


template<> 
auto AutoStdFile::Make(OpenParams && params) noexcept -> AutoFile
try
{
	Validate<StdFileStreamImp>();

	AutoFile autoptr( ::new(&_space) StdFileStreamImp );

	if (auto* pFileImp = dynamic_cast<StdFileStreamImp*>(autoptr.get());
		pFileImp && pFileImp->open(fs::path{ params.file_name }, params.mode))
		return autoptr;

	return nullptr;
}
catch (...)
{
	std::cerr << "AutoStdFile::Make() -> AutoFile: catch exception!" << "\n";
	return nullptr;
}

auto UniqueStdFile::Make(OpenParams && params)  noexcept -> UniqueFile
try
{
	if (auto file = std::make_unique<StdFileStreamImp>();
		file->open(fs::path{ params.file_name }, params.mode) )
		return file;

	return nullptr;
}
catch (...)
{
	std::cerr << "UniqueStdFile::Make() -> UniqueFile: catch exception!" << "\n";
	return nullptr;
}

auto SharedStdFile::Make(OpenParams && params)  noexcept -> SharedFile
try
{
	if (auto file = std::make_shared<StdFileStreamImp>();
		file && file->open(fs::path{ params.file_name }, params.mode) )
		return file;

	return nullptr;
}
catch (...)
{
	std::cerr << "SharedStdFile::Make() -> SharedFile: catch exception!" << "\n";
	return nullptr;
}

////////////////////////////////////////////////////////////////////

StdFileStreamImp::~StdFileStreamImp()
try
{
	if (is_opened())
		_stream.close();
}
catch (...)
{
	std::cerr << "StdFileStreamImp::~StdFileStreamImp(): catch std::ios::failure exception!" << "\n";
}

bool StdFileStreamImp::open(const std::filesystem::path& filepath, FileOpenMode mode) noexcept
{
	try
	{
		_stream.open(filepath.native(), StdFileStreamMode::get_flags(mode));
	}
	catch (const std::ios::failure&)
	{
		std::cerr << "StdFileStreamImp::open(): catch std::ios::failure exception!" << "\n";
	}

	if (!is_opened())
	{
		std::cerr << "StdFileStreamImp::open(): !Error - _stream.is_open()" << "\n";
		return false;
	}

	_mode      = mode;
	_file_name = filepath.native();
	_pos       = 0;

	_stream.seekg(_pos);
	_stream.seekp(_pos);

	return true;
}

ui64 StdFileStreamImp::size() const noexcept
{
	_stream.seekg(0, _stream.end);
	auto size = _stream.tellg();
	_stream.seekg(_pos);

	return ui64(size);
}

i64 StdFileStreamImp::read(std::span<u8> data) noexcept
{
	EXPECTS(data.size() != 0, {-1ll});

	_stream.clear(std::ifstream::goodbit);
	_stream.seekp(_pos);
	early_return(is_error(), -1ll);

	_stream.read(asChars(data.data()), data.size());
	early_return(is_error(), 0ll);

	_pos += data.size();

	return i64(data.size());
}

i64 StdFileStreamImp::write(std::span<u8 const> data) noexcept
{
	EXPECTS(data.size() != 0, { -1ll });

	_stream.clear(std::ifstream::goodbit);
	_stream.seekg(_pos);
	early_return(is_error(), -1ll);

	_stream.write(asCharsConst(data.data()), data.size());
	_stream.flush();

	early_return(is_error(), -1ll);

	_pos += data.size();

	return i64(data.size());
}

bool StdFileStreamImp::is_error() const noexcept
{
	auto const state  = _stream.rdstate();
	auto const result = ((state & std::ifstream::failbit) != 0 || (state & std::ifstream::badbit) != 0);
	return result;
}
