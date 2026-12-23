#pragma once

#include <memory>

namespace mem
{
	template<class T>
	constexpr void destroy_at(T* p) { p->~T(); }

	struct Destroyer final
	{
		template<typename T>
		void operator()(T* p) const 
		{
			static_assert(0 < sizeof(T), "can't delete an incomplete type");
			destroy_at(p);
		}
	};

	template<class I>
	using auto_unique_ptr = std::unique_ptr<I, Destroyer>;

	template<typename Tag,
	         class I, size_t AlignOf, size_t S, typename... Types>
	class StackSpaceStorage4Impl
	{
		static constexpr size_t _alignoff = AlignOf;
		static constexpr size_t _capacity = S;

		alignas(_alignoff) char  _space[_capacity]{ 0 };

		template<class IMPL>
		auto Validate() noexcept -> void
		{
			static_assert(_capacity == sizeof(IMPL),  "StackSpaceStorage4Impl::CleanStorage(): ! _capacity == sizeof(IMPL class)");
			static_assert(_alignoff == alignof(IMPL), "StackSpaceStorage4Impl::CleanStorage(): ! _alignoff == alignof(IMPL class)");
		}

	public:
		explicit StackSpaceStorage4Impl() = default;

		NONCOPYABLE(StackSpaceStorage4Impl);
		NONMOVABLE(StackSpaceStorage4Impl);

		auto Make(Types &&... args) noexcept -> auto_unique_ptr<I>;
	};

	template<typename Tag,
	         class I, size_t AlignOf, size_t S, typename... Types>
	class StackSpaceStorageBox4Impl final 
		: public StackSpaceStorage4Impl<Tag, I, AlignOf, S, Types...>
	{
		auto_unique_ptr<I> _pimpl = nullptr;

	public:
		explicit StackSpaceStorageBox4Impl() = delete;
		auto_unique_ptr<I> Make(Types &&... args) && noexcept = delete;

		explicit StackSpaceStorageBox4Impl(Types &&... args)
		{
			_pimpl = __super::Make(std::forward<Types>(args)...);
		}

		I* get()              const noexcept { return _pimpl.get(); }
		      I& operator()()       noexcept { return *_pimpl.get(); }
		const I& operator()() const noexcept { return *_pimpl.get(); }

		explicit operator bool() const noexcept { return _pimpl.get() != nullptr; }
	};

	template<typename ClassTag,
	         class I, typename... Types>
	class UniqueMaker4Impl final
	{
	public:
		static auto Make(Types &&... args) noexcept -> std::unique_ptr<I>;
	};

	template<typename ClassTag,
	         class I, typename... Types>
	class SharedMaker4Impl final
	{
	public:
		static auto Make(Types &&... args) noexcept -> std::shared_ptr<I>;
	};

	template<class I>
	auto ToPaleShared(I* p) noexcept -> std::shared_ptr<I> { return { std::shared_ptr<void>(), p }; }

	template<class I>
	auto IsPaleShared(const std::shared_ptr<I>& ptr) noexcept -> bool
	{
		auto const isNoReferences = ptr.use_count() == 0;
		auto const isNotNull      = ptr.get() != nullptr;

		return isNoReferences && isNotNull;
	}
}
/*
namespace std
{
	template<typename Derived, typename Base, typename Deleter>
	std::unique_ptr<Derived, Deleter> static_unique_ptr_cast( std::unique_ptr<Base, Deleter>&& p )
	{
		auto d = static_cast<Derived *>(p.release());
		return std::unique_ptr<Derived, Deleter>(d, std::move(p.get_deleter()));
	}

	template <typename To, typename From, typename Deleter>
	std::unique_ptr<To, Deleter> dynamic_unique_ptr_cast(std::unique_ptr<From, Deleter>&& p)
	{
		if (To* cast = dynamic_cast<To*>(p.get()))
		{
			std::unique_ptr<To, Deleter> result(cast, std::move(p.get_deleter()));
			p.release();
			return result;
		}
		//return std::unique_ptr<To, Deleter>(nullptr); // or throw std::bad_cast() if you prefer
		return std::unique_ptr<To, Deleter>(nullptr, p.get_deleter());
	}
}*/
