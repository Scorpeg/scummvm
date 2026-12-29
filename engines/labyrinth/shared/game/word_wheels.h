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

#ifndef LABYRINTH_SCRIPT_WHEELS_H
#define LABYRINTH_SCRIPT_WHEELS_H

#include "labyrinth/shared/game/interpreter.h"
#include "labyrinth/shared/loaders/scene_data.h"

namespace Labyrinth {

namespace Scripts {

class WordWheels {
public:
	enum Focus { kNone, kLeft, kRight };
	enum Result { kBrowsing, kConfirmed, kCancelled, kEmpty };

	WordWheels(const ScriptState &state, const SceneData &scene) : _state(state), _scene(scene) {}
	bool reset();
	void open() { _focus = _saved; }
	Result input(byte key);
	byte word(Focus side, uint row) const { return _rows[side - 1][row]; }

	Focus focus() const { return _focus; }

private:
	const ScriptState &_state;
	const SceneData &_scene;
	Focus _focus = kNone;
	Focus _saved = kLeft;
	byte _rows[2][3] = {};

	bool seek(Focus side, int start, int delta, byte &index) const;
	bool scroll(int delta);
};

} // namespace Scripts

} // namespace Labyrinth

#endif
