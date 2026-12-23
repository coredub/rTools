#pragma once

#include "rStream/iStream.h"

namespace rstreams
{
	class ScopeStreamGuard final
	{
		IStream&  _parentStream;
		ui64      _pos{0};

	public:
		~ScopeStreamGuard() { _parentStream.seek(_pos); }
		explicit ScopeStreamGuard(IStream& stream) : _parentStream{ stream }, _pos{ stream.pos() } {}

		NONCOPYABLE(ScopeStreamGuard);
		NONMOVABLE(ScopeStreamGuard);
	};
}
