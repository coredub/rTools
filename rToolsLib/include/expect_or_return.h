#pragma once

#define expect_or_return(condition, ...)   \
    do {                                   \
        if (!static_cast<bool>(condition)) \
        {                             \
            return __VA_ARGS__;       \
        }                             \
    } while (0)