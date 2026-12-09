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
#include <utility>
#include <string>
#include <cstdint>

#include "KeyInput.h"

namespace sim {
	struct ActionState {
		bool pressed = false;
		bool down = false;
		bool released = false;
	};

	struct ButtonInputAction {
		std::string name;
		std::vector<KeyInput> keys;
		ActionState state;

		ButtonInputAction() noexcept : name(), keys(), state() {}
		explicit ButtonInputAction(std::string name, std::vector<KeyInput> keys) noexcept : name(std::move(name)), keys(std::move(keys)) {}
		~ButtonInputAction() = default;
	};

	struct Axis1DInputAction {
		std::string name;
		std::vector<KeyInput> analogKeys;
		std::vector<KeyInput> positiveKeys;
		std::vector<KeyInput> negativeKeys;
		float deadZone;
		float scale;
		float value;

		Axis1DInputAction() noexcept : name(), analogKeys(), positiveKeys(), negativeKeys(), deadZone(0.15f), scale(1.f), value(0.f) {}
		explicit Axis1DInputAction(std::string name, std::vector<KeyInput> aKeys, std::vector<KeyInput> pKeys, std::vector<KeyInput> nKeys, float deadZone = 0.15f, float scale = 1.f) noexcept : 
			name(std::move(name)), analogKeys(std::move(aKeys)), positiveKeys(std::move(pKeys)), negativeKeys(std::move(nKeys)), deadZone(deadZone), scale(scale), value(0.f) {}
		~Axis1DInputAction() = default;
	};

	struct Axis2D {
		float x;
		float y;
	};

	struct AnalogStick {
		InputDevice device = InputDevice::controller;
		int32_t xCode = to_int(GamepadAxisCode::leftX);
		int32_t yCode = to_int(GamepadAxisCode::leftY);

		AnalogStick() noexcept : device(InputDevice::controller), xCode(to_int(GamepadAxisCode::leftX)), yCode(to_int(GamepadAxisCode::leftY)) {}
		AnalogStick(InputDevice dev, int32_t xCode, int32_t yCode) noexcept : device(dev), xCode(xCode), yCode(yCode) {}
		~AnalogStick() = default;

		bool operator==(const AnalogStick& other) const {
			return device == other.device && xCode == other.xCode && yCode == other.yCode;
		}
	};

	struct Axis2DInputAction {
		std::string name;
		std::vector<AnalogStick> analogSticks;
		std::vector<KeyInput> upKeys;
		std::vector<KeyInput> downKeys;
		std::vector<KeyInput> leftKeys;
		std::vector<KeyInput> rightKeys;
		float deadZone;
		Axis2D value;

		Axis2DInputAction() noexcept : name(), analogSticks(), upKeys(), downKeys(), leftKeys(), rightKeys(), deadZone(0.2f), value({ 0.f, 0.f }) {}
		Axis2DInputAction(std::string name, std::vector<AnalogStick> aSticks, std::vector<KeyInput> uKeys, std::vector<KeyInput> dKeys, std::vector<KeyInput> lKeys, std::vector<KeyInput> rKeys, float deadZone = 0.2f) noexcept : 
			name(std::move(name)), analogSticks(std::move(aSticks)), upKeys(std::move(uKeys)), downKeys(std::move(dKeys)), leftKeys(std::move(lKeys)), rightKeys(std::move(rKeys)), deadZone(deadZone), value({ 0.f , 0.f }) {}
		~Axis2DInputAction() = default;
	};

	struct HoldInputAction {
		std::string name;
		std::vector<KeyInput> keys;
		double minHold;
		bool oncePerHold;
		bool isHolding;
		bool thisHold;
		bool thisFrame;
		std::chrono::steady_clock::time_point start;

		HoldInputAction() : name(), keys(), minHold(0.5), oncePerHold(true), isHolding(false), thisHold(false), thisFrame(false), start({}) {}
		HoldInputAction(std::string name, std::vector<KeyInput> keys, double minHold = 0.5, bool oncePerHold = true) : 
			name(std::move(name)), keys(std::move(keys)), minHold(minHold), oncePerHold(oncePerHold), isHolding(false), thisHold(false), thisFrame(false), start({}) {}
		~HoldInputAction() = default;
	};

	struct DoubleTapInputAction {
		std::string name;
		std::vector<KeyInput> keys;
		double maxSpacing;
		std::chrono::steady_clock::time_point firstInput;
		bool downPrevFrame;
		bool waiting;
		bool thisFrame;

		DoubleTapInputAction() : name(), keys(), maxSpacing(0.25), firstInput({}), downPrevFrame(false), waiting(false), thisFrame(false) {}
		DoubleTapInputAction(std::string name, std::vector<KeyInput> keys, double maxSpacing = 0.25) : 
			name(std::move(name)), keys(std::move(keys)), maxSpacing(maxSpacing), firstInput({}), downPrevFrame(false), waiting(false), thisFrame(false) {}
		~DoubleTapInputAction() = default;
	};

	struct ChordInputAction {
		std::string name;
		std::vector<KeyInput> holdKeys;
		std::vector<KeyInput> keys;
		bool requirePrimaryThisFrame;
		bool prevPrimaryDown;
		bool thisFrame;

		bool consumePrimaryInputs; // prevents other IAs that use this primary sources from firing on this firing
		bool consumeHeldInputs; // also blocks held sources from others when this fires

		ChordInputAction() noexcept : name(), holdKeys(), keys(), requirePrimaryThisFrame(true), prevPrimaryDown(false), thisFrame(false), consumePrimaryInputs(true), consumeHeldInputs(false) {}
		ChordInputAction(std::string name, std::vector<KeyInput> holdKeys, std::vector<KeyInput> keys, bool requirePrimaryThisFrame = true, bool consumePrimaryInputs = true, bool consumeHeldInputs = false) noexcept : 
			name(std::move(name)), holdKeys(std::move(holdKeys)), keys(std::move(keys)), requirePrimaryThisFrame(requirePrimaryThisFrame), prevPrimaryDown(false), thisFrame(false), consumePrimaryInputs(consumePrimaryInputs), consumeHeldInputs(consumeHeldInputs) {}
		~ChordInputAction() = default;
	};

	struct BufferedInputAction {
		std::string context;
		std::string action;
		std::chrono::steady_clock::time_point timeStamp;

		BufferedInputAction() : context(), action(), timeStamp({}) {}
		BufferedInputAction(std::string context, std::string action, std::chrono::steady_clock::time_point timeStamp) : context(std::move(context)), action(std::move(action)), timeStamp(timeStamp) {}
		~BufferedInputAction() = default;
	};

	// IAs are made separate vs modifier flags to enable input consuming and optimise iteration over vectors.
	// Users should primarily alter mapping contexts if editing via a UI, adding IAs from a dropdown list meaning users need little knowledge of underlying systems.
	// If doing fully in code, documentation will be supplied on the wiki.

	// I will also add some small parsing / writing to / from text and binary files for storing manager states or mapping contexts
}

#endif