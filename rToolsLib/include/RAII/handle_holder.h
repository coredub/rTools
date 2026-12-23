#pragma once

#include <utility>
#include <cassert>

namespace RAII
{
	template<typename TRAITS>
	class handle_holder final
	{
		using type = typename TRAITS::type;

		type   _handle = TRAITS::default_value();

	public:
		~handle_holder()
		{
			if (TRAITS::default_value() != _handle)
				TRAITS::destroy(_handle);
		}

		handle_holder(const handle_holder&) = delete;
		handle_holder() noexcept = default;
		handle_holder(type value)        noexcept : _handle{ value } {}
		handle_holder(handle_holder&& r) noexcept : _handle{ std::exchange(r._handle, TRAITS::default_value()) } {}

		handle_holder& operator=(handle_holder&& r) noexcept
		{
			assert(this != std::addressof(r) && "handle_holder& operator=(handle_holder&& r): ! this == &r");
			handle_holder(std::move(r)).swap(*this);
			return *this;
		}

		void swap(handle_holder& r) && noexcept { using std::swap; swap(_handle, r._handle); }

		operator bool() const noexcept { return TRAITS::default_value() != _handle; }
		type     get()  const noexcept { return _handle; }
		operator type() const noexcept { return get(); }
	};
}
