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
#include <cstdint>
#include <string_view>

namespace sim {
	enum class InputDevice : int32_t {
		keyboard = 0,
		mouse = 1,
		controller = 2
	};

	constexpr inline std::string_view to_string(InputDevice device) noexcept {
		switch (device) {
		case InputDevice::keyboard: return "Keyboard";
		case InputDevice::mouse: return "Mouse";
		case InputDevice::controller: return "Controller";
		default: return "Keyboard";
		}
	}

	inline bool to_device(std::string_view device, InputDevice& out) noexcept {
		if (device == "Keyboard") {
			out = InputDevice::keyboard;
			return true;
		}
		if (device == "Mouse") {
			out = InputDevice::mouse;
			return true;
		}
		if (device == "Controller") {
			out = InputDevice::controller;
			return true;
		}
		return false;
	}

	enum class KeyCode : int32_t {
		unknown = -1,

		space = 32,
		apostrophe = 39,
		comma = 44,
		minus = 45,
		period = 46,
		slash = 47,

		num0 = 48,
		num1 = 49,
		num2 = 50,
		num3 = 51,
		num4 = 52,
		num5 = 53,
		num6 = 54,
		num7 = 55,
		num8 = 56,
		num9 = 57,

		semicolon = 59,
		equals = 61,

		a = 65, b = 66, c = 67, d = 68, e = 69, f = 70,
		g = 71, h = 72, i = 73, j = 74, k = 75, l = 76,
		m = 77, n = 78, o = 79, p = 80, q = 81, r = 82,
		s = 83, t = 84, u = 85, v = 86, w = 87, x = 88,
		y = 89, z = 90,

		leftBracket = 91, // [
		backslash = 92,
		rightBracket = 93, // ]
		graveAccent = 96, // `
		world1 = 161,
		world2 = 162,

		escape = 256,
		enter = 257,
		tab = 258,
		backspace = 259,
		insert = 260,
		del = 261,
		right = 262,
		left = 263,
		down = 264,
		up = 265,
		page_up = 266,
		page_down = 267,
		home = 268,
		end = 269,
		capsLock = 280,
		scrollLock = 281,
		numLock = 282,
		printScreen = 283,
		pause = 284,

		f1 = 290, f2 = 291, f3 = 292, f4 = 293, f5 = 294, f6 = 295,
		f7 = 296, f8 = 297, f9 = 298, f10 = 299, f11 = 300, f12 = 301,
		f13 = 302, f14 = 303, f15 = 304, f16 = 305, f17 = 306, f18 = 307,
		f19 = 308, f20 = 309, f21 = 310, f22 = 311, f23 = 312, f24 = 313,
		f25 = 314,

		kp0 = 320, kp1 = 321, kp2 = 322, kp3 = 323, kp4 = 324,
		kp5 = 325, kp6 = 326, kp7 = 327, kp8 = 328, kp9 = 329,
		kpDecimal = 330,
		kpDivide = 331,
		kpMultiply = 332,
		kpSubtract = 333,
		kpAdd = 334,
		kpEnter = 335,
		kpEqual = 336,

		leftShift = 340,
		leftControl = 341,
		leftAlt = 342,
		leftSuper = 343,
		rightShift = 344,
		rightControl = 345,
		rightAlt = 346,
		rightSuper = 347,
		menu = 348,

		max = menu,
	};

	enum class MouseCode : int32_t {
		base = 1024,
		mouse1 = base + 0,
		mouse2 = base + 1,
		mouse3 = base + 2,
		mouse4 = base + 3,
		mouse5 = base + 4,
		mouse6 = base + 5,
		mouse7 = base + 6,
		mouse8 = base + 7,

		left = mouse1,
		right = mouse2,
		middle = mouse3,
		extra1 = mouse4,
		extra2 = mouse5,

		max = mouse8,
	};

	enum class EngineCode : int32_t {
		base = 2048,

		mouseDeltaX = base + 0,
		mouseDeltaY = base + 1,
		mouseScrollX = base + 2,
		mouseScrollY = base + 3,

		virtualAxis1D_0 = base + 10,
		virtualAxis1D_1 = base + 11,
		virtualAxis2D_0_X = base + 20,
		virtualAxis2D_0_Y = base + 21,
		virtualAxis2D_1_X = base + 22,
		virtualAxis2D_1_Y = base + 23,

		max = virtualAxis2D_1_Y,
	};

	enum class GamepadButtonCode : int32_t {
		a = 0,
		b = 1,
		x = 2,
		y = 3,
		leftBumper = 4,
		rightBumper = 5,
		back = 6,
		start = 7,
		guide = 8,
		leftThumb = 9,
		rightThumb = 10,
		dPadUp = 11,
		dPadRight = 12,
		dPadDown = 13,
		dPadLeft = 14,

