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

#ifndef LABYRINTH_FIELD_ACTIONS_H
#define LABYRINTH_FIELD_ACTIONS_H

#include "labyrinth/shared/game/field_motion.h"

namespace Labyrinth {

namespace Scripts {

class FieldActions {
public:
	FieldActions(ScriptState &state, SceneData &data, Field &field, Movement &motion);
	bool execute(const ScriptAction &action);
	bool animating() const { return _repeats != 0; }
	void advance();
	void finishFrame();
	void finishThrow(byte &result);
	bool giveItem(byte item, byte amount);
	byte itemCount(byte code) const;
	bool _redraw = false;

private:
	ScriptState &_state;
	SceneData &_data;
	Field &_field;
	Movement &_motion;
	Actor &_player;
	Actor *_animated = nullptr;
	uint _repeats = 0;
	byte _motionBefore = 0;
	byte _timerBefore = 0;
	byte _facingBefore = 0;

	Actor *find(byte code, byte ordinal, bool objects) const;
	byte take();
	byte place(byte code);
	byte visible(byte code) const;
	byte updateContact(byte value);
	bool paint(byte x, byte y, const byte *block, uint size, uint skip);
	bool animate(Actor &a, byte direction, byte count);
	uint16 spawnX() const;
	byte spawn(byte code);
	bool record(const ScriptAction &action);
};

} // namespace Scripts

} // namespace Labyrinth

#endif
