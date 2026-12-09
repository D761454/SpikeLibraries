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

#include "spike/sim/MappingContext.h"

#include <algorithm>
#include <utility>
#include <cmath>
#include <chrono>
#include <vector>

#include <yaml-cpp/emitter.h>
#include <yaml-cpp/node/node.h>
#include <yaml-cpp/node/parse.h>
#include <yaml-cpp/node/type.h>

#include "spike/warning.h"

DISABLE_WARNING_PUSH
DISABLE_WARNING_YAML_H
#include <yaml-cpp/yaml.h>
DISABLE_WARNING_POP

#include <spike/def_aliases.h>
#include <spike/stl_aliases.h>

#include "spike/sim/KeyInput.h"
#include "spike/sim/InputAction.h"

namespace YAML {
	template<>
	struct convert<sim::KeyInput> {
		static Node encode(const sim::KeyInput& input) {
			Node node;
			node.push_back(static_cast<i32>(input.device));
			node.push_back(input.code);
			return node;
		}

		static bool decode(const Node& node, sim::KeyInput& input) {
			if (!node.IsSequence() || node.size() != 2)
				return false;

			input.device = static_cast<sim::InputDevice>(node[0].as<i32>());
			input.code = node[1].as<i32>();
			return true;
		}
	};

	template<>
	struct convert<sim::ButtonInputAction> {
		static Node encode(const sim::ButtonInputAction& ia) {
			Node node;
			node["name"] = ia.name;

			for (auto& it : ia.keys) {
				node["keys"].push_back(it);
			}

			return node;
		}

		static bool decode(const Node& node, sim::ButtonInputAction& ia) {
			if (!node.IsMap() || node.size() < 1)
				return false;

			ia.name = node["name"].as<string>();

			if (node["keys"]) {
				if (!node["keys"].IsSequence()) return false;

				ia.keys.reserve(node["keys"].size());
				for (usize i = 0; i < node["keys"].size(); ++i) {
					ia.keys.push_back(node["keys"][i].as<sim::KeyInput>());
				}
			}

			return true;
		}
	};

	template<>
	struct convert<sim::Axis1DInputAction> {
		static Node encode(const sim::Axis1DInputAction& ia) {
			Node node;
			node["name"] = ia.name;

			for (auto& it : ia.analogKeys) {
				node["analogKeys"].push_back(it);
			}
			for (auto& it : ia.positiveKeys) {
				node["positiveKeys"].push_back(it);
			}
			for (auto& it : ia.negativeKeys) {
				node["negativeKeys"].push_back(it);
			}

			node["deadZone"] = ia.deadZone;
			node["scale"] = ia.scale;

			return node;
		}

		static bool decode(const Node& node, sim::Axis1DInputAction& ia) {
			if (!node.IsMap() || node.size() < 3)
				return false;

			ia.name = node["name"].as<string>();

			if (node["analogKeys"]) {
				if (!node["analogKeys"].IsSequence()) return false;
				ia.analogKeys.reserve(node["analogKeys"].size());
				for (usize i = 0; i < node["analogKeys"].size(); ++i) {
					ia.analogKeys.push_back(node["analogKeys"][i].as<sim::KeyInput>());
				}
			}

			if (node["positiveKeys"]) {
				if (!node["positiveKeys"].IsSequence()) return false;
				ia.positiveKeys.reserve(node["positiveKeys"].size());
				for (usize i = 0; i < node["positiveKeys"].size(); ++i) {
					ia.positiveKeys.push_back(node["positiveKeys"][i].as<sim::KeyInput>());
				}
			}

			if (node["negativeKeys"]) {
				if (!node["negativeKeys"].IsSequence()) return false;
				ia.negativeKeys.reserve(node["negativeKeys"].size());
				for (usize i = 0; i < node["negativeKeys"].size(); ++i) {
					ia.negativeKeys.push_back(node["negativeKeys"][i].as<sim::KeyInput>());
				}
			}

			ia.deadZone = node["deadZone"].as<f32>();
			ia.scale = node["scale"].as<f32>();

			return true;
		}
	};

	template<>
	struct convert<sim::AnalogStick> {
		static Node encode(const sim::AnalogStick& stick) {
			Node node;
			node.push_back(static_cast<i32>(stick.device));
			node.push_back(stick.xCode);
			node.push_back(stick.yCode);
			return node;
		}

