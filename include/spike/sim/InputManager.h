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
#include <string>
#include <cstdint>
#include <unordered_set>
#include <unordered_map>

#include "KeyInput.h"
#include "InputAction.h"
#include "MappingContext.h"

struct GLFWwindow;

namespace sim {
	class GlfwInputBackend;

	/// <summary>
	/// Primary input manager used to handle global input state, holding various 
	/// mapping contexts to allow specific inputs for different scenarios.
	/// </summary>
	class InputManager {
		std::unordered_set<KeyInput, KeyInputHash> _downButtons;
		std::unordered_map<KeyInput, float, KeyInputHash> _axisValues;
        std::unordered_map<std::string, MappingContext> _contexts;
        std::vector<std::string> _activeContexts;

		std::vector<BufferedInputAction> _actionBuffer;
		double _bufferRetention = 0.25; // most buffers for varuous gameplay systems are short, e.g. pressed jump before hitting ground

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
						double age = std::chrono::duration<double>(now - act.timeStamp).count();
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

		inline void SetBufferRetention(double seconds) noexcept {
			_bufferRetention = std::max(0.0, seconds);
		}

		/// <summary>
		/// returns if an input action of name was triggered within the timespan of maxAge before now
		/// </summary>
		/// <param name="name"></param>
		/// <param name="maxAge"></param>
		/// <param name="now"></param>
		/// <returns></returns>
		bool ConsumeBufferedAction(const std::string& name, double maxAge, std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now()) {
			for (auto it = _activeContexts.rbegin(); it != _activeContexts.rend(); ++it) {
				const std::string& ctxName = *it;
				for (auto actIt = _actionBuffer.begin(); actIt != _actionBuffer.end(); ++actIt) {
					if (actIt->context == ctxName && actIt->action == name) {
						double ageSec = std::chrono::duration<double>(now - actIt->timeStamp).count();
						if (ageSec <= maxAge) {
							_actionBuffer.erase(actIt);
							return true;
						}
					}
				}
			}
			return false;
		}

		inline void SetButtonRaw(InputDevice device, int32_t code, bool isDown) {
			KeyInput src(device, code);
			if (isDown) _downButtons.insert(src);
			else _downButtons.erase(src);
		}

		inline void SetAxisRaw(InputDevice device, int32_t code, float value) {
			_axisValues[KeyInput(device, code)] = value;
		}

		MappingContext& CreateContext(const std::string& name) {
			auto [it, _] = _contexts.emplace(name, MappingContext(name));
			if (_activeContexts.empty()) _activeContexts.push_back(name);
			return it->second;
		}

		inline void SetActiveContexts(const std::vector<std::string>& contextNames) {
			_activeContexts = contextNames;
		}

		inline void PushContext(const std::string& name) {
			if (std::find(_activeContexts.begin(), _activeContexts.end(), name) == _activeContexts.end())
				_activeContexts.push_back(name);
		}

		inline void PopContext(const std::string& name) {
			_activeContexts.erase(std::remove(_activeContexts.begin(), _activeContexts.end(), name), _activeContexts.end());
		}

		ActionState GetButton(const std::string& action) const {
			for (auto it = _activeContexts.rbegin(); it != _activeContexts.rend(); ++it) {
				if (auto ctxIt = _contexts.find(*it); ctxIt != _contexts.end()) {
					return ctxIt->second.GetButtonState(action);
				}
			}
			return {};
		}

		float GetAxis1D(const std::string& action) const {
			for (auto it = _activeContexts.rbegin(); it != _activeContexts.rend(); ++it) {
				if (auto ctxIt = _contexts.find(*it); ctxIt != _contexts.end()) {
					return ctxIt->second.GetAxis1D(action);
				}
			}
			return 0.f;
		}

		Axis2D GetAxis2D(const std::string& action) const {
			for (auto it = _activeContexts.rbegin(); it != _activeContexts.rend(); ++it) {
				if (auto ctxIt = _contexts.find(*it); ctxIt != _contexts.end()) {
					return ctxIt->second.GetAxis2D(action);
				}
			}
			return {};
		}

		bool WasTriggered(const std::string& action) const {
			for (auto it = _activeContexts.rbegin(); it != _activeContexts.rend(); ++it) {
				if (auto ctxIt = _contexts.find(*it); ctxIt != _contexts.end()) {
					return ctxIt->second.WasTriggered(action);
				}
			}
			return false;
		}

		bool SaveToFile(std::string path) const;
		bool LoadFromFile(std::string path);

		InputManager(InputManager&&) noexcept = default;
		InputManager& operator=(InputManager&&) noexcept = default;
		InputManager(const InputManager&) = delete;
		InputManager& operator=(const InputManager&) = delete;
	};
}

#endif