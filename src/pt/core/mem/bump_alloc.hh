#pragma once

#include <utility.hh>

#include <stdint.h>

namespace pt
{
	struct bump_alloc
	{
		bump_alloc(uint8_t* buf, uint32_t size);
		bump_alloc(bump_alloc const&) = delete;

		bump_alloc& operator=(bump_alloc const&) = delete;

		template <typename T, typename... Args>
		T* alloc(Args... args);

		uint8_t* ptr {nullptr};
		uint32_t len;
		uint32_t off {0};
	};

	template <uint32_t S>
	struct bump_stack_alloc : public bump_alloc
	{
		bump_stack_alloc();

		uint8_t buf[S];
	};
}

namespace pt
{
	template <typename T, typename... Args>
	T* bump_alloc::alloc(Args... args)
	{
		uint8_t* aligned_ptr =
			(uint8_t*)((uintptr_t(ptr + off) + alignof(T) - 1) & ~(alignof(T) - 1));

		if (aligned_ptr + sizeof(T) > ptr + len)
			return nullptr;

		new (aligned_ptr) T(mc::forward<Args>(args)...);

		off += sizeof(T);

		return reinterpret_cast<T*>(aligned_ptr);
	}

	template <uint32_t S>
	bump_stack_alloc<S>::bump_stack_alloc()
	: bump_alloc(buf, S)
	{}
}