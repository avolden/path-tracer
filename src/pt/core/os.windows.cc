#include "os.hh"

#include <win32/sysinfo.h>

namespace pt::os
{
	uint32_t thread_count()
	{
		return GetActiveProcessorCount(ALL_PROCESSOR_GROUPS);
	}
}