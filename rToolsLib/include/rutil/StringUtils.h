#pragma once

#include "common.h"

#include <algorithm>

namespace rutil
{
	struct StringUtils final
	{
		static std::string ToUpperCase(std::string_view v) { return ToUpperCase(as_string(v)); }
		static std::string ToLowerCase(std::string_view v) { return ToLowerCase(as_string(v)); }

		static std::string ToUpperCase(const std::string& s)
		{
			auto result = s;
			std::transform(result.begin(), result.end(), result.begin(), ::toupper);
			return result;
		}

		static std::string ToLowerCase(const std::string& s)
		{
			auto result = s;
			std::transform(result.begin(), result.end(), result.begin(), ::tolower);
			return result;
		}

		static bool Contains(const std::string& s, const std::string& substr)
		{
			return s.find(substr) != std::string::npos;
		}

		static bool StartsWith(const std::string& s, const std::string& prefix)
		{
			return s.compare(0, prefix.length(), prefix) == 0;
		}

		static bool EndsWith(const std::string& s, const std::string& suffix)
		{
			if (suffix.length() > s.length()) return false;
			return s.compare(s.length() - suffix.length(), suffix.length(), suffix) == 0;
		}

		static i64 IndexOf(const std::string& s, const std::string& substr)
		{
			size_t pos = s.find(substr);
			return pos == std::string::npos ? -1 : as<i64>(pos);
		}

		static i64 LastIndexOf(const std::string& s, const std::string& substr)
		{
			size_t pos = s.rfind(substr);
			return pos == std::string::npos ? -1 : as<i64>(pos);
		}

		static std::string              Trim(const std::string& s);
		static std::vector<std::string> Split(const std::string& s, char delimiter);
		static std::string              Replace(const std::string& s, const std::string& oldStr, const std::string& newStr);
		static std::string              Substring(const std::string& s, size_t start, size_t length);

		static std::wstring             ConvertWinSlash(const std::wstring& s);
	};
}