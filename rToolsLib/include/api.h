#pragma once

#if defined(_MSC_VER)
    #define API_EXPORT __declspec(dllexport)
    #define API_IMPORT __declspec(dllimport)
#elif defined(__GNUC__)  //  GCC
    #define API_EXPORT __attribute__( ( visibility( "default" ) ) )
    #define API_IMPORT
#endif


#if defined(RTOOLSLIB_STATIC)
#   define rAPI
#else
#   if defined(RTOOLSLIB_EXPORTS)
#       define rAPI API_EXPORT
#   else
#       define rAPI API_IMPORT
#   endif
#endif
