#include "input_system.hh"
#include <enum.hh>
// #include <imgui.h>
#include <input/keys.hh>
#include <pair.hh>
#include <stdint.h>

namespace pt
{
	void input_system::set_mouse_update(bool state)
	{
		enable_mouse_update_ = state;
	}

	void input_system::set_keyboard_update(bool state)
	{
		enable_keyboard_update_ = state;
	}

	void input_system::clear_transitions()
	{
		for (mc::underlying_type<key> i {0}; i < mc::to_underlying(key::max_enum); ++i)
			key_states_[i * 2 / 8] &= ~(1 << (i * 2 % 8 + 1));

		wheel_ = {0.f, 0.f};
		pos_rel_ = {0, 0};
	}

	void input_system::debug_draw()
	{
		/*if (ImGui::Begin("Inputs"))
		{
		    if (ImGui::TreeNode("Mouse"))
		    {
		        mc::pair<int32_t, int32_t> pos_abs = mouse_pos();
		        ImGui::Text("Absolute position: %i - %i", pos_abs.first, pos_abs.second);
		        mc::pair<int32_t, int32_t> pos_rel = mouse_delta();
		        ImGui::Text("Delta position: %i - %i", pos_rel.first, pos_rel.second);
		        ImGui::TreePop();
		    }
		}
		ImGui::End();*/
	}

	bool input_system::pressed(key k) const
	{
		return (key_states_[mc::to_underlying(k) * 2 / 8] &
		        (1 << (mc::to_underlying(k) * 2 % 8))) != 0;
	}

	bool input_system::released(key k) const
	{
		return (key_states_[mc::to_underlying(k) * 2 / 8] &
		        (1 << (mc::to_underlying(k) * 2 % 8))) == 0;
	}

	bool input_system::just_pressed(key k) const
	{
		return ((key_states_[mc::to_underlying(k) * 2 / 8] &
		         (1 << (mc::to_underlying(k) * 2 % 8))) != 0) &&
		       ((key_states_[mc::to_underlying(k) * 2 / 8] &
		         (1 << ((mc::to_underlying(k) * 2 + 1) % 8))) != 0);
	}

	bool input_system::just_released(key k) const
	{
		return ((key_states_[mc::to_underlying(k) * 2 / 8] &
		         (1 << (mc::to_underlying(k) * 2 % 8))) == 0) &&
		       ((key_states_[mc::to_underlying(k) * 2 / 8] &
		         (1 << ((mc::to_underlying(k) * 2 + 1) % 8))) != 0);
	}

	mc::pair<float, float> input_system::mouse_wheel() const
	{
		return wheel_;
	}

	mc::pair<int32_t, int32_t> input_system::mouse_pos() const
	{
		return pos_abs_;
	}

	mc::pair<int32_t, int32_t> input_system::mouse_delta() const
	{
		return pos_rel_;
	}

	void input_system::set_state(key k, bool pressed)
	{
		bool last_pressed = (key_states_[mc::to_underlying(k) * 2 / 8] &
		                     (1 << (mc::to_underlying(k) * 2 % 8))) != 0;

		if (pressed)
		{
			key_states_[mc::to_underlying(k) * 2 / 8] |=
				(1 << (mc::to_underlying(k) * 2 % 8));

			if (!last_pressed)
				key_states_[mc::to_underlying(k) * 2 / 8] |=
					(1 << (mc::to_underlying(k) * 2 % 8 + 1));
		}
		else
		{
			key_states_[mc::to_underlying(k) * 2 / 8] &=
				~(1 << (mc::to_underlying(k) * 2 % 8));

			if (last_pressed)
				key_states_[mc::to_underlying(k) * 2 / 8] |=
					(1 << (mc::to_underlying(k) * 2 % 8 + 1));
		}
	}
}