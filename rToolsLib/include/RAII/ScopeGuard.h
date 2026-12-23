#pragma once

#include <functional>

namespace RAII
{
	class ScopeGuard final
	{
		std::function<void()> _undoFunc{ [](){} };

	public:
		~ScopeGuard() { _undoFunc(); }

		template <typename Callable>
		//[[nodiscard]] explicit
		ScopeGuard(Callable&& undoFunc) noexcept : _undoFunc(std::forward<Callable>(undoFunc)) {}

		ScopeGuard()                                      = delete;
		ScopeGuard(const ScopeGuard& )                    = delete;
		ScopeGuard(      ScopeGuard&&)                    = delete;
		auto operator=(const ScopeGuard& ) -> ScopeGuard& = delete;
		auto operator=(      ScopeGuard&&) -> ScopeGuard& = delete;

		auto commit() noexcept -> void { _undoFunc = [](){}; }
	};

	template <typename Callable>
	[[nodiscard]] auto defer(Callable&& callback) noexcept
	{
		return ScopeGuard{std::forward<Callable>(callback)};
	}

	using Finally = ScopeGuard;
}
