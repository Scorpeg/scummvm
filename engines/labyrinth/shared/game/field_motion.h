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

#ifndef LABYRINTH_SCRIPT_MOTION_H
#define LABYRINTH_SCRIPT_MOTION_H

#include "labyrinth/shared/game/field.h"
#include "labyrinth/shared/game/interpreter.h"

namespace Labyrinth {

namespace Scripts {

enum Motion {
	kStanding, kWalking, kAccelerating, kRunning, kCoasting, kFalling,
	kLanding, kDescending, kArriving, kSuspended, kTimedPose
};

enum Transition { kNoChange, kScroll, kChangeLayer, kChangeScene };

class Movement {
public:
	Movement(ScriptState &state, SceneData &data, Field &field, Common::Platform platform);
	bool enter();
	bool selectScene(byte scene);
	bool restorePlayer();
	bool setMotion(Actor &actor, byte motion, byte timer);
	bool selectPose(Actor &actor);
	void turn(Actor &actor);
	bool move(Actor &actor);
	bool probe(const Actor &actor) const;
	void testFall();
	void updatePlayer(byte key);
	void scroll();

	bool _captureEnabled = true;
	Transition _transition = kNoChange;
	byte _sound = 0;

private:
	ScriptState &_state;
	SceneData &_data;
	Field &_field;
	Actor &_player;
	bool _sharp;
	bool _alternate = false;
	bool _recenter = false;
	byte _heightIndex = 0;
	byte _door = 0;

	void walk();
	void stop();
	void vertical();
	void fall();
	void buildPit();
	void enterPit(bool pit);
	void finishPit();
	void tunnel(Actor &actor);
	void adjustBounds();
	void clip(uint16 x, byte y, byte width, byte height);
};

} // namespace Scripts

} // namespace Labyrinth

#endif