		static bool decode(const Node& node, sim::AnalogStick& stick) {
			if (!node.IsSequence() || node.size() != 3)
				return false;

			stick.device = static_cast<sim::InputDevice>(node[0].as<i32>());
			stick.xCode = node[1].as<i32>();
			stick.yCode = node[2].as<i32>();
			return true;
		}
	};

	template<>
	struct convert<sim::Axis2DInputAction> {
		static Node encode(const sim::Axis2DInputAction& ia) {
			Node node;
			node["name"] = ia.name;

			for (auto& it : ia.analogSticks) {
				node["sticks"].push_back(it);
			}

			for (auto& it : ia.upKeys) {
				node["upKeys"].push_back(it);
			}
			for (auto& it : ia.downKeys) {
				node["downKeys"].push_back(it);
			}
			for (auto& it : ia.leftKeys) {
				node["leftKeys"].push_back(it);
			}
			for (auto& it : ia.rightKeys) {
				node["rightKeys"].push_back(it);
			}

			node["deadZone"] = ia.deadZone;

			return node;
		}

		static bool decode(const Node& node, sim::Axis2DInputAction& ia) {
			if (!node.IsMap() && node.size() < 2)
				return false;

			ia.name = node["name"].as<string>();

			if (node["sticks"]) {
				if (!node["sticks"].IsSequence()) return false;
				ia.analogSticks.reserve(node["sticks"].size());
				for (usize i = 0; i < node["sticks"].size(); ++i) {
					ia.analogSticks.push_back(node["sticks"][i].as<sim::AnalogStick>());
				}
			}

			if (node["upKeys"]) {
				if (!node["upKeys"].IsSequence()) return false;
				ia.upKeys.reserve(node["upKeys"].size());
				for (usize i = 0; i < node["upKeys"].size(); ++i) {
					ia.upKeys.push_back(node["upKeys"][i].as<sim::KeyInput>());
				}
			}

			if (node["downKeys"]) {
				if (!node["downKeys"].IsSequence()) return false;
				ia.downKeys.reserve(node["downKeys"].size());
				for (usize i = 0; i < node["downKeys"].size(); ++i) {
					ia.downKeys.push_back(node["downKeys"][i].as<sim::KeyInput>());
				}
			}

			if (node["leftKeys"]) {
				if (!node["leftKeys"].IsSequence()) return false;
				ia.leftKeys.reserve(node["leftKeys"].size());
				for (usize i = 0; i < node["leftKeys"].size(); ++i) {
					ia.leftKeys.push_back(node["leftKeys"][i].as<sim::KeyInput>());
				}
			}

			if (node["rightKeys"]) {
				if (!node["rightKeys"].IsSequence()) return false;
				ia.rightKeys.reserve(node["rightKeys"].size());
				for (usize i = 0; i < node["rightKeys"].size(); ++i) {
					ia.rightKeys.push_back(node["rightKeys"][i].as<sim::KeyInput>());
				}
			}

			ia.deadZone = node["deadZone"].as<f32>();
			
			return true;
		}
	};

	template<>
	struct convert<sim::HoldInputAction> {
		static Node encode(const sim::HoldInputAction& ia) {
			Node node;
			node["name"] = ia.name;

			for (auto& it : ia.keys) {
				node["keys"].push_back(it);
			}

			node["minHold"] = ia.minHold;
			node["oncePerHold"] = ia.oncePerHold;

			return node;
		}

		static bool decode(const Node& node, sim::HoldInputAction& ia) {
			if (!node.IsMap() || node.size() < 3)
				return false;

			ia.name = node["name"].as<string>();

			if (node["keys"]) {
				if (!node["keys"].IsSequence()) return false;

				ia.keys.reserve(node["keys"].size());
				for (usize i = 0; i < node["keys"].size(); ++i) {
					ia.keys.push_back(node["keys"][i].as<sim::KeyInput>());
				}
			}

			ia.minHold = node["minHold"].as<f64>();
			ia.oncePerHold = node["oncePerHold"].as<bool>();

			return true;
		}
	};

