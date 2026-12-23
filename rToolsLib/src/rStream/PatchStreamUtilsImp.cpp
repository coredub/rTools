#include "rFile/PatchStream.h"
#include "rStream/ValidateStream.h"
#include "rStream/StreamUtils.h"
#include "rStream/ScopeStreamGuard.h"
#include "rutil/VectorUtils.h"

#include "Expects_Ensures.h" // with assert()
#include "early_return.h"

#include <algorithm>
#include <cstring>
#include <cassert>

using namespace rfile;
using rtools::ByteVector;
using rstreams::ScopeStreamGuard;

using rstreams::ValidateStream;
using SU   = rstreams::StreamUtils;


std::expected<ByteVector, std::string> 
PatchStreamUtils::ExtractSignature(rstreams::IStream& stream, ui64 originalSignatureLen, ui64 offset)
{
	auto const precondition = true
		&& ValidateStream::CheckReadStreamOffset(stream, offset)
		&& originalSignatureLen != 0;
		//&& (offset + originalSignatureLen) <= stream->size();

	EXPECTS(precondition,
	        std::unexpected("PatchStreamUtils::ExtractSignature(): !precondition"));

	ScopeStreamGuard _(stream);

	auto const seekResult = stream.seek(offset);
	ENSURES(seekResult,
	        std::unexpected("PatchStreamUtils::ExtractSignature(): !stream->seek( offset )"));

	ByteVector signature(std::min(originalSignatureLen, as<ui64>(stream.size() - offset)));

	ENSURES(SU::ReadVectorData(stream, signature.size( ), signature),
	        std::unexpected("PatchStreamUtils::ExtractSignature(): StreamUtils::ReadVectorData() error"));

	return signature;
}

std::vector<Patch> PatchStreamUtils::GenerateRandomPatch(const std::vector<ui64>& offsets,
                                                         ui64 originalSignatureLen)
{
	std::vector<Patch> patches;

	for( auto const & offset : offsets )
	{
		Patch patch;
		      patch.offset = offset;
		      patch.bytes.resize(originalSignatureLen);

		RandomFill( patch );

		patches.emplace_back(std::move(patch));
	}

	return patches;
}

bool PatchStreamUtils::Apply(const Patch& patch, const ui64 dataPos, std::span<u8> data)
{
	auto const precondition = true
		&& data.size() != 0
		&& !patch.bytes.empty();

	EXPECTS(precondition, false);

	auto const dataEnd = dataPos + data.size();
	decltype ( dataEnd ) patchEnd = patch.offset + as<ui64>(patch.bytes.size());

	auto const patchedIntervalStart = std::max(dataPos, patch.offset);
	auto const patchedIntervalEnd   = std::min(dataEnd, patchEnd);
	auto const patchedIntervalSize  = patchedIntervalEnd - patchedIntervalStart;

	early_return(!(patchedIntervalSize > 0), false);

	void*       dest   = &data.data()[patchedIntervalStart - dataPos];
	void const* source = &patch.bytes.data()[patchedIntervalStart - patch.offset];

	std::memcpy(dest, source, as<size_t>(patchedIntervalSize));

	return true;
}

void PatchStreamUtils::RandomFill(Patch& patch)
{
	rtools::VectorUtils::RandomFill(std::begin(patch.bytes), std::end(patch.bytes));
}
