#include "window.hh"

#include "../input/input_system.hh"
#include "../log.hh"
#include "display.hh"

#include <cstdint>
#include <string_view.hh>
#include <win32/misc.h>
#include <win32/window.h>
#include <win32/windows_base.h>

extern "C"
{
	HRESULT DwmSetWindowAttribute(HWND hwnd, DWORD dwAttribute, LPCVOID pvAttribute,
	                              DWORD cbAttribute);
}
extern LRESULT ImGui_ImplWin32_WndProcHandler(struct HWND__* hWnd, UINT msg,
                                              WPARAM wParam, LPARAM lParam);

namespace pt
{
	uint16_t window::class_id {0};

	window::window([[maybe_unused]] mc::string_view name, input_system* is)
	{
		is_ = is;

		handle_ =
			CreateWindowExW(0, L"vulkanbox_window", L"main_window", WS_OVERLAPPEDWINDOW,
		                    CW_USEDEFAULT, CW_USEDEFAULT, 1000, 800, nullptr, nullptr,
		                    GetModuleHandleW(nullptr), nullptr);
		if (!handle_)
		{
			log::error("Cannot create window");
			closed_ = true;
		}
		else
		{
			SetWindowLongPtrW(handle_, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));

			ShowWindow(handle_, SW_NORMAL);

			RECT r;
			GetClientRect(handle_, &r);
			size_ = {static_cast<uint32_t>(r.right - r.left),
			         static_cast<uint32_t>(r.bottom - r.top)};

			uint32_t true_value = true;
			DwmSetWindowAttribute(handle_, 20, &true_value, sizeof(true_value));

			display::get().add_window(this);
		}
	}

	window::window([[maybe_unused]] window&& other)
	: handle_ {other.handle_}
	{
		SetWindowLongPtrW(handle_, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
		other.handle_ = nullptr;
	}

	window::~window()
	{
		if (handle_)
		{
			DestroyWindow(handle_);
			display::get().remove_window(this);
		}
	}

	window& window::operator=([[maybe_unused]] window&& other)
	{
		handle_ = other.handle_;
		SetWindowLongPtrW(handle_, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
		other.handle_ = nullptr;
		return *this;
	}

	void window::lock_mouse() const
	{
		RECT rect;
		GetWindowRect(handle_, &rect);

		rect.top = rect.bottom = rect.top + (rect.bottom - rect.top) / 2;
		rect.left = rect.right = rect.left + (rect.right - rect.left) / 2;
		ClipCursor(&rect);
	}

	void window::unlock_mouse() const
	{
		ClipCursor(nullptr);
	}

	void window::show_mouse() const
	{
		ShowCursor(true);
	}

	void window::hide_mouse() const
	{
		ShowCursor(false);
	}

	void window::set_size(mc::pair<uint32_t, uint32_t> size) const
	{
		RECT wnd_rect, clt_rect;
		GetWindowRect(handle_, &wnd_rect);
		GetClientRect(handle_, &clt_rect);
		int32_t border_h =
			(wnd_rect.right - wnd_rect.left) - (clt_rect.right - clt_rect.left);
		int32_t border_v =
			(wnd_rect.bottom - wnd_rect.top) - (clt_rect.bottom - clt_rect.top);

		SetWindowPos(handle_, nullptr, 0, 0, size.first + border_h,
		             size.second + border_v, 2);
	}

	void window::update()
	{
		if (!handle_ || closed_)
			return;

		MSG msg;
		while (PeekMessageW(&msg, handle_, 0U, 0U, PM_REMOVE))
		{
			TranslateMessage(&msg);
			DispatchMessageW(&msg);
		}
	}

	LRESULT window::wnd_proc(HWND hwnd, UINT msg, WPARAM w_param, LPARAM l_param)
	{
		window* win = reinterpret_cast<window*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
		// Should never happen, since the only window class registering this wnd_proc is
		// ours.
		if (!win)
			return DefWindowProcW(hwnd, msg, w_param, l_param);

		if (ImGui_ImplWin32_WndProcHandler((struct HWND__*)hwnd, msg, w_param, l_param))
			return true;

		if (win->is_)
			win->is_->handle_event(msg, w_param, l_param);

		switch (msg)
		{
			case WM_CLOSE:
			case WM_QUIT: DestroyWindow(win->handle_); break;
			case WM_DESTROY:
				win->closed_ = true;
				win->handle_ = nullptr;
				break;

			case WM_SIZE:
				if (w_param == 1 /*SIZE_MINIMIZED*/)
					win->min_ = true;
				else
				{
					win->min_ = false;
					win->size_.first = LOWORD(l_param);
					win->size_.second = HIWORD(l_param);
				}
				return 0;

			default: break;
		}
		return DefWindowProcW(hwnd, msg, w_param, l_param);
	}
}