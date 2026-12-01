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

#include <spike/def_aliases.h>
#include <spike/stl_aliases.h>

#include "spike/sim/InputAction.h"

namespace sim {
	class MappingContext {
		string _name;
		umap<string, ButtonInputAction> _buttons;
		umap<string, Axis1DInputAction> _axes1D;
		umap<string, Axis2DInputAction> _axes2D;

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

		std::pair<f32, f32> GetAxis2D(const string& name) const {
			auto it = _axes2D.find(name);
			return (it != _axes2D.end()) ? it->second.value : std::pair<f32, f32>{ 0.f, 0.f };
		}

		void UpdateContext() {

		}
	};
}

#endif