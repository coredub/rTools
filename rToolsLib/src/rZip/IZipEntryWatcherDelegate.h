#pragma once

#include <memory>

namespace rzip
{
	class IZipEntryWatcherDelegate
	{
	public:
		virtual ~IZipEntryWatcherDelegate() = default;
		virtual void before_save() = 0;
		virtual void after_save() = 0;
	};

	using SharedZipEntryWatcherDelegate = std::shared_ptr<IZipEntryWatcherDelegate>;
}
