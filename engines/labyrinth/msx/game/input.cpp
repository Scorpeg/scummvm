/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "labyrinth/msx/game/input.h"

namespace Labyrinth {

namespace MSX2 {

void Input::handleEvent(const Common::Event &event) {
	switch (event.type) {
	case Common::EVENT_FOCUS_LOST:
		*this = Input();
		break;
	case Common::EVENT_CUSTOM_ENGINE_ACTION_START:
	case Common::EVENT_CUSTOM_ENGINE_ACTION_END:
		if (event.customType >= kCursorLeft && event.customType < kActionCount)
			_held[event.customType] = event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START;
		break;
	default:
		break;
	}
}

ControlSample Input::sample() const {
	ControlSample state;
	state.left = _held[kCursorLeft];
	state.right = _held[kCursorRight];
	state.up = _held[kCursorUp];
	state.down = _held[kCursorDown];
	state.space = _held[kSubmit];
	state.enter = _held[kChoose];
	state.anyKey = state.left || state.right || state.up || state.down || state.space || state.enter;
	return state;
}

} // namespace MSX2

} // namespace Labyrinth
