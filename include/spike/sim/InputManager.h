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
#include <vector>
#include <chrono>

#include <spike/def_aliases.h>
#include <spike/stl_aliases.h>

#include "spike/sim/KeyInput.h"
#include "spike/sim/InputAction.h"
#include "spike/sim/MappingContext.h"

struct GLFWwindow;

namespace sim {
	class GlfwInputBackend;

	/// <summary>
	/// Primary input manager used to handle global input state, holding various 
	/// mapping contexts to allow specific inputs for different scenarios.
	/// </summary>
	class InputManager {
		uset<KeyInput, KeyInputHash> _downButtons;
		umap<KeyInput, f32, KeyInputHash> _axisValues;
        umap<string, MappingContext> _contexts;
        std::vector<string> _activeContexts;

		std::vector<BufferedInputAction> _actionBuffer;
		f64 _bufferRetention = 0.25; // most buffers for varuous gameplay systems are short, e.g. pressed jump before hitting ground

		GlfwInputBackend* _glfwBackend = nullptr;
		bool _pollEventsInUpdate = true;

		/// <summary>
		/// removes timed out events from the buffer
		/// </summary>
		/// <param name="now"></param>
		void PruneBuffer(std::chrono::steady_clock::time_point now) {
			_actionBuffer.erase(
				std::remove_if(_actionBuffer.begin(), _actionBuffer.end(),
					[&](const BufferedInputAction& act) {
						f64 age = std::chrono::duration<f64>(now - act.timeStamp).count();
						return age > _bufferRetention;
					}
				), _actionBuffer.end());
		}

	public:
		InputManager() = default;
		~InputManager();

		void AttachGlfwWindow(GLFWwindow* window);

		void SetPollEventsEnabled(bool enabled) noexcept { _pollEventsInUpdate = enabled; }
		bool IsPollEventsEnabled() const noexcept { return _pollEventsInUpdate; }

		void Update(std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now());

		inline void SetBufferRetention(f64 seconds) noexcept {
			_bufferRetention = std::max(0.0, seconds);
		}

		/// <summary>
		/// returns if an input action of name was triggered within the timespan of maxAge before now
		/// </summary>
		/// <param name="name"></param>
		/// <param name="maxAge"></param>
		/// <param name="now"></param>
		/// <returns></returns>
		bool ConsumeBufferedAction(const string& name, f64 maxAge, std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now()) {
			for (auto it = _activeContexts.rbegin(); it != _activeContexts.rend(); ++it) {
				const string& ctxName = *it;
				for (auto actIt = _actionBuffer.begin(); actIt != _actionBuffer.end(); ++actIt) {
					if (actIt->context == ctxName && actIt->action == name) {
						f64 ageSec = std::chrono::duration<f64>(now - actIt->timeStamp).count();
						if (ageSec <= maxAge) {
							_actionBuffer.erase(actIt);
							return true;
						}
					}
				}
			}
			return false;
		}

		inline void SetButtonRaw(InputDevice device, i32 code, bool isDown) {
			KeyInput src(device, code);
			if (isDown) _downButtons.insert(src);
			else _downButtons.erase(src);
		}

		inline void SetAxisRaw(InputDevice device, i32 code, f32 value) {
			_axisValues[KeyInput(device, code)] = value;
		}

		MappingContext& CreateContext(const string& name) {
			auto [it, _] = _contexts.emplace(name, MappingContext(name));
			if (_activeContexts.empty()) _activeContexts.push_back(name);
			return it->second;
		}

		inline void SetActiveContexts(const std::vector<string>& contextNames) {
			_activeContexts = contextNames;
		}

		inline void PushContext(const string& name) {
			if (std::find(_activeContexts.begin(), _activeContexts.end(), name) == _activeContexts.end())
				_activeContexts.push_back(name);
		}

		inline void PopContext(const string& name) {
			_activeContexts.erase(std::remove(_activeContexts.begin(), _activeContexts.end(), name), _activeContexts.end());
		}

		ActionState GetButton(const string& action) const {
			for (auto it = _activeContexts.rbegin(); it != _activeContexts.rend(); ++it) {
				if (auto ctxIt = _contexts.find(*it); ctxIt != _contexts.end()) {
					return ctxIt->second.GetButtonState(action);
				}
			}
			return {};
		}

		f32 GetAxis1D(const string& action) const {
			for (auto it = _activeContexts.rbegin(); it != _activeContexts.rend(); ++it) {
				if (auto ctxIt = _contexts.find(*it); ctxIt != _contexts.end()) {
					return ctxIt->second.GetAxis1D(action);
				}
			}
			return 0.f;
		}

		Axis2D GetAxis2D(const string& action) const {
			for (auto it = _activeContexts.rbegin(); it != _activeContexts.rend(); ++it) {
				if (auto ctxIt = _contexts.find(*it); ctxIt != _contexts.end()) {
					return ctxIt->second.GetAxis2D(action);
				}
			}
			return {};
		}

		bool WasTriggered(const string& action) const {
			for (auto it = _activeContexts.rbegin(); it != _activeContexts.rend(); ++it) {
				if (auto ctxIt = _contexts.find(*it); ctxIt != _contexts.end()) {
					return ctxIt->second.WasTriggered(action);
				}
			}
			return false;
		}

		bool SaveToFile(string path) const;
		bool LoadFromFile(string path);

		InputManager(InputManager&&) noexcept = default;
		InputManager& operator=(InputManager&&) noexcept = default;
		InputManager(const InputManager&) = delete;
		InputManager& operator=(const InputManager&) = delete;
	};
}

#endif