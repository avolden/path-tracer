#include "bump_alloc.hh"

namespace pt
{
	bump_alloc::bump_alloc(uint8_t* buf, uint32_t l)
	: ptr {buf}
	, len {l}
	{}
}