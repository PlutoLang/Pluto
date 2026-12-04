#pragma once

#include "base.hpp"

NAMESPACE_SOUP
{
	class TransientTokenRef;

	class TransientToken
	{
		friend TransientTokenRef;

	protected:
		TransientTokenRef* first_ref = nullptr;

	public:
		TransientToken() noexcept = default;

		TransientToken(const TransientToken&) noexcept
			: TransientToken() // a class with transient token that is default copy-constructed still gets its own transient token, default construct
		{
		}

		TransientToken(TransientToken&& other) noexcept
			: first_ref(other.first_ref)
		{
			other.first_ref = nullptr;
			updateRefPointers(this);
		}

		TransientToken& operator=(const TransientToken&)
		{
			// a class that is default copy-assigned does not have its transient token changed, no-op
			return *this;
		}

		TransientToken& operator=(TransientToken&& other) noexcept;

		~TransientToken() noexcept
		{
			refresh();
		}

		// Invalidates all references using this token.
		void refresh() noexcept
		{
			updateRefPointers(nullptr);
		}

	protected:
		void updateRefPointers(TransientToken* new_addr) noexcept;
	};

	class TransientTokenRef
	{
		friend TransientToken;

	protected:
		TransientTokenRef* next;
		TransientToken* ptr;

	public:
		TransientTokenRef() noexcept
			: next(nullptr), ptr(nullptr)
		{
		}

		TransientTokenRef(TransientToken& tt) noexcept
			: next(nullptr), ptr(&tt)
		{
			linkedListReplace(nullptr, this);
		}

		TransientTokenRef(const TransientTokenRef& other) noexcept
			: next(nullptr), ptr(other.ptr)
		{
			if (isValid())
			{
				linkedListReplace(nullptr, this);
			}
		}

		TransientTokenRef(TransientTokenRef&& other) noexcept
			: next(other.next), ptr(other.ptr)
		{
			if (isValid())
			{
				linkedListReplace(&other, this);
			}
			other.forget();
		}

		TransientTokenRef& operator=(TransientToken& new_tt) noexcept
		{
			if (isValid())
			{
				linkedListReplace(this, this->next);
			}
			this->next = nullptr;
			this->ptr = &new_tt;
			linkedListReplace(nullptr, this);
			return *this;
		}

		TransientTokenRef& operator=(const TransientTokenRef& other) noexcept
		{
			if (isValid())
			{
				linkedListReplace(this, this->next);
			}
			this->next = nullptr;
			this->ptr = other.ptr;
			linkedListReplace(nullptr, this);
			return *this;
		}

		TransientTokenRef& operator=(TransientTokenRef&& other) noexcept
		{
			if (isValid())
			{
				linkedListReplace(this, this->next);
			}
			this->next = other.next;
			this->ptr = other.ptr;
			linkedListReplace(&other, this);
			other.forget();
			return *this;
		}

		~TransientTokenRef() noexcept
		{
			if (isValid())
			{
				linkedListReplace(this, this->next);
			}
		}

	protected:
		// Assumes that `this->ptr != nullptr`.
		void linkedListReplace(TransientTokenRef* from, TransientTokenRef* to) noexcept
		{
			TransientTokenRef** node = &ptr->first_ref;
			while (*node != from)
			{
				SOUP_ASSUME(*node != nullptr);
				node = &(*node)->next;
			}
			*node = to;
		}

		// Assumes that the linked list no longer points to `this`.
		void forget() noexcept
		{
			this->next = nullptr;
			this->ptr = nullptr;
		}

	public:
		[[nodiscard]] bool isValid() const noexcept
		{
			return ptr != nullptr;
		}

		operator bool() const noexcept
		{
			return ptr != nullptr;
		}

		void reset() noexcept
		{
			if (isValid())
			{
				linkedListReplace(this, this->next);
			}
			forget();
		}
	};

	inline void TransientToken::updateRefPointers(TransientToken* new_addr) noexcept
	{
		for (TransientTokenRef* ref = first_ref; ref; ref = ref->next)
		{
			ref->ptr = new_addr;
		}
	}

	inline TransientToken& TransientToken::operator=(TransientToken&& other) noexcept
	{
		TransientTokenRef** tail = &first_ref;
		while (*tail != nullptr)
		{
			tail = &(*tail)->next;
		}
		*tail = other.first_ref;
		other.updateRefPointers(this);
		other.first_ref = nullptr;
		return *this;
	}
}
