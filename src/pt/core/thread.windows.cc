#include "thread.hh"
#include "string_encoding.hh"

#include <function.hh>

#include <stdint.h>
#include <win32/threads.h>

namespace pt
{
	namespace
	{
		struct thread_payload
		{
			mc::function<int32_t(void*)> fn;
			void*                        ud;
		};

		DWORD thread_start_win(void* param)
		{
			thread_payload* payload = reinterpret_cast<thread_payload*>(param);

			int32_t return_code = payload->fn(payload->ud);

			delete payload;
			return return_code;
		}
	}

	thread::thread(mc::string_view name, mc::function<int32_t(void*)> fn, void* ud)
	{
		thread_payload* payload = new thread_payload;
		payload->fn = static_cast<mc::function<int32_t(void*)>&&>(fn);
		payload->ud = ud;

		handle_ = CreateThread(nullptr, 0, thread_start_win, payload, 0, 0);

		if (handle_)
		{
			STACK_STR_VIEW_TO_WCHAR(name, wname);
			SetThreadDescription(handle_, wname);
		}
	}

	thread::thread(thread&& other)
	{
		handle_ = other.handle_;
		other.handle_ = nullptr;
	}

	thread::~thread() {}

	thread& thread::operator=(thread&& other)
	{
		if (handle_)
			join();

		handle_ = other.handle_;
		other.handle_ = nullptr;
		return *this;
	}

	uint32_t thread::id() const
	{
		if (handle_)
			return GetThreadId(handle_);

		return 0;
	}

	thread::state_result thread::state() const
	{
		if (!handle_)
			return {status::not_started, 0};

		if (WaitForSingleObject(handle_, 0) == WAIT_OBJECT_0)
		{
			int32_t exit_code;
			GetExitCodeThread(handle_, (DWORD*)&exit_code);
			return {status::terminated, exit_code};
		}
		else
		{
			return {status::running, 0};
		}
	}

	void thread::join()
	{
		WaitForSingleObject(handle_, INFINITE);
	}

}