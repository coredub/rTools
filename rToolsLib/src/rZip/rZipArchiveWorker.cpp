#include "rZipArchiveWorker.h"
#include "rZipEntryReadStreamImp.h"
#include "rZipInternalUtils.h"

#include "rFile/platforms/rFile.hpp"
#include "rFile/platforms/FileUtils.h"
#include "rstream/StreamUtils.h"

#include "rZip/rZipUtils.h"

#include "WinUtils/WinUtils.h"
#include "rutil/StringUtils.h"

#include <algorithm>

#include <stdint.h>
#include <cassert>

#include "early_return.h"
#include "Expects_Ensures.h" // with assert()

using namespace rstreams;
using namespace rfile;
using namespace rzip;

using Params = rfile::OpenParams;
using FU     = rfile::FileUtils;
using SU     = rutil::StringUtils;
using WU     = rtools::WinUtils;
using ZIU    = rzip::ZipInternalUtils;

void ZipArchiveWorker::ProgressCallback(zip_t*, double percentage, void* userData)
{
	EXPECTS(userData != nullptr);

	auto self = reinterpret_cast<ZipArchiveWorker*>(userData);

	self->Progress(percentage);
}

void ZipArchiveWorker::Progress(double percentage) const
{
	if (_progressCallback)
		_progressCallback(float(percentage));
}

ZipArchiveWorker::~ZipArchiveWorker()
{
	_zipHandle.reset();
	_mainZipSource.reset();

	if (_isCreateZipFileFirst && FU::DoesFileExist(_zipFileName))
	{
		auto const fileSize = FU::FileSize(_zipFileName);
		if (fileSize == 0)
		{
			auto const resultRemove = FU::RemoveFile(_zipFileName);
			ENSURES(resultRemove);
		}
	}
}

bool ZipArchiveWorker::Close()
{
	_zipHandle.reset();
	_mainZipSource->close();

	_isCreateZipFileFirst = false;

	// check is Ok after _mainZipSource->close()
	auto const postcondition_opened_false = _mainZipSource->opened() == false;
	ENSURES(postcondition_opened_false, false);

	auto const postcondition_hasError_false = _mainZipSource->hasError() == false;
	ENSURES(postcondition_hasError_false, false);

	return true;
}

bool ZipArchiveWorker::OpenArchive(std::string_view filename)
{
	early_return(filename.empty(), false);

	if (!FU::DoesFileExist(std::string(filename)))
	{
		// make zip archive file for case first call ...
		auto autoFile = AutoFileMaker().Make(Params{}.Name(WU::ToWideString(filename))
		                                             .Mode(FileOpenMode::Read | FileOpenMode::WriteAndAppend));
		early_return(!autoFile, false);

		_isCreateZipFileFirst = true;
	}

	auto mainZipSourceUnique = ZipSourceBase::MakeUnique(filename);
	early_return(mainZipSourceUnique == nullptr, false);

	zip_error_t   zipError;
	ZIU::ZipErrorInit(&zipError);

	int     openModeFlags = ZIP_RDONLY | (_isCheckConsistency ? ZIP_CHECKCONS : 0);

	zip_t*  zipHandle = ::zip_open_from_source(mainZipSourceUnique->handle(), openModeFlags, &zipError);
	if (zipHandle == nullptr)
	{
		_strZipError = ZIU::ZipError2String(&zipError);
		return false;
	}

	mainZipSourceUnique->detach(); // Handle used in ::zip_open_from_source()

	_zipFileName      = filename;
	_mainZipSource    = std::move(mainZipSourceUnique);
	_zipOpenModeFlags = openModeFlags;
	_zipHandle        = {zipHandle, ::zip_close};

	return true;
}

