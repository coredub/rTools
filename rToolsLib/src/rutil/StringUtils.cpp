#include "rutil/StringUtils.h"

using namespace rutil;

std::string StringUtils::Trim(const std::string& s)
{
	std::string result = s;

	result.erase(result.begin(), std::find_if(result.begin(), result.end(), [](unsigned char ch)
		{
			return !std::isspace(ch);
		}));

	result.erase(std::find_if(result.rbegin(), result.rend(), [](unsigned char ch)
		{
			return !std::isspace(ch);
		}).base(), result.end());

	return result;
}

std::vector<std::string> StringUtils::Split(const std::string& s, char delimiter)
{
	std::vector<std::string> tokens;
	std::string              token;
	std::string              result = s;

	for (char ch : s)
	{
		if (ch == delimiter)
		{
			if (!token.empty())
			{
				tokens.push_back(token);
				token.clear();
			}
		}
		else
			token += ch;
	}

	if (!token.empty())
		tokens.push_back(token);

	return tokens;
}

std::string StringUtils::Replace(const std::string& s, const std::string& oldStr, const std::string& newStr)
{
	std::string result = s;
	size_t pos = 0;
	while ((pos = result.find(oldStr, pos)) != std::string::npos)
	{
		result.replace(pos, oldStr.length(), newStr);
		pos += newStr.length();
	}
	return result;
}

std::string StringUtils::Substring(const std::string& s, size_t start, size_t length)
{
	if (start >= s.length()) return {};

	return s.substr(start, length);
}

std::wstring StringUtils::ConvertWinSlash(const std::wstring& s)
{
	const std::wstring winSlash = L"\\";
	const std::wstring to       = L"/";
	auto const winSlashLen = winSlash.length();

	std::wstring result = s;

	size_t start_pos = 0;
	while ((start_pos = result.find(winSlash, start_pos)) != std::string::npos)
	{
		result.replace(start_pos, winSlashLen, to);
		start_pos += to.length();
	}

	return result;
}
