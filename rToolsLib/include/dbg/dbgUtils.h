#pragma once

#include <streambuf>
#include <sstream>

extern "C" __declspec(dllimport) void __stdcall OutputDebugStringA(const char *);

namespace dbg
{
	template <class CharT, class Traits = std::char_traits<CharT>>
	struct vs_dbg_streambuf: std::basic_streambuf<CharT, Traits>
	{
		using super_t = std::basic_streambuf<CharT, Traits>;
		using typename super_t::char_type;
		using typename super_t::int_type;

		std::streamsize xsputn(const char_type* s, std::streamsize n) override
		{
			::OutputDebugStringA(s);
			return n;
		}

		int_type overflow(int_type ch) override
		{
			char_type str[2]; str[0] = static_cast<char_type>(ch); str[1] = '\0';

			::OutputDebugStringA(str);
			return ch;
		}
	};

	class SStr
	{
		std::stringstream  _sstream;

	public:
		template<class T>
		SStr& operator<< (const T& arg)
		{
			_sstream << arg;
			return *this;
		}
		operator std::string() const { return _sstream.str(); }
	};

	// Usage

	// Dbg( SStr() << "   nextFrameIndex   ==" << nextFrameIndex << "\n" );

	// //dbg::vs_dbg_streambuf<decltype(std::cout)::char_type>  vssb;
	//dbg::vs_dbg_streambuf<char>  vssb;
	//std::ostream         dbgout(&vssb);

	//dbgout << "text\n";
}