bool ZipArchiveWorker::OpenArchive(std::string_view filename, const u8 zipSignature[4])
{
	early_return(filename.empty(), false);

	if(!FU::DoesFileExist( std::string(filename) ))
	{
		// make zip archive file for case first call ...
		auto autoFile = AutoFileMaker().Make(Params{}.Name(WU::ToWideString(filename))
		                                             .Mode(FileOpenMode::Read | FileOpenMode::WriteAndAppend));
		early_return(!autoFile, false);

		_isCreateZipFileFirst = true;
	}

	auto mainZipSourceUnique = ZipSourceBase::MakeUnique(filename, zipSignature);
	early_return(mainZipSourceUnique == nullptr, false);

	zip_error_t   zipError;
	ZIU::ZipErrorInit(&zipError);

	int     openModeFlags = ZIP_RDONLY | (_isCheckConsistency ? ZIP_CHECKCONS : 0);

	zip_t*  zipHandle = ::zip_open_from_source(mainZipSourceUnique->handle(), openModeFlags, &zipError);
	if (zipHandle == nullptr)
	{
		_strZipError = ZIU::ZipError2String(&zipError);
		return false;
	}

	mainZipSourceUnique->detach(); // Handle used in ::zip_open_from_source()

	_zipFileName      = filename;
	_mainZipSource    = std::move(mainZipSourceUnique);
	_zipOpenModeFlags = openModeFlags;
	_zipHandle        = {zipHandle, ::zip_close};

	return true;
}

bool ZipArchiveWorker::OpenArchive(rstreams::SharedStream stream)
{
	auto mainZipSourceUnique = ZipSourceBase::MakeUnique(stream);
	early_return(mainZipSourceUnique == nullptr, false);

	zip_error_t   zipError;
	ZIU::ZipErrorInit(&zipError);

	int openModeFlags = ZIP_RDONLY | (_isCheckConsistency ? ZIP_CHECKCONS : 0);

	zip_t*  zipHandle = ::zip_open_from_source(mainZipSourceUnique->handle(), openModeFlags, &zipError);
	if ( zipHandle == nullptr )
	{
		_strZipError = ZIU::ZipError2String(&zipError);
		return false;
	}

	mainZipSourceUnique->detach(); // Handle used in ::zip_open_from_source()

	_mainZipSource    = std::move(mainZipSourceUnique);
	_zipOpenModeFlags = openModeFlags;
	_zipHandle        = {zipHandle, ::zip_close};

	return true;
}

bool ZipArchiveWorker::ReOpenForSave()
{
	_watchers.callback(&IZipEntryWatcherDelegate::before_save);

	EXPECTS(_zipHandle != nullptr, false);

	early_return(!Close(), false); // close Zip archive opened in ZIP_RDONLY mode

	early_return(!_mainZipSource->open4Write(), false);

	zip_error_t   zipError;
	ZIU::ZipErrorInit(&zipError);

	int     openModeFlags = ZIP_CREATE | (_isCheckConsistency ? ZIP_CHECKCONS : 0);

	zip_t*  zipHandle = ::zip_open_from_source(_mainZipSource->handle(), openModeFlags, &zipError);
	if (zipHandle == nullptr)
	{
		_mainZipSource->close();
		_strZipError = ZIU::ZipError2String(&zipError);
		return false;
	}

	_mainZipSource->seek2Start(); // it is necessary to manually move the archive stream position to the beginning for correct save.
	_mainZipSource->detach();     // Handle used in ::zip_open_from_source()

	_zipOpenModeFlags = openModeFlags;
	_zipHandle        = {zipHandle, ::zip_close};

	auto* const progressCallback = &ZipArchiveWorker::ProgressCallback;

	::zip_register_progress_callback_with_state(zipHandle, 0.001, progressCallback, nullptr, this);

	return true;
}

