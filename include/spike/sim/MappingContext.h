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

#include <utility>
#include <functional>
#include <algorithm>
#include <memory>
#include <vector>
#include <chrono>

#include <spike/def_aliases.h>
#include <spike/stl_aliases.h>

#include "spike/sim/KeyInput.h"
#include "spike/sim/InputAction.h"

namespace YAML {
	class Node;
}

namespace sim {
	/// <summary>
	/// This class acts as a unique context for inputs, whereby it contains a list of different 
	/// button, axis1D and axis2D input actions that may be queried for input.
	/// </summary>
	class MappingContext {
		friend class InputManager;

		using ButtonCallback = std::function<void(const string& actionName)>;
		using Axis2DCallback = std::function<void(const string& actionName, Axis2D value)>;
		using TriggerCallback = std::function<void(const string& actionName)>;

		string _name;
		umap<string, ButtonInputAction> _buttons;
		umap<string, Axis1DInputAction> _axes1D;
		umap<string, Axis2DInputAction> _axes2D;
		umap<string, HoldInputAction> _holds;
		umap<string, DoubleTapInputAction> _doubleTaps;
		umap<string, ChordInputAction> _chords;

		struct ButtonListener {
			i32 id;
			ButtonCallback callback;
		};

		struct Axis2DListener {
			i32 id;
			Axis2DCallback callback;
		};

		struct TriggerListener { 
			i32 id; 
			TriggerCallback callback;
		};

		umap<string, std::vector<ButtonListener>> _pressedListeners;
		umap<string, std::vector<ButtonListener>> _releasedListeners;
		umap<string, std::vector<Axis2DListener>> _axis2DListeners;
		umap<string, std::vector<TriggerListener>> _triggerListeners;
		i32 _nextListenerId = 1;

		inline f32 ApplyDeadzone1D(f32 raw, f32 deadZone) const;

		inline Axis2D ApplyDeadzone2D(Axis2D raw, f32 deadZone) const;

		inline void EmitButton(const umap<string, std::vector<ButtonListener>>& map, const string& name) const {
			if (auto it = map.find(name); it != map.end()) {
				for (const auto& l : it->second) l.callback(name);
			}
		}

		inline void EmitAxis2D(const string& name, const Axis2D& value) const {
			if (auto it = _axis2DListeners.find(name); it != _axis2DListeners.end()) {
				for (const auto& l : it->second) l.callback(name, value);
			}
		}

		inline void EmitTrigger(const string& name) const {
			if (auto it = _triggerListeners.find(name); it != _triggerListeners.end()) {
				for (const auto& l : it->second) l.callback(name);
			}
		}

		void WriteToNode(YAML::Node* node) const;
		bool ReadFromNode(YAML::Node* node);

	public:
		MappingContext() noexcept : _name() {}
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

		void AddAction(const HoldInputAction& ia) {
			_holds[ia.name] = ia;
		}

		void AddAction(const DoubleTapInputAction& ia) {
			_doubleTaps[ia.name] = ia;
		}