	template<>
	struct convert<sim::DoubleTapInputAction> {
		static Node encode(const sim::DoubleTapInputAction& ia) {
			Node node;
			node["name"] = ia.name;

			for (auto& it : ia.keys) {
				node["keys"].push_back(it);
			}

			node["maxSpacing"] = ia.maxSpacing;

			return node;
		}

		static bool decode(const Node& node, sim::DoubleTapInputAction& ia) {
			if (!node.IsMap() || node.size() < 2)
				return false;

			ia.name = node["name"].as<string>();

			if (node["keys"]) {
				if (!node["keys"].IsSequence()) return false;

				ia.keys.reserve(node["keys"].size());
				for (usize i = 0; i < node["keys"].size(); ++i) {
					ia.keys.push_back(node["keys"][i].as<sim::KeyInput>());
				}
			}

			ia.maxSpacing = node["maxSpacing"].as<f64>();

			return true;
		}
	};

	template<>
	struct convert<sim::ChordInputAction> {
		static Node encode(const sim::ChordInputAction& ia) {
			Node node;
			node["name"] = ia.name;

			for (auto& it : ia.holdKeys) {
				node["holdKeys"].push_back(it);
			}

			for (auto& it : ia.keys) {
				node["primaryKeys"].push_back(it);
			}

			node["requirePrimaryThisFrame"] = ia.requirePrimaryThisFrame;
			node["consumePrimaryInputs"] = ia.consumePrimaryInputs;
			node["consumeHeldInputs"] = ia.consumeHeldInputs;

			return node;
		}

		static bool decode(const Node& node, sim::ChordInputAction& ia) {
			if (!node.IsMap() || node.size() < 4)
				return false;

			ia.name = node["name"].as<string>();

			if (node["holdKeys"]) {
				if (!node["holdKeys"].IsSequence()) return false;

				ia.holdKeys.reserve(node["holdKeys"].size());
				for (usize i = 0; i < node["holdKeys"].size(); ++i) {
					ia.holdKeys.push_back(node["holdKeys"][i].as<sim::KeyInput>());
				}
			}

			if (node["primaryKeys"]) {
				if (!node["primaryKeys"].IsSequence()) return false;

				ia.keys.reserve(node["primaryKeys"].size());
				for (usize i = 0; i < node["primaryKeys"].size(); ++i) {
					ia.keys.push_back(node["primaryKeys"][i].as<sim::KeyInput>());
				}
			}

			ia.requirePrimaryThisFrame = node["requirePrimaryThisFrame"].as<bool>();
			ia.consumePrimaryInputs = node["consumePrimaryInputs"].as<bool>();
			ia.consumeHeldInputs = node["consumeHeldInputs"].as<bool>();

			return true;
		}
	};
}

void sim::MappingContext::WriteToNode(YAML::Node* node) const {
	YAML::Node thisNode;
	thisNode["name"] = _name;

	for (auto& it : _buttons) {
		thisNode["ButtonInputActions"].push_back(it.second);
	}

	for (auto& it : _axes1D) {
		thisNode["Axis1DInputActions"].push_back(it.second);
	}

	for (auto& it : _axes2D) {
		thisNode["Axis2DInputActions"].push_back(it.second);
	}

	for (auto& it : _holds) {
		thisNode["HoldInputActions"].push_back(it.second);
	}

	for (auto& it : _doubleTaps) {
		thisNode["DoubleTapInputActions"].push_back(it.second);
	}

	for (auto& it : _chords) {
		thisNode["ChordInputActions"].push_back(it.second);
	}

	(*node)["MappingContexts"].push_back(thisNode);
}

