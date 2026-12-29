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

#ifndef LABYRINTH_MSX_COMMANDS_H
#define LABYRINTH_MSX_COMMANDS_H

#include "labyrinth/msx/game/dispatch.h"
#include "labyrinth/msx/game/motion.h"

namespace Labyrinth {

namespace MSX2 {

class Commands {
public:
	Commands(Adventure &game, MotionState &motion, Pages &pages, Messages &messages, Polling &input)
		: _game(game), _motion(motion), _pages(pages), _messages(messages), _input(input) {}

	uint16 runShared(BankMap &banks);

private:
	uint16 chooseReply();
	uint16 eat();
	uint16 give();
	uint16 use();
	void say(uint16 message);

	Adventure &_game;
	MotionState &_motion;
	Pages &_pages;
	Messages &_messages;
	Polling &_input;
	uint16 _nothingHappens;
	uint16 _jarethThanks;
	uint16 _tooMuchCologne;
};

} // namespace MSX2

} // namespace Labyrinth

#endif
