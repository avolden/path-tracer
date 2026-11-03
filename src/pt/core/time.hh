#pragma once

#include <stdint.h>

#if PT_LINUX() || PT_MAC()
#include <time.h>
#endif

namespace pt
{
	namespace time
	{
#if PT_WINDOWS()
		using stamp = int64_t;
#elif PT_LINUX() || PT_MAC()
		using stamp = timespec;
#endif

		stamp now();

		double elapsed_sec(stamp start, stamp end);
		double elapsed_ms(stamp start, stamp end);
	}
}