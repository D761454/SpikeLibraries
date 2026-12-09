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

#ifndef __SPIKE_SIM_GLFW_BACKEND_H
#define __SPIKE_SIM_GLFW_BACKEND_H

#include <cstdint>

#include <GLFW/glfw3.h>

#include "KeyInput.h"
#include "InputManager.h"

namespace sim {
    inline int32_t glfw_mouse_button_to_code(int32_t glfwButton) noexcept {
        const int32_t ret = to_int(MouseCode::base) + glfwButton;
        return (ret < to_int(MouseCode::base) || ret > to_int(MouseCode::max)) ? -1 : ret;
    }

    inline int32_t glfw_key_to_code(int32_t glfwKey) noexcept {
        return (glfwKey < 0 || glfwKey > to_int(KeyCode::max)) ? to_int(KeyCode::unknown) : glfwKey;
    }

    inline int32_t glfw_joystick_to_player_idx(int32_t jid) noexcept {
        return (jid - GLFW_JOYSTICK_1) & 0x0F;
    }

	class GlfwInputBackend {
        InputManager& _manager;
		GLFWwindow* _window = nullptr;

        GLFWkeyfun _prevKeyCallback = nullptr;
        GLFWmousebuttonfun _prevMouseCallback = nullptr;
        GLFWcursorposfun _prevCursorCallback = nullptr;
        GLFWscrollfun _prevScrollCallback = nullptr;

        bool _hasCursorPos = false;
        double _lastX = 0.;
        double _lastY = 0.;
        float _deltaX = 0.f;
        float _deltaY = 0.f;
        float _scrollX = 0.f;
        float _scrollY = 0.f;

        static GlfwInputBackend* Self(GLFWwindow* w) {
            return static_cast<GlfwInputBackend*>(glfwGetWindowUserPointer(w));
        }

        static void OnKey(GLFWwindow* w, int32_t key, int32_t scancode, int32_t action, int32_t mods) {
            auto* self = Self(w);
            if (!self) return;
            int32_t code = glfw_key_to_code(key);
            if (code >= 0 && action != GLFW_REPEAT) {
                self->_manager.SetButtonRaw(InputDevice::keyboard, code, action == GLFW_PRESS);
            }
            if (self->_prevKeyCallback) {
                self->_prevKeyCallback(w, key, scancode, action, mods);
            }
        }

        static void OnMouseButton(GLFWwindow* w, int32_t button, int32_t action, int32_t mods) {
            auto* self = Self(w);
            if (!self) return;
            int32_t code = glfw_mouse_button_to_code(button);
            if (button >= 0 && action != GLFW_REPEAT) {
                self->_manager.SetButtonRaw(InputDevice::mouse, code, action == GLFW_PRESS);
            }
            if (self->_prevMouseCallback) {
                self->_prevMouseCallback(w, button, action, mods);
            }
        }

        static void OnCursorPos(GLFWwindow* w, double xpos, double ypos) {
            auto* self = Self(w);
            if (!self) return;
            if (!self->_hasCursorPos) {
                self->_lastX = xpos;
                self->_lastY = ypos;
                self->_hasCursorPos = true;
            }
            else {
                self->_deltaX += static_cast<float>(xpos - self->_lastX);
                self->_deltaY += static_cast<float>(ypos - self->_lastY);
                self->_lastX = xpos;
                self->_lastY = ypos;
            }
            if (self->_prevCursorCallback) {
                self->_prevCursorCallback(w, xpos, ypos);
            }
        }

        static void OnScroll(GLFWwindow* w, double xoffset, double yoffset) {
            auto* self = Self(w);
            if (!self) return;
            self->_scrollX += static_cast<float>(xoffset);
            self->_scrollY += static_cast<float>(yoffset);
            if (self->_prevScrollCallback) {
                self->_prevScrollCallback(w, xoffset, yoffset);
            }
        }

	public:
        explicit GlfwInputBackend(InputManager& manager) : _manager(manager) {}

        ~GlfwInputBackend() {
            Detach();
        }

        /// <summary>
        /// Called once per frame before the input managers update
        /// </summary>
        void PollFrame() {
            glfwPollEvents();

            _manager.SetAxisRaw(InputDevice::mouse, to_int(EngineCode::mouseDeltaX), _deltaX);
            _manager.SetAxisRaw(InputDevice::mouse, to_int(EngineCode::mouseDeltaY), _deltaY);
            _manager.SetAxisRaw(InputDevice::mouse, to_int(EngineCode::mouseScrollX), _scrollX);
            _manager.SetAxisRaw(InputDevice::mouse, to_int(EngineCode::mouseScrollY), _scrollY);

            // detect controller events

            for (int32_t jid = GLFW_JOYSTICK_1; jid <= GLFW_JOYSTICK_LAST; ++jid) {
                if (glfwJoystickPresent(jid) && glfwJoystickIsGamepad(jid)) {
                    GLFWgamepadstate state{};
                    if (glfwGetGamepadState(jid, &state)) {
                        int32_t playerIdx = glfw_joystick_to_player_idx(jid);
                        for (int32_t btn = 0; btn <= GLFW_GAMEPAD_BUTTON_LAST; ++btn) {
                            bool isDown = (state.buttons[btn] == GLFW_PRESS);
                            _manager.SetButtonRaw(InputDevice::controller, make_pad_button_code(playerIdx, btn), isDown);
                        }
                        for (int32_t ax = 0; ax <= GLFW_GAMEPAD_AXIS_LAST; ++ax) {
                            // Invert Y so +1.0 is up if your 2D axis convention expects +Y up
                            float val = state.axes[ax];
                            if (ax == GLFW_GAMEPAD_AXIS_LEFT_Y || ax == GLFW_GAMEPAD_AXIS_RIGHT_Y) {
                                val = -val;
                            }
                            _manager.SetAxisRaw(InputDevice::controller, make_pad_axis_code(playerIdx, ax), val);
                        }
                    }
                }
            }
        }

        void Attach(GLFWwindow* window) {
            _window = window;
            glfwSetWindowUserPointer(window, this);

            _prevKeyCallback = glfwSetKeyCallback(window, &GlfwInputBackend::OnKey);
            _prevMouseCallback = glfwSetMouseButtonCallback(window, &GlfwInputBackend::OnMouseButton);
            _prevCursorCallback = glfwSetCursorPosCallback(window, &GlfwInputBackend::OnCursorPos);
            _prevScrollCallback = glfwSetScrollCallback(window, &GlfwInputBackend::OnScroll);
        }

        void Detach() {
            if (!_window) return;

            glfwSetKeyCallback(_window, _prevKeyCallback);
            glfwSetMouseButtonCallback(_window, _prevMouseCallback);
            glfwSetCursorPosCallback(_window, _prevCursorCallback);
            glfwSetScrollCallback(_window, _prevScrollCallback);

            _prevKeyCallback = nullptr;
            _prevMouseCallback = nullptr;
            _prevCursorCallback = nullptr;
            _prevScrollCallback = nullptr;
            _window = nullptr;
        }

        /// <summary>
        /// Called following input managers update to clear frame deltas
        /// </summary>
        void EndFrame() {
            _deltaX = 0.f;
            _deltaY = 0.f;
            _scrollX = 0.f;
            _scrollY = 0.f;
        }
	};
}

#endif