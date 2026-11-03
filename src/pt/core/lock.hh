#pragma once

namespace pt
{
	class mutex
	{
	public:
		mutex();
		~mutex();

		void lock();
		void lock_shared();

		void unlock();
		void unlock_shared();

	private:
		void* handle_;
	};
}