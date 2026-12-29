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

#ifndef LABYRINTH_MSX_ROOM_H
#define LABYRINTH_MSX_ROOM_H

#include "labyrinth/msx/game/commands.h"
#include "labyrinth/msx/sound/fm.h"

namespace Labyrinth {

namespace MSX2 {

class RefreshSource {
public:
	virtual ~RefreshSource() {}
	virtual byte readRefresh() = 0;
};

struct RoomServices {
	Adventure &game;
	BankMap &banks;
	Pages &pages;
	Sprites &sprites;
	Motion &motion;
	Messages &messages;
	Wheels &wheels;
	Polling &input;
	Music &music;
	PsgOutput &sound;
};

} // namespace MSX2

} // namespace Labyrinth

#endif
