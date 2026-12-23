#pragma once

#include <cassert>
#include <memory>  // std::addressof
#include <utility> // std::swap

// Based on ideas from
// https://gist.github.com/arkfps/8b6e82f7158ccf39f470#file-overload_raii-cc
// arkfps / overload_raii.cc

namespace RAII
{
	template<typename ResourceTag,
			 typename ResourceType, ResourceType _invalidValue>
	class UniqueResource final
	{
		ResourceType _resource{_invalidValue};

	public:
		~UniqueResource() { Cleanup(); }

		UniqueResource() noexcept = default;
		explicit UniqueResource(ResourceType resource) noexcept : _resource{resource} {}

		UniqueResource(const UniqueResource&)            = delete;
		UniqueResource& operator=(const UniqueResource&) = delete;

		UniqueResource(UniqueResource&& r) noexcept : _resource{ std::exchange(r._resource, _invalidValue) } {}

		UniqueResource& operator=(UniqueResource&& r) noexcept
		{
			assert(this != std::addressof(r) && "UniqueResource& operator=(UniqueResource&& r): ! this == &r");
			UniqueResource(std::move(r)).swap(*this);
			return *this;
		}

		void              swap(UniqueResource& r) noexcept { using std::swap; swap(_resource, r._resource); }

		// release() ????

		void              reset() noexcept { Cleanup(); }

		explicit operator bool()          const noexcept { return _resource != _invalidValue; }
		operator const    ResourceType&() const noexcept { return _resource; }

	private:
		void Cleanup() noexcept
		{
			if (_resource != _invalidValue)
			{
				CloseResource();
				_resource = _invalidValue;
			}
		}

		static constexpr bool False() noexcept { return false; }

		void CloseResource() noexcept { static_assert(False(), "This function must be explicitly specialized."); }
	};
}
