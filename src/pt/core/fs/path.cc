#include "path.hh"

#include <string.hh>

namespace pt::path
{
	mc::string join(std::initializer_list<mc::string_view> ilist)
	{
		mc::string res;
		uint32_t   req_size {0};
		for (mc::string_view const& frag : ilist)
			req_size += frag.size();
		res.reserve(req_size + ilist.size() - 1);

		for (auto frag = ilist.begin(); frag != ilist.end(); ++frag)
		{
			res.append(*frag);
			if (!frag->ends_with('/') && frag != ilist.end() - 1)
				res.append(1, '/');
		}

		return res;
	}
}