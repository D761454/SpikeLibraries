/*
----------------------------------------------------------------------

BSD 3-Clause License

Copyright (c) 2026, Cayden Andrews

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright notice, this
   list of conditions and the following disclaimer.

2. Redistributions in binary form must reproduce the above copyright notice,
   this list of conditions and the following disclaimer in the documentation
   and/or other materials provided with the distribution.

3. Neither the name of the copyright holder nor the names of its
   contributors may be used to endorse or promote products derived from
   this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

----------------------------------------------------------------------
*/

#ifndef __SPIKE_SIM_KEY_INPUT_H
#define __SPIKE_SIM_KEY_INPUT_H

#include <type_traits>

#include <spike/def_aliases.h>
#include <spike/stl_aliases.h>

namespace sim {
	enum InputDevice_ : i32 {
		InputDevice_keyboard = 0,
		InputDevice_mouse = 1,
		InputDevice_controller = 2
	};

	inline string_view to_string(InputDevice_ device) noexcept {
		switch (device) {
		case InputDevice_keyboard: return "Keyboard";
		case InputDevice_mouse: return "Mouse";
		case InputDevice_controller: return "Controller";
		default: return "Keyboard";
		}
	}

	enum InputCode_ : i32 {
		InputCode_unknown = -1,

		InputCode_mouse1 = 0,
		InputCode_mouse2 = 1,
		InputCode_mouse3 = 2,
		InputCode_mouse4 = 3,
		InputCode_mouse5 = 4,
		InputCode_mouse6 = 5,
		InputCode_mouse7 = 6,
		InputCode_mouse8 = 7,

		InputCode_mouse_delta_x = 100,
		InputCode_mouse_delta_y = 101,
		InputCode_mouse_scroll_x = 102,
		InputCode_mouse_scroll_y = 103,

		InputCode_mouse_left = InputCode_mouse1,
		InputCode_mouse_right = InputCode_mouse2,
		InputCode_mouse_middle = InputCode_mouse3,

		InputCode_hat_centered = 0,
		InputCode_hat_up = 1,
		InputCode_hat_right = 2,
		InputCode_hat_down = 3,
		InputCode_hat_left = 4,

		InputCode_joystick1 = 0,
		InputCode_joystick2 = 1,
		InputCode_joystick3 = 2,
		InputCode_joystick4 = 3,
		InputCode_joystick5 = 4,
		InputCode_joystick6 = 5,
		InputCode_joystick7 = 6,
		InputCode_joystick8 = 7,
		InputCode_joystick9 = 8,
		InputCode_joystick10 = 9,
		InputCode_joystick11 = 10,
		InputCode_joystick12 = 11,
		InputCode_joystick13 = 12,
		InputCode_joystick14 = 13,
		InputCode_joystick15 = 14,
		InputCode_joystick16 = 15,

		InputCode_gamepad_a = 0,
		InputCode_gamepad_b = 1,
		InputCode_gamepad_x = 2,
		InputCode_gamepad_y = 3,
		InputCode_gamepad_cross = InputCode_gamepad_a,
		InputCode_gamepad_circle = InputCode_gamepad_b,
		InputCode_gamepad_square = InputCode_gamepad_x,
		InputCode_gamepad_triangle = InputCode_gamepad_y,

		InputCode_gamepad_left_bumper = 4,
		InputCode_gamepad_right_bumper = 5,
		InputCode_gamepad_back = 6,
		InputCode_gamepad_start = 7,
		InputCode_gamepad_guide = 8,
		InputCode_gamepad_left_thumb = 9,
		InputCode_gamepad_right_thumb = 10,
		InputCode_gamepad_dpad_up = 11,
		InputCode_gamepad_dpad_right = 12,
		InputCode_gamepad_dpad_down = 13,
		InputCode_gamepad_dpad_left = 14,

		InputCode_gamepad_axis_left = 0,
		InputCode_gamepad_axis_down = 1,
		InputCode_gamepad_axis_right = 2,
		InputCode_gamepad_axis_up = 3,
		InputCode_gamepad_left_trigger = 4,
		InputCode_gamepad_right_trigger = 5,

