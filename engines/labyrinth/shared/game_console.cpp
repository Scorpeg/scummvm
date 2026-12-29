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

#include "labyrinth/shared/game_console.h"

namespace Labyrinth {

int GameConsole::readNumber(const char *text) {
	if (!*text)
		return -1;
	int value = 0;
	for (; *text; ++text) {
		if (*text < '0' || *text > '9')
			return -1;
		value = value * 10 + *text - '0';
		if (value > 255)
			return -1;
	}
	return value;
}

Common::String GameConsole::readName(int argc, const char **argv, int &number) {
	if (argc > 2 && readNumber(argv[argc - 1]) >= 0)
		number = readNumber(argv[--argc]);
	Common::String name;
	for (int i = 1; i < argc; ++i) {
		if (i > 1)
			name += ' ';
		name += argv[i];
	}
	return name;
}

GameConsole::GameConsole(const char *const *items, uint count, uint limit)
	: _items(items), _count(count), _limit(limit) {
	registerCmd("give", WRAP_METHOD(GameConsole, cmdGive));
	registerCmd("goblin", WRAP_METHOD(GameConsole, cmdGoblin));
	registerCmd("map", WRAP_METHOD(GameConsole, cmdScene));
	registerCmd("scene", WRAP_METHOD(GameConsole, cmdScene));
}

bool GameConsole::cmdGoblin(int argc, const char **argv) {
	if (argc == 2 && (!scumm_stricmp(argv[1], "on") || !scumm_stricmp(argv[1], "off"))) {
		_capture = !scumm_stricmp(argv[1], "on");
		setCapture(_capture);
	} else if (argc != 1) {
		debugPrintf("Usage: goblin [on|off]\n");
		return true;
	}
	debugPrintf("Goblin capture is %s.\n", _capture ? "on" : "off");
	return true;
}

bool GameConsole::cmdGive(int argc, const char **argv) {
	int amount = 1;
	const Common::String name = readName(argc, argv, amount);
	int item = readNumber(name.c_str());
	for (uint i = 1; i < _count; ++i)
		if (_items[i] && name.equalsIgnoreCase(_items[i]))
			item = i;
	if (item < 1 || uint(item) >= _count || !_items[item] || amount < 1 || uint(amount) > _limit) {
		debugPrintf("Usage: give <number or name> [quantity 1-%u]\n", _limit);
		for (uint i = 1; i < _count; ++i)
			if (_items[i])
				debugPrintf("%2u  %s\n", i, _items[i]);
	} else if (!giveItem(item, amount)) {
		debugPrintf("Cannot give that quantity here. Check the current room and inventory capacity.\n");
	} else {
		debugPrintf("Inventory updated: %s.\n", _items[item]);
	}
	return true;
}

TravelConsole::TravelConsole(const char *const *items, uint count, const char *const *rooms, uint total, bool letters)
	: GameConsole(items, count, 9), _rooms(rooms), _total(total), _letters(letters) {
}

Common::String TravelConsole::mapName(uint id) const {
	if (_letters)
		return Common::String::format("M%c", 'A' + id - 1);
	return Common::String::format("M%u", id);
}

bool TravelConsole::cmdScene(int argc, const char **argv) {
	Common::String name;
	for (int i = 1; i < argc; ++i) {
		if (i > 1)
			name += ' ';
		name += argv[i];
	}
	for (uint id = 1; id < _total; ++id) {
		const Common::String map = mapName(id);
		if (readNumber(name.c_str()) != int(id) && !name.equalsIgnoreCase(_rooms[id]) &&
			!name.equalsIgnoreCase(map) && !name.equalsIgnoreCase(map.c_str() + 1))
			continue;
		_scene = id;
		_pending = true;
		interrupt();
		debugPrintf("Loading %s (scene %u, map %s).\n", _rooms[id], id, map.c_str());
		return true;
	}
	if (!name.empty())
		debugPrintf("Unknown scene or map.\n");
	debugPrintf("Usage: scene <number or name> or map <map ID>\n");
	const byte current = currentScene();
	if (current && current < _total)
		debugPrintf("Current scene %u, map %s\n", current, mapName(current).c_str());
	for (uint id = 1; id < _total; ++id)
		debugPrintf("%s  %2u  %s\n", mapName(id).c_str(), id, _rooms[id]);
	return true;
}

} // namespace Labyrinth