bool ZipArchiveWorker::ReOpen()
{
	auto const precondition = true
		&& _zipHandle == nullptr
		&& !_mainZipSource->opened()
		&& !_zipFileName.empty();

	EXPECTS(precondition, false);

	if (!FU::DoesFileExist( _zipFileName ))
	{
		// after DeleteZipStream( ), when files_count( ) == 1, libzip erases the zip archive file ...
		auto autoFile = AutoFileMaker().Make(Params{}.Name(WU::ToWideString(_zipFileName))
		                                             .Mode(FileOpenMode::Read | FileOpenMode::WriteAndAppend));
		early_return(!autoFile, false);
	}

	early_return(!_mainZipSource->open4Read(), false);

	zip_error_t   zipError;
	ZIU::ZipErrorInit(&zipError);

	int     openModeFlags = ZIP_RDONLY | (_isCheckConsistency ? ZIP_CHECKCONS : 0);

	zip_t*  zipHandle = ::zip_open_from_source(_mainZipSource->handle(), openModeFlags, &zipError);
	if (zipHandle == nullptr)
	{
		_mainZipSource->close();
		_strZipError = ZIU::ZipError2String(&zipError);
		return false;
	}

	_mainZipSource->seek2Start();
	_mainZipSource->detach(); // Handle used in ::zip_open_from_source( )

	_zipOpenModeFlags = openModeFlags;
	_zipHandle        = {zipHandle, ::zip_close};

	_watchers.callback(&IZipEntryWatcherDelegate::after_save);

	return true;
}

bool ZipArchiveWorker::add(std::string_view name, rstreams::SharedStream inputStream, const ZipEntryParams& params)
{
	auto const precondition = true
		&& _zipHandle
		&& !name.empty();

	EXPECTS(precondition, false);

	early_return(!params.Validate(), false);
	
	auto const index = ::zip_name_locate(_zipHandle.get(), std::string(name).c_str(), 0);
	early_return((index > -1), false);

	SharedZipSource sharedZipSource{std::move(ZipSourceBase::MakeUnique(inputStream))};

	auto const strUpperName = SU::ToUpperCase(name);

	auto predicate = [&strUpperName](const auto& dataForSave) {
		auto const strUpperElmName = SU::ToUpperCase(dataForSave.name);
		return     strUpperElmName == strUpperName;
	};

	if (auto it  = std::find_if(std::begin(_vecData4Save), std::end(_vecData4Save), predicate);
		     it != std::end(_vecData4Save))
	{
		it->zipSource.swap(sharedZipSource);
		it->entryParams = params;
		return true;
	}

	ZipEntryData4Save dataForSave;
	                  dataForSave.name = name;
	                  dataForSave.entryParams = params;

	_vecData4Save.push_back(std::move(dataForSave));

	if (inputStream != nullptr)
		_vecData4Save.back().zipSource.swap(sharedZipSource);

	return true;
}

bool ZipArchiveWorker::change(std::string_view name, rstreams::SharedStream inputStream, const ZipEntryParams& params)
{
	auto const precondition = true
		&& _zipHandle
		&& !name.empty();

	EXPECTS(precondition, false);

	early_return(!params.Validate(), false);

	auto const index = ::zip_name_locate(_zipHandle.get(), std::string(name).c_str(), 0);
	early_return((index < 0), false);

	ZipEntryData4Save dataForSave;
	                  dataForSave.index = index;
	                  dataForSave.name  = name;
	                  dataForSave.entryParams = params;

	_vecData4Save.push_back(std::move(dataForSave));

	if (inputStream != nullptr)
	{
		SharedZipSource sharedZipSource{std::move(ZipSourceBase::MakeUnique(inputStream))};
		_vecData4Save.back().zipSource.swap(sharedZipSource);
	}

	return true;
}

rstreams::SharedStream ZipArchiveWorker::openStream(std::string_view name, std::string_view decryptPass) const
{
	auto const precondition = true
		&& _zipHandle
		&& !name.empty();

	EXPECTS(precondition, nullptr);

	zip_flags_t  flags = 0;
	zip_stat_t   zipEntryStat;
	::zip_stat_init(&zipEntryStat);

	if (::zip_stat(_zipHandle.get(), std::string(name).c_str(), flags, &zipEntryStat) < 0)
		return nullptr;

	const std::string  entryName{zipEntryStat.name};

	const char lastChar = entryName.back();

	if (lastChar == '/' && zipEntryStat.size == 0) // this is a Directory
		return nullptr;

	return GetZipEntryStream(zipEntryStat, std::string(decryptPass));
}

