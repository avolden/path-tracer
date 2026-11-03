#pragma once

#include <stdint.h>

#include <enum.hh>
#include <pair.hh>

#include "keys.hh"

#if PT_MAC()
#ifdef __OBJC__
@class NSEvent;
class custom_view_bridge;
#else
class NSEvent;
class custom_view_bridge;
#endif
#endif

namespace pt
{
	class window;

	class input_system
	{
		friend window;
#if PT_MAC()
		friend custom_view_bridge;
#endif

	public:
		input_system();
		input_system(input_system const&) = delete;
		input_system(input_system&&) = delete;
		~input_system();

		input_system& operator=(input_system const&) = delete;
		input_system& operator=(input_system&&) = delete;

		void set_mouse_update(bool state);
		void set_keyboard_update(bool state);
		void clear_transitions();
		void debug_draw();

		bool pressed(key k) const;
		bool released(key k) const;
		bool just_pressed(key k) const;
		bool just_released(key k) const;

		mc::pair<float, float>     mouse_wheel() const;
		mc::pair<int32_t, int32_t> mouse_pos() const;
		mc::pair<int32_t, int32_t> mouse_delta() const;

	private:
		void set_state(key k, bool pressed);

#if PT_WINDOWS()
		void handle_event(uint32_t msg, uint64_t w_param, uint64_t l_param);
#elif PT_LINUX()
		void pointer_motion(int32_t x, int32_t y);
		void pointer_relative_motion(int32_t dx, int32_t dy, int32_t dx_raw,
		                             int32_t dy_raw);
		void pointer_button(uint32_t button, uint32_t state);
		void pointer_axis(uint32_t axis, int32_t state);

		void keyboard_key(uint32_t key, uint32_t state);
#elif PT_MAC()
		void key_down(NSEvent* event);
		void key_up(NSEvent* event);
		void mouse_down(NSEvent* event);
		void mouse_up(NSEvent* event);
		void mouse_move(NSEvent* event);
		void mouse_scroll(NSEvent* event);
		void flags_changed(NSEvent* event);
#endif
		uint8_t key_states_[(mc::to_underlying(key::max_enum) * 2) / 8 + 1];
		mc::pair<float, float>     wheel_ {0.f, 0.f};
		mc::pair<int32_t, int32_t> pos_abs_ {0, 0};
		mc::pair<int32_t, int32_t> pos_rel_ {0, 0};

		bool enable_mouse_update_ {true};
		bool enable_keyboard_update_ {true};
	};
};