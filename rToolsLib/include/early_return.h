#pragma once

#define early_return(condition, ...)      \
    do {                                  \
        if (static_cast<bool>(condition)) \
        {                            \
            return __VA_ARGS__;      \
        }                            \
    } while (0)
