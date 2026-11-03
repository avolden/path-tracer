#pragma once

#include <stdint.h>

#include <pair.hh>
#include <string_view.hh>

namespace pt
{
	class input_system;
	class display;
}
#if PT_LINUX()
struct libdecor_frame;
struct libdecor_configuration;
#elif PT_MAC()
#ifdef __OBJC__
@class NSView;
@class NSWindow;
@class win_delegate;
class custom_view_bridge;
class win_delegate_bridge;
#else
class NSView;
class NSWindow;
class win_delegate;
class custom_view_bridge;
class win_delegate_bridge;
#endif
#endif

namespace pt
{
	class window
	{
		friend display;
#if PT_MAC()
		friend custom_view_bridge;
		friend win_delegate_bridge;
#endif

	public:
		window(mc::string_view name, input_system* is = nullptr);
		window(window const&) = delete;
		window(window&&);
		~window();

		window& operator=(window const&) = delete;
		window& operator=(window&&);

		bool  closed() const;
		bool  minimized() const;
		void* native_handle() const;

		mc::pair<uint32_t, uint32_t> size() const;
		mc::pair<uint32_t, uint32_t> physical_size() const;
		mc::pair<int32_t, int32_t>   position() const;

		void lock_mouse() const;
		void unlock_mouse() const;

		void show_mouse() const;
		void hide_mouse() const;

		void set_size(mc::pair<uint32_t, uint32_t>) const;

	private:
		void update();
#if PT_WINDOWS()
		static uint16_t class_id;

		static int64_t wnd_proc(void* hwnd, uint32_t msg, uint64_t w_param,
		                        int64_t l_param);
#elif PT_LINUX()
		static void libdecor_configure(libdecor_frame*         frame,
		                               libdecor_configuration* configuration, void* ud);
		static void libdecor_close(libdecor_frame* frame, void* ud);
		static void libdecor_commit(libdecor_frame* frame, void* ud);
		static void libdecor_dismiss_popup(struct libdecor_frame* frame,
		                                   char const* seat_name, void* ud);

		void pointer_motion(int32_t x, int32_t y);
		void pointer_relative_motion(int32_t dx, int32_t dy, int32_t dx_raw,
		                             int32_t dy_raw);
		void pointer_button(uint32_t button, uint32_t state);
		void pointer_axis(uint32_t axis, int32_t state);

		void keyboard_key(uint32_t key, uint32_t state);

		libdecor_frame* frame_;
		uint32_t        state_;

		uint32_t w_ {0};
		uint32_t h_ {0};
#elif PT_MAC()
		NSWindow*     win_ {nullptr};
		NSView*       view_ {nullptr};
		win_delegate* delegate_ {nullptr};
#endif

		void*         handle_;
		input_system* is_;

		mc::pair<uint32_t, uint32_t> size_ {0, 0};
		mc::pair<uint32_t, uint32_t> phys_size_ {0, 0};
		mc::pair<int32_t, int32_t>   pos_ {0, 0};
		bool                         closed_ {false};
		bool                         min_ {false};
	};
}