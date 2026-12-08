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

#include "spike/sim/InputManager.h"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <utility>

#include <yaml-cpp/emitter.h>
#include <yaml-cpp/node/node.h>
#include <yaml-cpp/node/parse.h>
#include <yaml-cpp/node/type.h>
#include <yaml-cpp/node/detail/iterator_fwd.h>

#include "spike/warning.h"

DISABLE_WARNING_PUSH
DISABLE_WARNING_YAML_H
#include <yaml-cpp/yaml.h>
DISABLE_WARNING_POP

#include <GLFW/glfw3.h>

#include "spike/def_aliases.h"
#include "spike/stl_aliases.h"

#include "spike/sim/GlfwInputBackend.h"
#include "spike/sim/MappingContext.h"

sim::InputManager::~InputManager() {
	delete _glfwBackend;
	_glfwBackend = nullptr;
}

void sim::InputManager::AttachGlfwWindow(GLFWwindow* window) {
	if (!window) {
		return;
	}
	if (!_glfwBackend) {
		_glfwBackend = new GlfwInputBackend(*this);
	}
	_glfwBackend->Attach(window);
}

void sim::InputManager::Update(std::chrono::steady_clock::time_point now) {
	if (_glfwBackend) {
		if (_pollEventsInUpdate) glfwPollEvents();
		_glfwBackend->PollFrame();
	}

	for (const auto& name : _activeContexts) {
		if (auto it = _contexts.find(name); it != _contexts.end())
			it->second.UpdateContext(_downButtons, _axisValues, now, _actionBuffer);
	}
	PruneBuffer(now);

	if (_glfwBackend) _glfwBackend->EndFrame();
}

bool sim::InputManager::SaveToFile(string path) const {
	std::filesystem::path fp(path);
	fp.replace_extension(".simconfig");

	YAML::Node node;

	node["bufferRetention"] = _bufferRetention;
	node["pollEventsInUpdate"] = _pollEventsInUpdate;

	for (auto& it : _contexts) {
		it.second.WriteToNode(&node);
	}

	std::ofstream ofs(fp);
	if (!ofs) throw std::runtime_error("Output stream is not open");

	ofs << node;

	if (!ofs) throw std::runtime_error("Failed to write to file");
	return static_cast<bool>(ofs);
}

bool sim::InputManager::LoadFromFile(string path) {
	std::filesystem::path fp(path);
	fp.replace_extension(".simconfig");

	std::ifstream ifs(fp);
	if (!ifs) throw std::runtime_error("Input stream is not open");

	YAML::Node node = YAML::LoadFile(fp.string());

	if (!static_cast<bool>(ifs)) return false;
	ifs.close();

	_activeContexts.clear();
	_contexts.clear();

	_actionBuffer.clear();
	_downButtons.clear();
	_axisValues.clear();

	_bufferRetention = node["bufferRetention"].as<f64>();
	_pollEventsInUpdate = node["pollEventsInUpdate"].as<bool>();

	if (!node["MappingContexts"]) return false;
	YAML::Node contexts = node["MappingContexts"];
	for (usize i = 0; i < contexts.size(); ++i) {
		string name = contexts[i]["name"].as<string>();
		MappingContext mc(name);
		YAML::Node ctxNode = contexts[i];
		mc.ReadFromNode(&ctxNode);
		_contexts[name] = std::move(mc);
		if (_activeContexts.empty()) _activeContexts.push_back(std::move(name));
	}

	return true;
}