		void AddAction(const ChordInputAction& ia) {
			_chords[ia.name] = ia;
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

		bool WasTriggered(const string& name) const {
			if (auto it = _holds.find(name); it != _holds.end()) return it->second.thisFrame;
			if (auto it = _doubleTaps.find(name); it != _doubleTaps.end()) return it->second.thisFrame;
			if (auto it = _chords.find(name); it != _chords.end()) return it->second.thisFrame;
			return false;
		}

		ButtonInputAction* GetButtonIA(const string& name) {
			auto it = _buttons.find(name);
			return it == _buttons.end() ? nullptr : &it->second;
		}

		Axis1DInputAction* GetAxis1DIA(const string& name) {
			auto it = _axes1D.find(name);
			return it == _axes1D.end() ? nullptr : &it->second;
		}

		Axis2DInputAction* GetAxes2DIA(const string& name) {
			auto it = _axes2D.find(name);
			return it == _axes2D.end() ? nullptr : &it->second;
		}

		HoldInputAction* GetHoldIA(const string& name) {
			auto it = _holds.find(name);
			return it == _holds.end() ? nullptr : &it->second;
		}

		DoubleTapInputAction* GetDoubleTapIA(const string& name) {
			auto it = _doubleTaps.find(name);
			return it == _doubleTaps.end() ? nullptr : &it->second;
		}

		ChordInputAction* GetChordIA(const string& name) {
			auto it = _chords.find(name);
			return it == _chords.end() ? nullptr : &it->second;
		}

		void UnbindButtonSource(const string& name, KeyInput src) {
			auto it = _buttons.find(name);
			if (it == _buttons.end()) return;
			auto& srcs = it->second.keys;
			srcs.erase(std::remove(srcs.begin(), srcs.end(), src), srcs.end());
		}

		void UnbindAxis1DSource(const string& name, KeyInput src) {
			auto it = _axes1D.find(name);
			if (it == _axes1D.end()) return;
			auto& srcs = it->second.analogKeys;
			srcs.erase(std::remove(srcs.begin(), srcs.end(), src), srcs.end());
			auto& srcs2 = it->second.positiveKeys;
			srcs2.erase(std::remove(srcs2.begin(), srcs2.end(), src), srcs2.end());
			auto& srcs3 = it->second.negativeKeys;
			srcs3.erase(std::remove(srcs3.begin(), srcs3.end(), src), srcs3.end());
		}

		void UnbindAxis2DSource(const string& name, AnalogStick src) {
			auto it = _axes2D.find(name);
			if (it == _axes2D.end()) return;
			auto& srcs = it->second.analogSticks;
			srcs.erase(std::remove(srcs.begin(), srcs.end(), src), srcs.end());
		}

		void UnbindAxis2DSource(const string& name, KeyInput src) {
			auto it = _axes2D.find(name);
			if (it == _axes2D.end()) return;
			auto& srcs2 = it->second.upKeys;
			srcs2.erase(std::remove(srcs2.begin(), srcs2.end(), src), srcs2.end());
			auto& srcs3 = it->second.downKeys;
			srcs3.erase(std::remove(srcs3.begin(), srcs3.end(), src), srcs3.end());
			auto& srcs4 = it->second.leftKeys;
			srcs4.erase(std::remove(srcs4.begin(), srcs4.end(), src), srcs4.end());
			auto& srcs5 = it->second.rightKeys;
			srcs5.erase(std::remove(srcs5.begin(), srcs5.end(), src), srcs5.end());
		}

		void UnbindHoldSource(const string& name, KeyInput src) {
			auto it = _holds.find(name);
			if (it == _holds.end()) return;
			auto& srcs = it->second.keys;
			srcs.erase(std::remove(srcs.begin(), srcs.end(), src), srcs.end());
		}

		void UnbindDoubleTapSource(const string& name, KeyInput src) {
			auto it = _doubleTaps.find(name);
			if (it == _doubleTaps.end()) return;
			auto& srcs = it->second.keys;
			srcs.erase(std::remove(srcs.begin(), srcs.end(), src), srcs.end());
		}

		void UnbindChordSource(const string& name, KeyInput src) {
			auto it = _chords.find(name);
			if (it == _chords.end()) return;
			auto& pri = it->second.keys;
			pri.erase(std::remove(pri.begin(), pri.end(), src), pri.end());
			auto& req = it->second.holdKeys;
			req.erase(std::remove(req.begin(), req.end(), src), req.end());
		}

		i32 OnPressed(const string& name, ButtonCallback callback) {
			i32 id = _nextListenerId++;
			_pressedListeners[name].push_back({id, std::move(callback)});
			return id;
		}

		i32 OnReleased(const string& name, ButtonCallback callback) {
			i32 id = _nextListenerId++;
			_releasedListeners[name].push_back({ id, std::move(callback) });
			return id;
		}

		i32 OnAxis2DChanged(const string& name, Axis2DCallback callback) {
			i32 id = _nextListenerId++;
			_axis2DListeners[name].push_back({ id, std::move(callback) });
			return id;
		}

		i32 OnTriggered(const string& name, TriggerCallback callback) {
			i32 id = _nextListenerId++;
			_triggerListeners[name].push_back({ id, std::move(callback) });
			return id;
		}

		/// <summary>
		/// Used to remove a function callback when the entity who registered a callback is destroyed
		/// </summary>
		/// <param name="id"></param>
		void RemoveListener(i32 id) {
			auto eraseFromBtnMap = [&](auto& map) {
				for (auto& [_, list] : map) {
					list.erase(std::remove_if(list.begin(), list.end(),
						[&](const auto& item) { return item.id == id; }),
						list.end());
				}
			};

			eraseFromBtnMap(_pressedListeners);
			eraseFromBtnMap(_releasedListeners);
			eraseFromBtnMap(_axis2DListeners);
		}

		/// <summary>
		/// Updates all mapped input actions states / values based on the current frames input state.
		/// This should be called within an applications main loop to ensure polling each frame.
		/// </summary>
		/// <param name="downButtons">currently pressed buttons during this frame</param>
		/// <param name="axisValues">current axis values during this frame</param>
		void UpdateContext(const uset<KeyInput, KeyInputHash>& downButtons, const umap<KeyInput, f32, KeyInputHash>& axisValues, 
			std::chrono::steady_clock::time_point now, std::vector<BufferedInputAction>& outBuffer);
	};
}

#endif