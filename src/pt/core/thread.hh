#pragma once

#include <stdint.h>

#include <function.hh>
#include <string_view.hh>

namespace pt
{
	class thread
	{
	public:
		enum class status
		{
			not_started,
			running,
			terminated
		};

		struct state_result
		{
			status  status;
			int32_t exit_code;
		};

		thread() = default;

		thread(mc::string_view name, mc::function<int32_t(void*)> fn, void* ud);
		thread(thread&&);
		~thread();

		thread& operator=(thread&&);

		// TODO custom tid type ?
		uint32_t     id() const;
		state_result state() const;

		void join();

	private:
		void* handle_ {nullptr};
	};
}