ui64 ZipArchiveWorker::files_count() const
{
	EXPECTS(_zipHandle != nullptr, 0);

	return ui64(::zip_get_num_entries(_zipHandle.get(), 0));
}

ui64 ZipArchiveWorker::index(std::string_view name) const
{
	auto const names = file_names();

	auto const it = std::find_if(std::begin(names), std::end(names),
	[&](auto const& itemName) {
		return itemName == name;
	});

	if (it == std::end(names))
		return files_count();

	return std::distance(std::begin(names), it);
}

std::string ZipArchiveWorker::file_name(ui64 index) const
{
	EXPECTS(_zipHandle != nullptr, {});

	zip_flags_t    flags = 0;
	zip_stat_t     zipEntryStat;
	::zip_stat_init(&zipEntryStat);

	if (::zip_stat_index(_zipHandle.get(), index, flags, &zipEntryStat ) < 0)
		return {};

	return std::string{zipEntryStat.name};
}

void ZipArchiveWorker::RegisterWatcher(SharedZipEntryWatcherDelegate watcher)
{
	_watchers.add(watcher);
}

void ZipArchiveWorker::UnregisterWatcher(SharedZipEntryWatcherDelegate watcher)
{
	_watchers.del(watcher);
}

std::string ZipArchiveWorker::GetStrZipError() const
{
	return _strZipError;
}

rstreams::SharedStream ZipArchiveWorker::GetZipEntryStream(zip_stat_t zipEntryStat, const std::string& decryptPass) const
{
	zip_flags_t  flags   = 0;
	zip_file_t*  zipfile = nullptr;

	auto const isEencryptedZipEntry = !(zipEntryStat.encryption_method == 0);
	if (isEencryptedZipEntry)
	{
		early_return(decryptPass.empty(), nullptr);

		zipfile = ::zip_fopen_index_encrypted(_zipHandle.get(), zipEntryStat.index, flags, decryptPass.c_str());
	}
	else
		zipfile = ::zip_fopen_index(_zipHandle.get(), zipEntryStat.index, flags);

	if (zipfile == nullptr)
	{
		_strZipError.assign(::zip_strerror(_zipHandle.get()));
		return nullptr;
	}

	return ZipEntryReadStreamImp::Make(zipfile, zipEntryStat);
}

bool ZipArchiveWorker::AddZipEntry(ZipEntryData4Save& data)
{
	if (data.zipSource == nullptr) // add directory to zip archive
	{
		auto const index = ::zip_add_dir(_zipHandle.get(), data.name.c_str());
		if (index < 0)
		{
			_strZipError.assign(::zip_strerror(_zipHandle.get()));
			return false;
		}
		data.index = index;
		return true;
	}

	EXPECTS(data.zipSource->handle() != nullptr, false);

	auto const index = ::zip_file_add(_zipHandle.get(), data.name.c_str(), data.zipSource->handle(), 0);
	if (index < 0)
	{
		_strZipError.assign(::zip_strerror(_zipHandle.get()));
		return false;
	}

	data.zipSource->detach(); // Handle used in ::zip_file_add()
	data.index = index;

	return true;
}

bool ZipArchiveWorker::ReplaceZipEntry(ZipEntryData4Save& data)
{
	if (data.zipSource == nullptr)
		return DeleteFile(data.index);

	EXPECTS(data.zipSource->handle() != nullptr, false);

	if (::zip_file_replace(_zipHandle.get(), data.index, data.zipSource->handle(), 0) < 0)
	{
		_strZipError.assign(::zip_strerror(_zipHandle.get()));
		return false;
	}

	data.zipSource->detach(); // Handle used in ::zip_file_replace()

	return true;
}