bool sim::MappingContext::ReadFromNode(YAML::Node* node) {
	if ((*node)["ButtonInputActions"]) {
		YAML::Node seq = (*node)["ButtonInputActions"];
		for (usize i = 0; i < seq.size(); ++i) {
			ButtonInputAction ia = seq[i].as<ButtonInputAction>();
			_buttons[ia.name] = ia;
		}
	}

	if ((*node)["Axis1DInputActions"]) {
		YAML::Node seq = (*node)["Axis1DInputActions"];
		for (usize i = 0; i < seq.size(); ++i) {
			Axis1DInputAction ia = seq[i].as<Axis1DInputAction>();
			_axes1D[ia.name] = ia;
		}
	}

	if ((*node)["Axis2DInputActions"]) {
		YAML::Node seq = (*node)["Axis2DInputActions"];
		for (usize i = 0; i < seq.size(); ++i) {
			Axis2DInputAction ia = seq[i].as<Axis2DInputAction>();
			_axes2D[ia.name] = ia;
		}
	}

	if ((*node)["HoldInputActions"]) {
		YAML::Node seq = (*node)["HoldInputActions"];
		for (usize i = 0; i < seq.size(); ++i) {
			HoldInputAction ia = seq[i].as<HoldInputAction>();
			_holds[ia.name] = ia;
		}
	}

	if ((*node)["DoubleTapInputActions"]) {
		YAML::Node seq = (*node)["DoubleTapInputActions"];
		for (usize i = 0; i < seq.size(); ++i) {
			DoubleTapInputAction ia = seq[i].as<DoubleTapInputAction>();
			_doubleTaps[ia.name] = ia;
		}
	}

	if ((*node)["ChordInputActions"]) {
		YAML::Node seq = (*node)["ChordInputActions"];
		for (usize i = 0; i < seq.size(); ++i) {
			ChordInputAction ia = seq[i].as<ChordInputAction>();
			_chords[ia.name] = ia;
		}
	}

	return true;
}

inline f32 sim::MappingContext::ApplyDeadzone1D(f32 raw, f32 deadZone) const {
	deadZone = std::clamp(deadZone, 0.f, 0.99f);
	const f32 mag = std::fabs(raw);
	if (mag <= deadZone) return 0.f;
	const f32 sign = (raw >= 0.f) ? 1.f : -1.f;
	const f32 scaled = (mag - deadZone) / (1.f - deadZone);
	return sign * std::clamp(scaled, 0.f, 1.f);
}

inline sim::Axis2D sim::MappingContext::ApplyDeadzone2D(Axis2D raw, f32 deadZone) const {
	deadZone = std::clamp(deadZone, 0.0f, 0.99f);
	const f32 len = std::sqrtf((raw.x * raw.x) + (raw.y * raw.y));
	if (len <= deadZone || len == 0.f) return { 0.f, 0.f };
	const f32 clamped = std::min(len, 1.f);
	const f32 scaled = (clamped - deadZone) / (1.f - deadZone);
	const f32 scale = scaled / len;
	return { raw.x * scale, raw.y * scale };
}

