#pragma once

#include "IZipEntryWatcherDelegate.h"

namespace rzip
{
	class ZipEntryReadStream;

	class ZipEntryWatcherDelegate final : public IZipEntryWatcherDelegate
	{
		ZipEntryReadStream*  _owner{nullptr};

	public:
		ZipEntryWatcherDelegate(ZipEntryReadStream* owner);

		void before_save() override;
		void after_save() override;
	};
}
