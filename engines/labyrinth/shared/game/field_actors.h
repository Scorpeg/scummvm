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

#ifndef LABYRINTH_FIELD_ACTORS_H
#define LABYRINTH_FIELD_ACTORS_H

#include "labyrinth/shared/game/field_motion.h"

namespace Labyrinth {

namespace Scripts {

class FieldActors {
public:
	FieldActors(ScriptState &state, SceneData &data, Field &field, Movement &motion, Common::Platform platform);
	bool place();
	bool changeLayer();
	void beginTick(byte key);
	bool resumeTick();

private:
	ScriptState &_state;
	SceneData &_data;
	Field &_field;
	Movement &_motion;
	Actor &_player;
	bool _sharp;
	byte _slot = 0;
	byte _delay = 0;
	bool _triggered = false;
	bool _waiting = false;
	bool _endProximity = false;

	void resolveStatus(Actor &a);
	bool updateMonster(Actor &a);
	void approach(Actor &a);
	void throwItem(Actor &a);
	void animate(Actor &a);
	byte choose(Actor &a);
	byte patrol(Actor &a);
	byte chase(Actor &a);
	byte testDirection(Actor &a);
	byte evade(Actor &a);
};

} // namespace Scripts

} // namespace Labyrinth

#endif