		InputCode_space = 32,
		InputCode_apostrophe = 39,
		InputCode_comma = 44,
		InputCode_minus = 45,
		InputCode_period = 46,
		InputCode_slash = 47,
		InputCode_0 = 48,
		InputCode_1 = 49,
		InputCode_2 = 50,
		InputCode_3 = 51,
		InputCode_4 = 52,
		InputCode_5 = 53,
		InputCode_6 = 54,
		InputCode_7 = 55,
		InputCode_8 = 56,
		InputCode_9 = 57,
		InputCode_semicolon = 59,
		InputCode_equals = 61,
		InputCode_a = 65,
		InputCode_b = 66,
		InputCode_c = 67,
		InputCode_d = 68,
		InputCode_e = 69,
		InputCode_f = 70,
		InputCode_g = 71,
		InputCode_h = 72,
		InputCode_i = 73,
		InputCode_j = 74,
		InputCode_k = 75,
		InputCode_l = 76,
		InputCode_m = 77,
		InputCode_n = 78,
		InputCode_o = 79,
		InputCode_p = 80,
		InputCode_q = 81,
		InputCode_r = 82,
		InputCode_s = 83,
		InputCode_t = 84,
		InputCode_u = 85,
		InputCode_v = 86,
		InputCode_w = 87,
		InputCode_x = 88,
		InputCode_y = 89,
		InputCode_z = 90,
		InputCode_left_bracket = 91, // [
		InputCode_backslash = 92,
		InputCode_right_bracket = 93, // ]
		InputCode_grave_accent = 96, // `
		InputCode_escape = 256,
		InputCode_enter = 257,
		InputCode_tab = 258,
		InputCode_backspace = 259,
		InputCode_insert = 260,
		InputCode_delete = 261,
		InputCode_right = 262,
		InputCode_left = 263,
		InputCode_down = 264,
		InputCode_up = 265,
		InputCode_page_up = 266,
		InputCode_page_down = 267,
		InputCode_home = 268,
		InputCode_end = 269,
		InputCode_caps_lock = 280,
		InputCode_scroll_lock = 281,
		InputCode_num_lock = 282,
		InputCode_print_screen = 283,
		InputCode_pause = 284,
		InputCode_f1 = 290,
		InputCode_f2 = 291,
		InputCode_f3 = 292,
		InputCode_f4 = 293,
		InputCode_f5 = 294,
		InputCode_f6 = 295,
		InputCode_f7 = 296,
		InputCode_f8 = 297,
		InputCode_f9 = 298,
		InputCode_f10 = 299,
		InputCode_f11 = 300,
		InputCode_f12 = 301,
		InputCode_f13 = 302,
		InputCode_f14 = 303,
		InputCode_f15 = 304,
		InputCode_f16 = 305,
		InputCode_f17 = 306,
		InputCode_f18 = 307,
		InputCode_f19 = 308,
		InputCode_f20 = 309,
		InputCode_f21 = 310,
		InputCode_f22 = 311,
		InputCode_f23 = 312,
		InputCode_f24 = 313,
		InputCode_f25 = 314,
		InputCode_kp_0 = 320,
		InputCode_kp_1 = 321,
		InputCode_kp_2 = 322,
		InputCode_kp_3 = 323,
		InputCode_kp_4 = 324,
		InputCode_kp_5 = 325,
		InputCode_kp_6 = 326,
		InputCode_kp_7 = 327,
		InputCode_kp_8 = 328,
		InputCode_kp_9 = 329,
		InputCode_kp_decimal = 330,
		InputCode_kp_divide = 331,
		InputCode_kp_multiply = 332,
		InputCode_kp_subtract = 333,
		InputCode_kp_add = 334,
		InputCode_kp_enter = 335,
		InputCode_kp_equal = 336,
		InputCode_left_shift = 340,
		InputCode_left_control = 341,
		InputCode_left_alt = 342,
		InputCode_left_super = 343,
		InputCode_right_shift = 344,
		InputCode_right_control = 345,
		InputCode_right_alt = 346,
		InputCode_right_super = 347,
		InputCode_manu = 348,
	};

	enum Mod_ : u32 {
		Mod_shift = 1 << 0,
		Mod_control = 1 << 1,
		Mod_alt = 1 << 2,
		Mod_super = 1 << 3,
		Mod_caps_lock = 1 << 4,
		Mod_num_lock = 1 << 5,
	};

	struct KeyInput {
		InputDevice_ device;
		i32 code;

		bool operator==(const KeyInput& other) const noexcept {
			return device == other.device && code == other.code;
		}
	};

	struct KeyInputHash {
		std::size_t operator()(const KeyInput& b) const noexcept {
			auto h1 = std::hash<i32>{}(static_cast<i32>(b.device));
			auto h2 = std::hash<i32>{}(b.code);
			return h1 ^ (h2 + 0x9e3779b97f4a7c15ULL + (h1 << 6) + (h1 >> 2));
		}
	};
}

#endif