bool ZipArchiveWorker::SaveData(ZipEntryData4Save& data)
{
	if (data.index < 0)
	{
		if (!AddZipEntry(data))
			return false;
	}
	else
	{
		if (!ReplaceZipEntry(data))
			return false;

		if (data.zipSource == nullptr)
			return true; // case DeleteFile(data.index)
	}

	const int32_t  compressMethod = data.entryParams.compress ? ZIP_CM_DEFLATE : ZIP_CM_STORE;
	const uint32_t compressLevel  = data.entryParams.compress ? data.entryParams.compressLevel : 0;

	if (::zip_set_file_compression(_zipHandle.get(), data.index, compressMethod, compressLevel) != 0)
	{
		_strZipError.assign(::zip_strerror(_zipHandle.get()));
		return false;
	}

	if (!data.entryParams.password.empty())
	{
		const uint16_t encryptMethod = ZIP_EM_AES_256;

		if (::zip_file_set_encryption( _zipHandle.get(), data.index,
		                               encryptMethod, std::string(data.entryParams.password).c_str()) < 0)
		{
			_strZipError.assign(::zip_strerror(_zipHandle.get()));
			return false;
		}
	}

	return true;
}

bool ZipArchiveWorker::DeleteFile(uint64_t index)
{
	if (::zip_delete( _zipHandle.get(), index) < 0)
	{
		_strZipError.assign(::zip_strerror(_zipHandle.get()));
		return false;
	}

	return true;
}

bool ZipArchiveWorker::save(rtools::ProgressCallback progressCallback)
{
	EXPECTS(_zipHandle != nullptr, false);

	early_return(_vecData4Save.empty(), true);

	if (!ReOpenForSave())
	{
		ClearDataForSave();
		ReOpen();
		return false;
	}

	auto const resSave = SaveDataForSave();

	if (!resSave)
		UnchangeAll();
	else
		_progressCallback = progressCallback;

	// close the Zip archive opened in ZIP_CREATE mode - Start Zip Write ...
	if (!Close())
	{
		_progressCallback = nullptr;
		ClearDataForSave();
		ReOpen();
		return false;
	}

	_progressCallback = nullptr;

	ClearDataForSave();

	auto const resReOpen = ReOpen();

	return resSave && resReOpen;
}

bool ZipArchiveWorker::SaveDataForSave()
{
	for (auto& saveData : _vecData4Save)
		if (!SaveData(saveData))
			return false;

	return true;
}

void ZipArchiveWorker::ClearDataForSave()
{
	early_return(_vecData4Save.empty());

	auto itStart = _vecData4Save.begin();
	auto itEnd   = _vecData4Save.end();
	_vecData4Save.erase(std::remove_if(itStart, itEnd, [](const auto& d){ return true; }), itEnd);
}

auto ZipArchiveWorker::UnchangeAll() -> void
{
	if (::zip_unchange_all(_zipHandle.get()) < 0) // Revert all changes.
		_strZipError.assign(::zip_strerror(_zipHandle.get()));
}

std::vector<std::string> ZipArchiveWorker::file_names() const
{
	auto filesCount = files_count();
	early_return(filesCount == 0, {});

	std::vector<std::string> result(filesCount);
	for (decltype(filesCount) i{0}; i != filesCount; ++i)
		result[i] = file_name( i );

	return result;
}

int ZipArchiveWorker::is_compressed_entry(ui64 index) const
{
	EXPECTS(_zipHandle != nullptr, -1);

	auto const nFiles = files_count();
	early_return(index >= nFiles, -1);

	zip_flags_t    flags = 0;
	zip_stat_t     zipEntryStat;
	::zip_stat_init(&zipEntryStat);

	if (::zip_stat_index(_zipHandle.get(), index, flags, &zipEntryStat) < 0)
		return -1;

	return as<int>(zipEntryStat.size != zipEntryStat.comp_size);
}

int ZipArchiveWorker::is_compressed_entry(std::string_view name) const
{
	auto const aIndex = index(name);
	early_return(aIndex >= files_count(), -1);

	return is_compressed_entry(aIndex);
}
