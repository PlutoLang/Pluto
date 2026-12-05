#pragma once

#include "base.hpp"
#include "cursed.hpp"
#include "TransientToken.hpp"

NAMESPACE_SOUP
{
	// Clang <18 did not support member pointers to base class properties as template parameters
	// GCC still doesn't: https://gcc.gnu.org/bugzilla/show_bug.cgi?id=114620
#if SOUP_CPP20 && (!defined(__GNUC__) || defined(__clang__)) && (!defined(__clang_major__) || __clang_major__ >= 18 || SOUP_CODE_INSPECTOR)
	template <class T, TransientToken T::* ttmember>
	class WeakRefCustomProperty : public TransientTokenRef
	{
	public:
		using TransientTokenRef::TransientTokenRef;

		WeakRefCustomProperty(T& inst) noexcept
			: TransientTokenRef(*const_cast<TransientToken*>(&(inst.*ttmember)))
		{
		}

		auto& operator=(T& new_inst) noexcept
		{
			TransientTokenRef::operator=(new_inst.*ttmember);
			return *this;
		}

		[[nodiscard]] T* getPointer() const noexcept
		{
			SOUP_IF_LIKELY (isValid())
			{
				return reinterpret_cast<T*>(reinterpret_cast<uintptr_t>(ptr) - offsetofp(ttmember));
			}
			return nullptr;
		}
	};

	// Without this, a static_cast may be needed which would most likely make the compiler (MSVC) unable to match the base type for constructor 'using'.
	template <class T>
	inline constexpr TransientToken T::* transient_token_ptr = &T::transient_token;

	// To make your structs weakref-able, simply add this property -> soup::TransientToken transient_token;
	template <class T>
	class WeakRef : public WeakRefCustomProperty<T, transient_token_ptr<T>>
	{
	public:
		using Base = WeakRefCustomProperty<T, transient_token_ptr<T>>;

		using Base::Base;

		WeakRef(T& inst) noexcept
			: Base(inst)
		{
		}
	};
#else
	// To make your structs weakref-able, simply add this property -> soup::TransientToken transient_token;
	template <class T>
	class WeakRef : public TransientTokenRef
	{
	public:
		using TransientTokenRef::TransientTokenRef;

		WeakRef(T& inst) noexcept
			: TransientTokenRef(*const_cast<TransientToken*>(&inst.transient_token))
		{
		}

		WeakRef<T>& operator=(T& new_inst) noexcept
		{
			TransientTokenRef::operator=(new_inst.transient_token);
			return *this;
		}

		[[nodiscard]] T* getPointer() const noexcept
		{
			SOUP_IF_LIKELY (isValid())
			{
				return reinterpret_cast<T*>(reinterpret_cast<uintptr_t>(ptr) - SOUP_OFFSETOF(T, transient_token));
			}
			return nullptr;
		}
	};
#endif
}