		cross = a,
		circle = b,
		square = x,
		triangle = y,
		share = back,
		options = start,
		l1 = leftBumper,
		r1 = rightBumper,
		l3 = leftThumb,
		r3 = rightThumb,

		hatUp = 16,
		hatRight = 17,
		hatDown = 18,
		hatLeft = 19,
		extra0 = 20,
		extra1 = 21,
		extra2 = 22,
		extra3 = 23,

		max = extra3,
	};

	enum class GamepadAxisCode : int32_t {
		leftX = 0,
		leftY = 1,
		rightX = 2,
		rightY = 3,
		leftTrigger = 4,
		rightTrigger = 5,

		l2 = leftTrigger,
		r2 = rightTrigger,

		max = r2,
	};

	enum class Mod : uint32_t {
		shift = 1 << 0,
		control = 1 << 1,
		alt = 1 << 2,
		super = 1 << 3,
		capsLock = 1 << 4,
		numLock = 1 << 5,

		max = numLock,
	};

	constexpr int32_t to_int(KeyCode k) noexcept { return static_cast<int32_t>(k); }
	constexpr int32_t to_int(MouseCode k) noexcept { return static_cast<int32_t>(k); }
	constexpr int32_t to_int(EngineCode k) noexcept { return static_cast<int32_t>(k); }
	constexpr int32_t to_int(GamepadButtonCode k) noexcept { return static_cast<int32_t>(k); }
	constexpr int32_t to_int(GamepadAxisCode k) noexcept { return static_cast<int32_t>(k); }
	constexpr int32_t to_int(Mod k) noexcept { return static_cast<int32_t>(k); }

	/// <summary>
	/// Used to assign an input to a specific player
	/// </summary>
	/// <param name="playerIdx"></param>
	/// <param name="buttonIdx"></param>
	/// <returns></returns>
	constexpr int32_t make_pad_button_code(int32_t playerIdx, int32_t buttonIdx) noexcept {
		return 0x10000 | ((playerIdx & 0x0F) << 8) | (buttonIdx & 0xFF);
	}

	/// <summary>
	/// Used to assign an input to a specific player
	/// </summary>
	/// <param name="playerIndex"></param>
	/// <param name="button"></param>
	/// <returns></returns>
	constexpr int32_t make_pad_button_code(int32_t playerIndex, GamepadButtonCode button) noexcept {
		return make_pad_button_code(playerIndex, to_int(button));
	}

	/// <summary>
	/// Used to assign an input to a specific player
	/// </summary>
	/// <param name="playerIdx"></param>
	/// <param name="axisIdx"></param>
	/// <returns></returns>
	constexpr int32_t make_pad_axis_code(int32_t playerIdx, int32_t axisIdx) noexcept {
		return 0x20000 | ((playerIdx & 0x0F) << 8) | (axisIdx & 0xFF);
	}

	/// <summary>
	/// Used to assign an input to a specific player
	/// </summary>
	/// <param name="playerIdx"></param>
	/// <param name="axis"></param>
	/// <returns></returns>
	constexpr int32_t make_pad_axis_code(int32_t playerIdx, GamepadAxisCode axis) noexcept {
		return make_pad_axis_code(playerIdx, axis);
	}

	/// <summary>
	/// Extracts the associated players idx from a packed code
	/// </summary>
	/// <param name="packedCode"></param>
	/// <returns></returns>
	constexpr int32_t extract_pad_player_index(int32_t packedCode) noexcept {
		return (packedCode >> 8) & 0x0F;
	}

	/// <summary>
	/// Extracts the associated input code from a packed code
	/// </summary>
	/// <param name="packedCode"></param>
	/// <returns></returns>
	constexpr int32_t extract_pad_control_index(int32_t packedCode) noexcept {
		return packedCode & 0xFF;
	}

	constexpr bool is_pad_button_code(int32_t code) noexcept {
		return (code & 0xFF0000) == 0x10000;
	}

	constexpr bool is_pad_axis_code(int32_t code) noexcept {
		return (code & 0xFF0000) == 0x20000;
	}

	struct KeyInput {
		InputDevice device;
		int32_t code;

		KeyInput() noexcept : device(InputDevice::keyboard), code(0) {}
		explicit KeyInput(InputDevice dev, int32_t code) noexcept : device(dev), code(code) {}
		~KeyInput() = default;

		bool operator==(const KeyInput& other) const {
			return device == other.device && code == other.code;
		}
	};

	struct KeyInputHash {
		std::size_t operator()(const KeyInput& b) const noexcept {
			auto h1 = std::hash<int32_t>{}(static_cast<int32_t>(b.device));
			auto h2 = std::hash<int32_t>{}(b.code);
			return h1 ^ (h2 + 0x9e3779b97f4a7c15ULL + (h1 << 6) + (h1 >> 2));
		}
	};
}

#endif