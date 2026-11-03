#include "lock.hh"

#include <win32/threads.h>

namespace pt
{
	mutex::mutex()
	{
		InitializeSRWLock((SRWLOCK*)&handle_);
	}

	mutex::~mutex() {}

	void mutex::lock()
	{
		AcquireSRWLockExclusive((SRWLOCK*)&handle_);
	}

	void mutex::lock_shared()
	{
		AcquireSRWLockShared((SRWLOCK*)&handle_);
	}

	void mutex::unlock()
	{
		ReleaseSRWLockExclusive((SRWLOCK*)&handle_);
	}

	void mutex::unlock_shared()
	{
		ReleaseSRWLockShared((SRWLOCK*)&handle_);
	}
}