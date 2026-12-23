#include "TempDirImpl.h"
#include "rFile/platforms/rFile.hpp"
#include "rFile/platforms/FileUtils.h"
#include "rutil/StringUtils.h"

#include "early_return.h"

#include <sstream>
#include <iomanip>
#include <tuple>

namespace fs = std::filesystem;

using namespace rfile;
using namespace rutil;

using FU = rfile::FileUtils;
using SU = rutil::StringUtils;

using Params = rfile::OpenParams;

namespace
{
	//fs::path generateUniquePath(fs::path path, StringPiece namePrefix) 
	fs::path generateUniquePath(fs::path filepath)
	{
		//if (filepath.empty())
		//	filepath = fs::temp_directory_path();
		//
		//if (namePrefix.empty())
		//	filepath /= fs::unique_path();
		//else 
		//	filepath /=
		//		fs::unique_path(to<std::string>(namePrefix, ".%%%%-%%%%-%%%%-%%%%"));
		
		return filepath;
	}
} // namespace


auto TempDir::MakeShared(const std::filesystem::path& path) noexcept -> SharedTempDir
{
	auto const precondition = FU::DoesDirExist(path.native());
	early_return(!precondition, nullptr);

	return std::make_shared<TempDirImpl>(path);
}

auto TempDir::MakeNonNullShared(const std::filesystem::path& path) noexcept -> std::expected<NonNullSharedTempDir, std::string>
{
	auto shared = MakeShared(path);
	early_return(!shared,
	              std::unexpected("TempDir::MakeNonNullShared(): !shared = MakeShared(path)"));

	return mem::ToNonNullShared<rutil::ITempDir>(std::move(shared));
}

TempDirImpl::~TempDirImpl()
{
	auto cleanResult = true;

	if (FU::DoesDirExist(_root_path.native()))
		cleanResult = FU::CleanDir(_root_path);

	auto const removeResult = FU::RemoveDir(_root_path.native());
	std::ignore = removeResult;
}

TempDirImpl::TempDirImpl(const std::filesystem::path& filepath) noexcept
{
	_root_path = filepath / "TempDir";

	if ( FU::DoesDirExist(_root_path.native()) )
		FU::CleanDir(_root_path);

	if ( !FU::DoesDirExist(_root_path.native()) )
		fs::create_directory(_root_path);
}

auto TempDirImpl::GenerateUniquePath() -> fs::path
{
	std::stringstream sstream;

	sstream.fill('0');
	sstream << std::setw(8) << ++_counter;

	return {sstream.str()};
}

rAPI 
auto TempDirImpl::MakeTemporaryFile() noexcept -> rfile::SharedFile
{
	auto constexpr isWindows = std::is_same_v<fs::path::value_type, wchar_t>;
	static_assert( isWindows, "TempDirImpl::MakeTemporaryFile(): !static_assert( isWindows )");

	auto const nextFilePath = GenerateUniquePath();
	auto const filePath     = _root_path / nextFilePath;

	auto strFileName = filePath.native();
	strFileName = SU::ConvertWinSlash(strFileName);

#if defined USE_WIN_FILE && !defined( USE_STD_FILE )
	return SharedTempFileInMemory::Make(Params{}.Name(strFileName));
#else
	return SharedFileMaker::Make(Params{}.Name(strFileName).Mode(FileOpenMode::Read | FileOpenMode::WriteAndAppend));
#endif
}
