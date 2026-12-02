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

#ifndef __SPIKE_SIM_MAPPING_CONTEXT_H
#define __SPIKE_SIM_MAPPING_CONTEXT_H

#include <algorithm>
#include <utility>
#include <cmath>

#include <spike/def_aliases.h>
#include <spike/stl_aliases.h>

#include "spike/sim/KeyInput.h"
#include "spike/sim/InputAction.h"

namespace sim {
	/// <summary>
	/// This class acts as a unique context for inputs, whereby it contains a list of different 
	/// button, axis1D and axis2D input actions that may be queried for input.
	/// </summary>
	class MappingContext {
		string _name;
		umap<string, ButtonInputAction> _buttons;
		umap<string, Axis1DInputAction> _axes1D;
		umap<string, Axis2DInputAction> _axes2D;

		inline f32 ApplyDeadzone1D(f32 raw, f32 deadZone) {
			deadZone = std::clamp(deadZone, 0.f, 0.99f);
			const f32 mag = std::fabs(raw);
			if (mag <= deadZone) return 0.f;
			const f32 sign = (raw >= 0.f) ? 1.f : -1.f;
			const f32 scaled = (mag - deadZone) / (1.f - deadZone);
			return sign * std::clamp(scaled, 0.f, 1.f);
		}

		inline Axis2D ApplyDeadzone2D(Axis2D raw, f32 deadZone) {
			deadZone = std::clamp(deadZone, 0.0f, 0.99f);
			const f32 len = std::sqrtf((raw.x * raw.x) + (raw.y * raw.y));
			if (len <= deadZone || len == 0.f) return { 0.f, 0.f };
			const f32 clamped = std::min(len, 1.f);
			const f32 scaled = (clamped - deadZone) / (1.f - deadZone);
			const f32 scale = scaled / len;
			return { raw.x * scale, raw.y * scale };
		}

	public:
		explicit MappingContext(string name) : _name(std::move(name)) {}

		const string& GetName() const noexcept { return _name; }

		void AddAction(const ButtonInputAction& ia) {
			_buttons[ia.name] = ia;
		}

		void AddAction(const Axis1DInputAction& ia) {
			_axes1D[ia.name] = ia;
		}

		void AddAction(const Axis2DInputAction& ia) {
			_axes2D[ia.name] = ia;
		}

		ActionState GetButtonState(const string& name) const {
			auto it = _buttons.find(name);
			return (it != _buttons.end()) ? it->second.state : ActionState{};
		}

		float GetAxis1D(const string& name) const {
			auto it = _axes1D.find(name);
			return (it != _axes1D.end()) ? it->second.value : 0.0f;
		}

		Axis2D GetAxis2D(const string& name) const {
			auto it = _axes2D.find(name);
			return (it != _axes2D.end()) ? it->second.value : Axis2D(0.f, 0.f);
		}

		/// <summary>
		/// Updates all mapped input actions states / values based on the current frames input state.
		/// This should be called within an applications main loop to ensure polling each frame.
		/// </summary>
		/// <param name="downButtons">currently pressed buttons during this frame</param>
		/// <param name="axisValues">current axis values during this frame</param>
		void UpdateContext(const uset<KeyInput, KeyInputHash>& downButtons, const umap<KeyInput, f32, KeyInputHash>& axisValues) {
			auto isDown = [&](const KeyInput& src) {
				return downButtons.find(src) != downButtons.end();
				};

			auto getAxis = [&](InputDevice_ dev, InputCode_ code) {
				auto it = axisValues.find({dev, code});
				return (it != axisValues.end()) ? it->second : 0.f;
				};

			for (auto& [name, act] : _buttons) {
				bool activeNow = false;
				for (const auto& binding : act.keys) {
					if (isDown(binding)) {
						activeNow = true;
						break;
					}
				}

				bool wasDown = act.state.down;
				act.state.down = activeNow;
				act.state.pressed = (!wasDown && activeNow);
				act.state.released = (wasDown && !activeNow);
			}

			for (auto& [name, act] : _axes1D) {
				f32 combinedValue = 0.f;
				for (const auto& binding : act.analogKeys) {
					f32 value = ApplyDeadzone1D(getAxis(binding.device, binding.code), act.deadZone);
					if (std::fabs(value) > std::fabs(combinedValue))
						combinedValue = value;
				}
				f32 dig = 0.f;
				for (const auto& binding : act.negativeKeys) if (isDown(binding)) dig -= 1.f;
				for (const auto& binding : act.positiveKeys) if (isDown(binding)) dig += 1.f;
				dig = std::clamp(dig, -1.f, 1.f);

				if (std::fabs(dig) > std::fabs(combinedValue)) combinedValue = dig;
				act.value = combinedValue * act.scale;
			}

			for (auto& [name, act] : _axes2D) {
				Axis2D bestAxis(0.f, 0.f);
				f32 bestMag = 0.f;
				for (const auto& binding : act.analogSticks) {
					Axis2D raw(getAxis(binding.device, binding.xCode), getAxis(binding.device, binding.yCode));
					Axis2D filtered = ApplyDeadzone2D(raw, act.deadZone);
					f32 mag = std::sqrtf((filtered.x * filtered.x) + (filtered.y * filtered.y));

					if (mag > bestMag) {
						bestMag = mag;
						bestAxis = filtered;
					}
				}

				Axis2D dig(0.f, 0.f);
				for (const auto& binding : act.upKeys) if (isDown(binding)) dig.y += 1.f;
				for (const auto& binding : act.downKeys) if (isDown(binding)) dig.y -= 1.f;
				for (const auto& binding : act.leftKeys) if (isDown(binding)) dig.x -= 1.f;
				for (const auto& binding : act.rightKeys) if (isDown(binding)) dig.x += 1.f;

				f32 digLen = std::sqrtf((dig.x * dig.x) + (dig.y * dig.y));
				if (digLen > 1.f) {
					dig.x /= digLen;
					dig.y /= digLen;
				}

				act.value = (digLen > bestMag) ? dig : bestAxis;
			}
		}
	};
}

#endif