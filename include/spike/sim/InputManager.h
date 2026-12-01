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

#ifndef __SPIKE_SIM_INPUT_MANAGER_H
#define __SPIKE_SIM_INPUT_MANAGER_H

#include <algorithm>
#include <memory>
#include <string>
#include <cmath>
#include <utility>

#include <spike/def_aliases.h>
#include <spike/stl_aliases.h>

#include "spike/sim/KeyInput.h"
#include "spike/sim/InputAction.h"

namespace sim {
    inline f32 apply_deadzone1D(f32 raw, f32 deadZone) {
        deadZone = std::clamp(deadZone, 0.f, 0.99f);
        const f32 mag = std::fabs(raw);
        if (mag <= deadZone) return 0.f;
        const f32 sign = (raw >= 0.f) ? 1.f : -1.f;
        const f32 scaled = (mag - deadZone) / (1.f - deadZone);
        return sign * std::clamp(scaled, 0.f, 1.f);
    }

    inline std::pair<f32, f32> apply_radial_deadzone2D(std::pair<f32, f32> raw, f32 deadZone) {
        deadZone = std::clamp(deadZone, 0.0f, 0.99f);
        const f32 len = std::hypot(raw.first, raw.second); // valid usage here as less frequent
        if (len <= deadZone || len == 0.f) return { 0.f, 0.f };
        const f32 clamped = std::min(len, 1.f);
        const f32 scaled = (clamped - deadZone) / (1.f - deadZone);
        const f32 scale = scaled / len;
        return { raw.first * scale, raw.second * scale };
    }

	class InputManager {
		uset<KeyInput, KeyInputHash> _rawInputs;
		umap<string, InputAction> _mappings;

	public:
        void Update() {
            for (auto& [name, record] : _mappings) {
                if (!record.enabled) {
                    record.state.down = false;
                    record.state.pressed = false;
                    record.state.released = false;
                    continue;
                }

                bool activeNow = false;
                for (const auto& binding : record.keys) {
                    if (_rawInputs.find(binding) != _rawInputs.end()) {
                        activeNow = true;
                        break;
                    }
                }

                bool wasDown = record.state.down;
                record.state.down = activeNow;
                record.state.pressed = (!wasDown && activeNow);
                record.state.released = (wasDown && !activeNow);
            }
        }

        void SetRawInputState(InputDevice_ device, i32 code, bool isDown) {
            KeyInput binding{ device, code };
            if (isDown) {
                _rawInputs.insert(binding);
            }
            else {
                _rawInputs.erase(binding);
            }
        }

        void CreateAction(const string& actionName) {
            if (_mappings.find(actionName) == _mappings.end()) {
                _mappings[actionName] = InputAction{};
            }
        }

        void BindAction(const string& actionName, InputDevice_ device, i32 code) {
            CreateAction(actionName);
            auto& bindings = _mappings[actionName].keys;
            KeyInput binding{ device, code };
            if (std::find(bindings.begin(), bindings.end(), binding) == bindings.end()) {
                bindings.push_back(binding);
            }
        }

        void UnbindAction(const std::string& actionName, InputDevice_ device, i32 code) {
            auto it = _mappings.find(actionName);
            if (it == _mappings.end()) return;
            auto& bindings = it->second.keys;
            bindings.erase(std::remove(bindings.begin(), bindings.end(), KeyInput{ device, code }), bindings.end());
        }

        bool IsPressed(const string& actionName) const {
            auto it = _mappings.find(actionName);
            return (it != _mappings.end()) ? it->second.state.pressed : false;
        }

        bool IsHeld(const string& actionName) const {
            auto it = _mappings.find(actionName);
            return (it != _mappings.end()) ? it->second.state.down : false;
        }

        bool IsReleased(const string& actionName) const {
            auto it = _mappings.find(actionName);
            return (it != _mappings.end()) ? it->second.state.released : false;
        }

		ActionState GetState(const string& actionName) const {
			auto it = _mappings.find(actionName);
			return (it != _mappings.end()) ? it->second.state : ActionState{};
		}
	};
}

#endif