void sim::MappingContext::UpdateContext(
	const uset<KeyInput, KeyInputHash>& downButtons, 
	const umap<KeyInput, f32, KeyInputHash>& axisValues, 
	std::chrono::steady_clock::time_point now, 
	std::vector<BufferedInputAction>& outBuffer) 
{
	uset<KeyInput, KeyInputHash> consumedInputs;

	auto isDown = [&](const KeyInput& src) {
		return downButtons.find(src) != downButtons.end();
	};

	auto isConsumed = [&](const KeyInput& src) {
		return consumedInputs.find(src) != consumedInputs.end();
	};

	auto availableDown = [&](const KeyInput& src) {
		return isDown(src) && !isConsumed(src);
	};

	auto anyDown = [&](const std::vector<KeyInput>& list) {
		for (const auto& binding : list) {
			if (isDown(binding)) return true;
		}
		return false;
	};

	auto anyAvailableDown = [&](const std::vector<KeyInput>& list) {
		for (const auto& binding : list) {
			if (availableDown(binding)) return true;
		}
		return false;
	};

	auto getAxis = [&](InputDevice dev, i32 code) {
		auto it = axisValues.find(KeyInput(dev, code));
		return (it != axisValues.end()) ? it->second : 0.f;
	};

	for (auto& [name, act] : _chords) {
		act.thisFrame = false;
		bool primaryDown = anyDown(act.keys);
		bool primaryPressed = (!act.prevPrimaryDown && primaryDown);
		act.prevPrimaryDown = primaryDown;

		bool allModifiersHeld = true;
		for (const auto& mod : act.holdKeys) {
			if (!isDown(mod)) {
				allModifiersHeld = false;
				break;
			}
		}

		bool primaryCond = act.requirePrimaryThisFrame ? primaryPressed : primaryDown;
		if (allModifiersHeld && primaryCond) {
			act.thisFrame = true;
			outBuffer.push_back(BufferedInputAction(_name, name, now));
			EmitTrigger(name);

			if (act.consumePrimaryInputs) {
				for (const auto& key : act.keys) {
					if (isDown(key)) consumedInputs.insert(key);
				}
			}
			if (act.consumeHeldInputs) {
				for (const auto& key : act.holdKeys) {
					if (isDown(key)) consumedInputs.insert(key);
				}
			}
		}
	}

	for (auto& [name, act] : _buttons) {
		bool active = anyAvailableDown(act.keys);
		bool wasDown = act.state.down;
		act.state.down = active;
		act.state.pressed = (!wasDown && active);
		act.state.released = (wasDown && !active);

		if (act.state.pressed) {
			outBuffer.push_back(BufferedInputAction(_name, name, now));
			EmitButton(_pressedListeners, name);
		}
		if (act.state.released) {
			EmitButton(_releasedListeners, name);
		}
	}

	for (auto& [name, act] : _axes1D) {
		f32 combinedValue = 0.f;
		for (const auto& binding : act.analogKeys) {
			if (isConsumed(binding)) continue;
			f32 value = ApplyDeadzone1D(getAxis(binding.device, binding.code), act.deadZone);
			if (std::fabs(value) > std::fabs(combinedValue)) combinedValue = value;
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
			KeyInput x(binding.device, binding.xCode);
			KeyInput y(binding.device, binding.yCode);

			Axis2D raw(isConsumed(x) ? 0.f : getAxis(x.device, x.code), isConsumed(y) ? 0.f : getAxis(y.device, y.code));
			Axis2D filtered = ApplyDeadzone2D(raw, act.deadZone);
			f32 mag = std::sqrtf((filtered.x * filtered.x) + (filtered.y * filtered.y));

			if (mag > bestMag) {
				bestMag = mag;
				bestAxis = filtered;
			}
		}

		Axis2D dig(0.f, 0.f);
		for (const auto& binding : act.upKeys) if (availableDown(binding)) dig.y += 1.f;
		for (const auto& binding : act.downKeys) if (availableDown(binding)) dig.y -= 1.f;
		for (const auto& binding : act.leftKeys) if (availableDown(binding)) dig.x -= 1.f;
		for (const auto& binding : act.rightKeys) if (availableDown(binding)) dig.x += 1.f;

		f32 digLen = std::sqrtf((dig.x * dig.x) + (dig.y * dig.y));
		if (digLen > 1.f) {
			dig.x /= digLen;
			dig.y /= digLen;
		}

		Axis2D nextVal = (digLen > bestMag) ? dig : bestAxis;
		bool changed = (std::fabs(nextVal.x - act.value.x) > 1e-4f) || (std::fabs(nextVal.y - act.value.y) > 1e-4f);
		act.value = nextVal;

		if (changed) {
			EmitAxis2D(name, act.value);
		}
	}

	for (auto& [name, act] : _holds) {
		act.thisFrame = false;
		bool active = anyAvailableDown(act.keys);
		if (active) {
			if (!act.isHolding) {
				act.isHolding = true;
				act.thisHold = false;
				act.start = now;
			}
			f64 heldSec = std::chrono::duration<f64>(now - act.start).count();
			if (heldSec >= act.minHold && (!act.oncePerHold || !act.thisHold)) {
				act.thisFrame = true;
				act.thisHold = true;
				outBuffer.push_back(BufferedInputAction(_name, name, now));
				EmitTrigger(name);
			}
		}
		else {
			act.isHolding = false;
			act.thisHold = false;
		}
	}

	for (auto& [name, act] : _doubleTaps) {
		act.thisFrame = false;
		bool down = anyAvailableDown(act.keys);
		bool edge = (!act.downPrevFrame && down);
		act.downPrevFrame = down;

		if (act.waiting) {
			f64 elapsed = std::chrono::duration<f64>(now - act.firstInput).count();
			if (elapsed > act.maxSpacing) {
				act.waiting = false;
			}
			else if (edge) {
				act.thisFrame = true;
				act.waiting = false;
				outBuffer.push_back(BufferedInputAction(_name, name, now));
				EmitTrigger(name);
			}
		}
		else if (edge) {
			act.waiting = true;
			act.firstInput = now;
		}
	}
}