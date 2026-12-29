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

#ifndef LABYRINTH_DEBUGGER_H
#define LABYRINTH_DEBUGGER_H

#include "labyrinth/shared/game_console.h"

namespace Labyrinth {

class SceneController;
class SceneLoader;
struct ResidentImage;

class Debugger : public GameConsole {
public:
	Debugger();
	void setWorld(const SceneLoader &loader, const ResidentImage &resident);
	bool startGame(SceneController &game, byte scene);
	void setGame(SceneController *game);

private:
	const SceneLoader *_loader = nullptr;
	const ResidentImage *_resident = nullptr;
	byte _entry = 0;
	bool requestScene(byte scene, byte entry);
	SceneController *_game = nullptr;
	bool cmdScene(int argc, const char **argv) override;
	void setCapture(bool enabled) override;
	bool giveItem(byte item, byte amount) override;
};

} // namespace Labyrinth

#endif
