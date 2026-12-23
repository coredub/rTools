#pragma once

#include "rZip/rZip.h"
#include "rZipSourceBase.h"

#include "rutil/Watcher.h"
#include "rZip/IZipEntryWatcherDelegate.h"

struct zip;

namespace rzip
{
	class ZipArchiveWorker final 
		: public IZipArchive
	{
	private:
		struct ZipEntryData4Save
		{
			zip_int64_t       index{-1};
			std::string       name;
			SharedZipSource   zipSource;
			ZipEntryParams    entryParams;
		};

		std::unique_ptr<struct zip, int(*)(struct zip*)>  _zipHandle{nullptr, nullptr};
		std::unique_ptr<ZipSourceBase>                    _mainZipSource;

		using DataForSaveVector = std::vector<ZipEntryData4Save>;

		DataForSaveVector                       _vecData4Save;
		const bool                              _isCheckConsistency{false};
		bool                                    _isCreateZipFileFirst{false};
		int                                     _zipOpenModeFlags{0};

		mutable std::string                     _strZipError;
		std::string                             _zipFileName;

		rutil::Watcher<rzip::IZipEntryWatcherDelegate>
		                                        _watchers;

		rtools::ProgressCallback                _progressCallback;

	public:
		~ZipArchiveWorker();
		ZipArchiveWorker() = default;

		bool                      add   (std::string_view name, rstreams::SharedStream inputStream, const ZipEntryParams& params) override;
		bool                      change(std::string_view name, rstreams::SharedStream inputStream, const ZipEntryParams& params) override;
		SharedZipFileStream       open  (std::string_view name, std::string_view decryptPass) const override { return nullptr; };
		bool                      save(rtools::ProgressCallback progressCallback) override;
		ui64                      files_count() const override;
		ui64                      index(std::string_view name) const override;
		std::string               file_name(ui64 index) const override;
		std::vector<std::string>  file_names() const override;
		int                       is_compressed_entry(ui64 index) const override;
		int                       is_compressed_entry(std::string_view name) const override;

		bool OpenArchive(std::string_view filename);
		bool OpenArchive(std::string_view filename, const u8 zipSignature[4]);
		bool OpenArchive(rstreams::SharedStream stream);

		std::string               GetStrZipError() const;

		void                      RegisterWatcher  (SharedZipEntryWatcherDelegate watcher);
		void                      UnregisterWatcher(SharedZipEntryWatcherDelegate watcher);

		rstreams::SharedStream    openStream(std::string_view name, std::string_view decryptPass) const;

	private:
		bool                      Close();
		bool                      ReOpen();
		bool                      ReOpenForSave( );
		bool                      AddZipEntry    (ZipEntryData4Save& data);
		bool                      ReplaceZipEntry(ZipEntryData4Save& data);
		bool                      SaveData       (ZipEntryData4Save& data);
		bool                      SaveDataForSave();
		void                      ClearDataForSave();
		rstreams::SharedStream    GetZipEntryStream(zip_stat_t zipEntryStat, const std::string& decryptPass) const;
		bool                      DeleteFile(uint64_t index);
		void                      UnchangeAll();

		void        Progress(double percentage) const;
		static void ProgressCallback(struct zip* archive, double percentage, void* userData);
	};
}
