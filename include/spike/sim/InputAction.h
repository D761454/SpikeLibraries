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

#ifndef __SPIKE_SIM_INPUT_ACTION_H
#define __SPIKE_SIM_INPUT_ACTION_H

#include <vector>
#include <chrono>

#include <spike/def_aliases.h>
#include <spike/stl_aliases.h>

#include "spike/sim/KeyInput.h"

namespace sim {
	struct ActionState {
		bool pressed = false;
		bool down = false;
		bool released = false;
	};

	struct ButtonInputAction {
		string name;
		std::vector<KeyInput> keys;
		ActionState state;
	};

	struct Axis1DInputAction {
		string name;
		std::vector<KeyInput> analogKeys;
		std::vector<KeyInput> positiveKeys;
		std::vector<KeyInput> negativeKeys;
		f32 deadZone = 0.15f;
		f32 scale = 1.f;
		f32 value = 0.f;
	};

	struct Axis2D {
		f32 x;
		f32 y;
	};

	struct AnalogStick {
		InputDevice_ device = InputDevice_controller;
		InputCode_ xCode = InputCode_gamepad_axis_left;
		InputCode_ yCode = InputCode_gamepad_axis_down;

		bool operator==(const AnalogStick& other) const {
			return device == other.device && xCode == other.xCode && yCode == other.yCode;
		}
	};

	struct Axis2DInputAction {
		string name;
		std::vector<AnalogStick> analogSticks;
		std::vector<KeyInput> upKeys;
		std::vector<KeyInput> downKeys;
		std::vector<KeyInput> leftKeys;
		std::vector<KeyInput> rightKeys;
		f32 deadZone = 0.2f;
		Axis2D value = { 0.f , 0.f };
	};

	struct HoldAction {
		string name;
		std::vector<KeyInput> keys;
		f64 minHold = 0.5;
		bool oncePerHold = true;
		bool isHolding = false;
		bool thisHold = false;
		bool thisFrame = false;
		std::chrono::steady_clock::time_point start{};
	};

	struct DoubleTapAction {
		string name;
		std::vector<KeyInput> keys;
		f64 maxSpacing = 0.25;
		std::chrono::steady_clock::time_point firstInput{};
		bool downPrevFrame = false;
		bool waiting = false;
		bool thisFrame = false;
	};

	struct ChordAction {
		string name;
		std::vector<KeyInput> holdKeys;
		std::vector<KeyInput> keys;
		bool requirePrimaryThisFrame = true;
		bool prevPrimaryDown = false;
		bool thisFrame = false;

		bool consumePrimaryInputs = true; // prevents other IAs that use this primary sources from firing on this firing
		bool consumeHeldSources = false; // also blocks held sources from others when this fires
	};

	struct BufferedAction {
		string context;
		string action;
		std::chrono::steady_clock::time_point timestamp;
	};
}

#endif