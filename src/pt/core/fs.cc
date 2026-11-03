#include "fs.hh"
#include "fs/path.hh"

#include <stdint.h>
#include <string.h>

#include <win32/file.h>
#include <win32/io.h>

#include <string_view.hh>
#include <vector.hh>

namespace pt::fs
{
	namespace
	{
		constexpr size_t max_path = 260;

		template <uint32_t stack_size>
		struct null_terminate
		{
			null_terminate(mc::string_view str_view, uint32_t add_size = 0)
			: stored_size(str_view.size() + add_size)
			{
				if (stored_size < stack_size)
					str = buf;
				else
					str = new char[stored_size];

				memcpy(str, str_view.data(), str_view.size());
				str[stored_size] = '\0';
			}

			~null_terminate()
			{
				if (stored_size > stack_size)
					delete[] str;
			}

			char     buf[stack_size];
			char*    str;
			uint32_t stored_size;
		};

		struct file_modes

		{
			uint32_t access;
			uint32_t creation;
		};

		file_modes win32_access_from(mode mode)
		{
			// clang-format off
			static file_modes table[mode::count] {
				{GENERIC_READ,                                    OPEN_EXISTING},
				{GENERIC_READ | GENERIC_WRITE,                    OPEN_ALWAYS  },
				{GENERIC_READ | GENERIC_WRITE | FILE_APPEND_DATA, OPEN_ALWAYS  },
			};
			// clang-format on

			return table[mode];
		}
	}

	handle open(mc::string_view path, mode mode)
	{
		auto [access, creation] = win32_access_from(mode);
		null_terminate<max_path> path_nul(path);

		handle h = CreateFileA(path_nul.str, access, 0, nullptr, creation,
		                       FILE_READ_ATTRIBUTES, nullptr);

		return h;
	}

	void close(handle h)
	{
		CloseHandle(h);
	}

	uint32_t read(handle h, void* buf, uint32_t size)
	{
		uint32_t size_read {0};
		ReadFile(h, buf, size, reinterpret_cast<DWORD*>(&size_read), nullptr);

		return size_read;
	}

	uint32_t write(handle h, void* buf, uint32_t size)
	{
		uint32_t size_written {0};
		WriteFile(h, buf, size, reinterpret_cast<DWORD*>(&size_written), nullptr);

		return size_written;
	}

	// TODO 64bits support ?
	uint32_t skip(handle h, uint32_t size)
	{
		LARGE_INTEGER dist;
		dist.QuadPart = size;

		LARGE_INTEGER new_dist {};
		SetFilePointerEx(h, dist, &new_dist, FILE_CURRENT);

		return new_dist.QuadPart;
	}

	size_t file_size(mc::string_view path)
	{
		null_terminate<max_path> path_nul(path);

		WIN32_FILE_ATTRIBUTE_DATA info;
		GetFileAttributesExA(path_nul.str, GetFileExInfoStandard, &info);

		return (static_cast<size_t>(info.nFileSizeHigh) << 31) + info.nFileSizeLow;
	}

	size_t file_size(handle h)
	{
		LARGE_INTEGER size {};
		GetFileSizeEx(h, &size);

		return size.QuadPart;
	}

	mc::vector<mc::string> list_files(mc::string_view dir)
	{
		null_terminate<max_path> path_nul(dir, dir.ends_with('/') ? 1 : 2);
		if (!dir.ends_with('/'))
		{
			path_nul.str[dir.size()] = '/';
			path_nul.str[dir.size() + 1] = '*';
		}
		else
			path_nul.str[dir.size()] = '*';
		uint32_t cnt {0};

		WIN32_FIND_DATAA entry_data;

		HANDLE entry = FindFirstFileExA(path_nul.str, FindExInfoBasic, &entry_data,
		                                FindExSearchNameMatch, nullptr, 0);

		if (entry == INVALID_HANDLE_VALUE)
			return {};

		do
		{
			if (!(entry_data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) &&
			    strcmp(entry_data.cFileName, ".") != 0 &&
			    strcmp(entry_data.cFileName, "..") != 0)
			{
				++cnt;
			}
		}
		while (FindNextFileA(entry, &entry_data) != 0);

		mc::vector<mc::string> res(cnt);

		uint32_t i {0};
		entry = FindFirstFileExA(path_nul.str, FindExInfoBasic, &entry_data,
		                         FindExSearchNameMatch, nullptr, 0);
		do
		{
			if (!(entry_data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) &&
			    strcmp(entry_data.cFileName, ".") != 0 &&
			    strcmp(entry_data.cFileName, "..") != 0)
			{
				res[i] = path::join({dir, entry_data.cFileName});
				++i;
			}
		}
		while (FindNextFileA(entry, &entry_data) != 0);

		return res;
	}
}