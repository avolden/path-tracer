#pragma once

#include "macros.hh"
#include <win32/misc.h>

#define STACK_WCHAR_TO_CHAR(wbuf, buf)                                                   \
	size_t CONCAT(wlen, __LINE__) = wcslen(wbuf);                                        \
	size_t CONCAT(len, __LINE__) = 0;                                                    \
	CONCAT(len, __LINE__) = WideCharToMultiByte(                                         \
		CP_UTF8, 0, wbuf, CONCAT(wlen, __LINE__), nullptr, 0, nullptr, nullptr);         \
	char* buf =                                                                          \
		reinterpret_cast<char*>(_alloca(sizeof(char) * (CONCAT(len, __LINE__) + 1)));    \
	WideCharToMultiByte(CP_UTF8, 0, wbuf, CONCAT(wlen, __LINE__), buf,                   \
	                    CONCAT(len, __LINE__), nullptr, nullptr);                        \
	buf[CONCAT(len, __LINE__)] = '\0';

#define STACK_CHAR_TO_WCHAR(buf, wbuf)                                                   \
	size_t CONCAT(len, __LINE__) = strlen(buf);                                          \
	size_t CONCAT(wlen, __LINE__) = 0;                                                   \
	CONCAT(wlen, __LINE__) =                                                             \
		MultiByteToWideChar(CP_UTF8, 0, buf, CONCAT(len, __LINE__), nullptr, 0);         \
	wchar_t* wbuf = reinterpret_cast<wchar_t*>(                                          \
		_alloca(sizeof(wchar_t) * (CONCAT(wlen, __LINE__) + 1)));                        \
	MultiByteToWideChar(CP_UTF8, 0, buf, CONCAT(len, __LINE__), wbuf,                    \
	                    CONCAT(wlen, __LINE__));                                         \
	wbuf[CONCAT(wlen, __LINE__)] = L'\0';

#define STACK_STR_VIEW_TO_WCHAR(buf, wbuf)                                               \
	size_t CONCAT(len, __LINE__) = buf.size();                                           \
	size_t CONCAT(wlen, __LINE__) = 0;                                                   \
	CONCAT(wlen, __LINE__) =                                                             \
		MultiByteToWideChar(CP_UTF8, 0, buf.data(), CONCAT(len, __LINE__), nullptr, 0);  \
	wchar_t* wbuf = reinterpret_cast<wchar_t*>(                                          \
		_alloca(sizeof(wchar_t) * (CONCAT(wlen, __LINE__) + 1)));                        \
	MultiByteToWideChar(CP_UTF8, 0, buf.data(), CONCAT(len, __LINE__), wbuf,             \
	                    CONCAT(wlen, __LINE__));                                         \
	wbuf[CONCAT(wlen, __LINE__)] = L'\0';