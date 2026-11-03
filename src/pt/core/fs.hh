#pragma once

#include <stddef.h>
#include <stdint.h>

#include <string.hh>
#include <string_view.hh>
#include <vector.hh>

namespace pt::fs
{
	using handle = void*;

	enum mode
	{
		r,
		rw,
		rwa,

		count
	};

	handle open(mc::string_view path, mode mode);
	void   close(handle h);

	uint32_t read(handle h, void* buf, uint32_t size);
	uint32_t write(handle h, void* buf, uint32_t size);
	uint32_t skip(handle h, uint32_t size);

	size_t file_size(mc::string_view path);
	size_t file_size(handle h);

	mc::vector<mc::string> list_files(mc::string_view dir);
}