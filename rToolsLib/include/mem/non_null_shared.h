#pragma once

#include <memory>
#include <string>

//#include <nonstd/expected.hpp>
//#include <tl/expected.hpp>
#include <expected>

#include "early_return.h"

namespace mem
{
	template <typename I>
	class non_null_shared : public std::shared_ptr<I>
	{
	private:
		using super__ = std::shared_ptr<I>;

		inline explicit non_null_shared(I* p)             : super__(p)                 { if (!super__::get())  ::abort(); }
		inline explicit non_null_shared(super__&& shared) : super__(std::move(shared)) { if (!super__::get())  ::abort(); }

		template <typename U, typename... arguments_type>
		friend auto MakeNonNullShared(arguments_type&&... args) noexcept -> std::expected<non_null_shared<U>, std::string>;

		template<typename U>
		friend auto CloneToNonNullShared(std::shared_ptr<U> shared) noexcept -> std::expected<non_null_shared<U>, std::string>;

		template<typename U>
		friend auto ToNonNullShared(std::shared_ptr<U> && shared) noexcept -> std::expected<non_null_shared<U>, std::string>;

		template<typename O, typename U>
		friend auto ConvertNonNullShared(non_null_shared<U> nNullShared) noexcept -> non_null_shared<O>;

		template<typename U>
		friend auto MakeNonNullPaleShared(U* p) noexcept -> std::expected<non_null_shared<U>, std::string>;
	};

	template <typename U, typename... arguments_type>
	inline auto MakeNonNullShared(arguments_type&&... args) noexcept -> std::expected<non_null_shared<U>, std::string>
	try
	{
		auto shared = std::make_shared<U>(std::forward<arguments_type>(args)...);
		early_return(!shared,
		             std::unexpected("MakeNonNullShared(arguments_type&&... args): !shared"));

		return non_null_shared<U>{ shared };
	}
	catch (...) { return std::unexpected("MakeNonNullShared(arguments_type&&... args): error!"); }

	template<typename U>
	inline auto CloneToNonNullShared(std::shared_ptr<U> shared) noexcept -> std::expected<non_null_shared<U>, std::string>
	{
		early_return(!shared,
		             std::unexpected("CloneToNonNullShared(std::shared_ptr<U> shared) : !shared"));

		return non_null_shared<U>{ std::move(shared) };
	}

	template<typename U>
	inline auto ToNonNullShared(std::shared_ptr<U>&& shared) noexcept -> std::expected<non_null_shared<U>, std::string>
	{
		early_return(!shared,
		             std::unexpected("ToNonNullShared(std::shared_ptr<U>&& shared): !shared"));

		return non_null_shared<U>{ std::move(shared) };
	}

	template<typename O, typename U>
	inline auto ConvertNonNullShared(non_null_shared<U> nNullShared) noexcept -> non_null_shared<O>
	{
		return *ToNonNullShared(std::static_pointer_cast<O>(nNullShared));
	}

	template<typename U>
	inline auto MakeNonNullPaleShared(U* p) noexcept -> std::expected<non_null_shared<U>, std::string>
	{
		early_return(!p, std::unexpected("MakeNonNullPaleShared(): !p"));

		return non_null_shared<U>{ std::shared_ptr<U>(std::shared_ptr<int>(), p) };
	}
}
