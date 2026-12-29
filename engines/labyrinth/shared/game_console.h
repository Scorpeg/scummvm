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

#ifndef LABYRINTH_GAME_CONSOLE_H
#define LABYRINTH_GAME_CONSOLE_H

#include "gui/debugger.h"

namespace Labyrinth {

class GameConsole : public GUI::Debugger {
public:
	GameConsole(const char *const *items, uint count, uint limit);
	bool hasJump() const { return _pending; }

	byte takeJump() {
		_pending = false;
		return _scene;
	}

protected:
	bool _capture = true;
	bool _pending = false;
	byte _scene = 0;
	static int readNumber(const char *text);
	static Common::String readName(int argc, const char **argv, int &number);
	virtual bool cmdScene(int argc, const char **argv) = 0;
	virtual void setCapture(bool enabled) = 0;
	virtual bool giveItem(byte item, byte amount) = 0;

private:
	const char *const *_items;
	uint _count;
	uint _limit;
	bool cmdGive(int argc, const char **argv);
	bool cmdGoblin(int argc, const char **argv);
};

class TravelConsole : public GameConsole {
public:
	TravelConsole(const char *const *items, uint count, const char *const *rooms, uint total, bool letters);

protected:
	virtual byte currentScene() const = 0;
	virtual void interrupt() {}

private:
	const char *const *_rooms;
	uint _total;
	bool _letters;
	bool cmdScene(int argc, const char **argv) override;
	Common::String mapName(uint id) const;
};

} // namespace Labyrinth

#endif
