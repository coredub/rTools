#pragma once

#include <type_traits>
#include <iterator>
#include <vector>
#include <limits>
#include <random>
#include <algorithm>

#include "early_return.h"


namespace rtools
{
	struct VectorUtils final
	{
		template <typename Iterator>
		static void RandomFill( Iterator begin, Iterator end )
		{
			using Value = typename std::iterator_traits<Iterator>::value_type;

			static_assert(std::is_integral<Value>::value, "only integer values");

			auto const size = std::distance(begin, end);
			early_return(size <= 0);

			auto const min = std::numeric_limits<Value>::min();
			auto const max = std::numeric_limits<Value>::max();

			std::random_device               seed;
			std::mt19937                     engine(seed());
			std::uniform_int_distribution<>  dist(min, max);

			std::generate(begin, end, [&] { return static_cast<Value>(dist(engine)); });
		}
	};
}