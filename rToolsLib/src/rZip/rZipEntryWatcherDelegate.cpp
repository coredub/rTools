#include "rZipEntryWatcherDelegate.h"
#include "rZipEntryReadStream.h"

#include <cassert>

using namespace rzip;

ZipEntryWatcherDelegate::ZipEntryWatcherDelegate(ZipEntryReadStream* owner)
	: _owner{owner}
{
	assert(_owner && "ZipEntryWatcherDelegate::ZipEntryWatcherDelegate(owner): !_owner");
}

void ZipEntryWatcherDelegate::before_save()
{
	_owner->before_save();
}

void ZipEntryWatcherDelegate::after_save()
{
	_owner->after_save();
}
