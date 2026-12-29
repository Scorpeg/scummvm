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

#ifndef LABYRINTH_SCRIPT_INPUT_H
#define LABYRINTH_SCRIPT_INPUT_H

#include "common/events.h"
#include "labyrinth/metaengine.h"

namespace Labyrinth {

namespace Scripts {

enum InputMode {
	kNoInput, kStoryInput, kWalkInput, kWheelInput, kInventoryInput, kSlotInput
};

class ScriptInput {
public:
	void handle(const Common::Event &event);
	byte sample(bool sharp, bool finale = false);
	static bool latches(byte code);
	byte motionKey(bool sharp);
	bool skipTitle(bool sharp) const;
	bool skipIntro() const { return _held[ScriptKey::kSpace]; }
	bool waitIntro(bool sharp);
	void clearLatch() { _command = 0; }

	bool translated() const { return _translated; }
	bool beginPause();
	bool waitPause(bool sharp);

private:
	byte joystick(bool sharp) const;
	bool _translated = false;
	byte _release = 0;
	bool _resuming = false;
	bool _held[256] = {};
	byte _last = 0;
	byte _command = 0;
};

} // namespace Scripts

} // namespace Labyrinth

#endif
