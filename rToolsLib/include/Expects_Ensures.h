#pragma once

#if defined gsl_lite_MINOR
#define EXPECTS(condition, ...)            \
    do {                                   \
        if (!static_cast<bool>(condition)) \
        {                       \
            Expects(condition); \
            return __VA_ARGS__; \
        }                       \
    } while (0)
#else
#define EXPECTS(condition, ...)            \
    do {                                   \
        if (!static_cast<bool>(condition)) \
        {                       \
            assert(condition);  \
            return __VA_ARGS__; \
        }                       \
    } while (0)
#endif

#if defined gsl_lite_MINOR
#define ENSURES(condition, ...)            \
    do {                                   \
        if (!static_cast<bool>(condition)) \
        {                       \
            Ensures(condition); \
            return __VA_ARGS__; \
        }                       \
    } while (0)
#else
#define ENSURES(condition, ...)            \
    do {                                   \
        if (!static_cast<bool>(condition)) \
        {                       \
            assert(condition);  \
            return __VA_ARGS__; \
        }                       \
    } while (0)
#endif
