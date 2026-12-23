#include "WinUtils/WinUtils.h"
#include "common.h"

#include <win32/misc.h>
#include <win32/file.h>

#include <system_error>

#include <codecvt>
#include <locale>

using namespace rtools;

// MB_PRECOMPOSED defuned in <winnls.h>

//  MBCS and Unicode Translation Flags.
//  Please use Unicode, either UTF-16 (WCHAR) or UTF-8 (CP_UTF8)
//
// MB_PRECOMPOSED and MB_COMPOSITE are deprecated, not recommended, and
// provide out-of-date behavior.
// Windows typically uses Unicode Normalization Form C type sequences,
// If explicit normalization forms are required, please use NormalizeString.
#define MB_PRECOMPOSED            0x00000001  // DEPRECATED: use single precomposed characters when possible.
#define MB_COMPOSITE              0x00000002  // DEPRECATED: use multiple discrete characters when possible.
#define MB_USEGLYPHCHARS          0x00000004  // DEPRECATED: use glyph chars, not ctrl chars
#define MB_ERR_INVALID_CHARS      0x00000008  // error for invalid chars



std::string WinUtils::FromWideString(const wchar_t* pwsz) noexcept
{
	//int len = ::WideCharToMultiByte(CP_ACP, 0, pwsz, (int)::wcslen(pwsz), NULL, 0, NULL, NULL);

	//std::string output(static_cast<size_t>(len), '\0');

	//if (len > 0)
	//	::WideCharToMultiByte(CP_ACP, 0, pwsz, (int)::wcslen(pwsz), output.data(), len, NULL, NULL);

	//return output;

	std::wstring input_wstr(pwsz, size_t(::wcslen(pwsz)));

	return std::wstring_convert<std::codecvt_utf8<wchar_t>>().to_bytes(input_wstr);
}

std::string  WinUtils::FromWideString(std::wstring_view s) noexcept
{
	//const wchar_t* pwsz = std::wstring{ s }.c_str();

	//int len = ::WideCharToMultiByte(CP_ACP, 0, pwsz, (int)::wcslen(pwsz), NULL, 0, NULL, NULL);

	//std::string output(static_cast<size_t>(len), '\0');

	//if (len > 0)
	//	::WideCharToMultiByte(CP_ACP, 0, pwsz, (int)::wcslen(pwsz), output.data(), len, NULL, NULL);

	//return output;

	return std::wstring_convert<std::codecvt_utf8<wchar_t>>().to_bytes(std::wstring(s));
}

std::wstring WinUtils::ToWideString(const std::string& s) noexcept
{
	//std::wstring_convert<std::codecvt_utf16<wchar_t>> converter2WCHAR;
	//std::wstring wideFileName = converter2WCHAR.from_bytes(fileName);
/*
	int len = ::MultiByteToWideChar(CP_ACP, 0, (LPCSTR)s.c_str(), (int)s.size(), nullptr, 0);

	std::wstring output(static_cast<size_t>(len), L'\0');

	if (len > 0)
		//conversion from string to LPWSTR:
		::MultiByteToWideChar(CP_ACP, MB_PRECOMPOSED, (LPCSTR)s.c_str(), (int)s.size(), output.data(), len);

	return output;
*/
	return std::wstring_convert<std::codecvt_utf8<wchar_t>>().from_bytes(s);
}

std::wstring WinUtils::ToWideString(std::string_view s) noexcept
{
	return WinUtils::ToWideString(as_string(s));
}

//Returns the last Win32 error, in string format. Returns an empty string if there is no error.
std::string WinUtils::GetLastErrorAsString() noexcept
{
	//wchar_t messageBuf[256];

	auto const errorID = ::GetLastError();
	if ( 0 == errorID )
		return {}; //No error message has been recorded
	
	return std::system_category().message(errorID);

	//size_t         messageBufSize = 256;
	//std::wstring   messageBuf(messageBufSize + 1, L'\0');

	//::FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
	//	NULL, errorID, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
	//	//messageBuf, (sizeof(messageBuf) / sizeof(wchar_t)), NULL);
	//	messageBuf.data(), DWORD(messageBufSize), NULL);

	//return WinUtils::FromWideString(messageBuf.data());
}
