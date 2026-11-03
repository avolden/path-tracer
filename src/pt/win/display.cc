#include "display.hh"

namespace pt
{
	display* display::instance_ {nullptr};

	display& display::get()
	{
		return *instance_;
	}
}