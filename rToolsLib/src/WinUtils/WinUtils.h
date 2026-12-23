#pragma once

#include <string>

namespace rtools
{
	struct WinUtils final
	{
		static std::string  FromWideString(const wchar_t* pwsz) noexcept;
		static std::string  FromWideString(std::wstring_view s) noexcept;
		static std::wstring ToWideString(const std::string& s) noexcept;
		static std::wstring ToWideString(std::string_view s) noexcept;

		static std::string  GetLastErrorAsString() noexcept;
	};
}
