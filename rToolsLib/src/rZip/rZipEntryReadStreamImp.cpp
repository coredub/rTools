#include "rZipEntryReadStreamImp.h"
#include "rZipEntry.h"

#include <cassert>

#include "Expects_Ensures.h" // with assert()
#include "early_return.h"


using namespace rzip;
using namespace rstreams;

auto ZipEntryReadStreamImp::Make(zip_file_t* zipfile, zip_stat_t zipEntryStat) -> rstreams::SharedStream
{
	early_return(zipfile == nullptr, nullptr);

	auto stream = std::make_shared<ZipEntryReadStreamImp>(zipfile, zipEntryStat);

	if ( stream && stream->opened() )
		return stream;

	return nullptr;
}

ZipEntryReadStreamImp::ZipEntryReadStreamImp(zip_file_t* zipfile, zip_stat_t stat)
	: _zipEntry{std::make_unique<ZipEntry>(zipfile, stat)}
	, _stat{stat}
	, _pos{0}
{}

ZipEntryReadStreamImp::~ZipEntryReadStreamImp()
{
	_zipEntry.reset();
}

bool ZipEntryReadStreamImp::opened() const noexcept 
{ 
	return _zipEntry->opened();
}

ui64 ZipEntryReadStreamImp::size() const noexcept
{ 
	return _zipEntry->size(); 
}

bool ZipEntryReadStreamImp::seek(ui64 offset) noexcept
{
	early_return(offset == _pos, true);

	EXPECTS(size() > 0, false);

	auto const isCompressedZipEntry = !(_stat.comp_method       == 0);
	auto const isEencryptedZipEntry = !(_stat.encryption_method == 0);

	auto const isSimpleZipEntry = !isCompressedZipEntry && !isEencryptedZipEntry;
	EXPECTS(isSimpleZipEntry, false);

	ui64 new_pos = std::min(offset, size());

	if (!_zipEntry->seek(new_pos, SEEK_SET))
		return false;

	_pos = new_pos;

	return true;
}

i64 ZipEntryReadStreamImp::read(std::span<u8> data) noexcept
{
	EXPECTS(data.size() != 0, { -1ll });

	ui64 readEnd = std::min(_pos + data.size(), this->size());
	i64 readSize = readEnd - _pos;

	early_return(readSize <= 0, 0);

	auto const readCount = _zipEntry->read(data.data(), readSize);
	ENSURES(readCount == readSize, -1ll);

	_pos += readSize;

	return readSize;
}

i64 ZipEntryReadStreamImp::write(std::span<u8 const> data) noexcept
{
	assert(!"ZipEntryReadStreamImp::Write(std::span<u8 const> data)!");
	return -1ll;
}
