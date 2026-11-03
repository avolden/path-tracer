#pragma once

#include <initializer_list.hh>

namespace mc
{
	class string;
	class string_view;
}

namespace pt::path
{
	mc::string join(std::initializer_list<mc::string_view> ilist);
}