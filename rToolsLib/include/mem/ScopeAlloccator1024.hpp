#pragma once

#include "api.h"
#include "types.h"

#include <memory_resource>

namespace mem
{
	template<int S>
	class rAPI ScopeAlloccator final
	{
		//constexpr size_t                          capacity{1024};
		enum { capacity = S };

		std::array<u8, capacity>             _memory_pool;
		std::pmr::monotonic_buffer_resource  _monotonic_resource;
		std::pmr::polymorphic_allocator<u8>  _allocator;
		std::pmr::vector<u8>                 _vector;
		u8*                                  _memory;
		size_t                               _size{ 0 };

	public:
		explicit 
		ScopeAlloccator()
			: _monotonic_resource{ std::data(_memory_pool),
			                       std::size(_memory_pool),
			                       std::pmr::null_memory_resource() }
			, _allocator{ &_monotonic_resource }
			, _vector(capacity-16, 0, _allocator)
			, _memory(std::data(_vector))
		{}

		NONCOPYABLE(ScopeAlloccator);
		NONMOVABLE(ScopeAlloccator);

		u8* const alloccate(size_t n)
		{
			if ( _size + n <= capacity )
			{
				auto const memory = _memory;
				_size   += n;
				_memory += n;
				return memory;
			}

			assert( !"ScopeAlloccator::alloccateInScope(): !");

			return nullptr;
		}

		size_t size() const { return _size; }
	};

	using ScopeAlloccator1024 = ScopeAlloccator<1024>;
}