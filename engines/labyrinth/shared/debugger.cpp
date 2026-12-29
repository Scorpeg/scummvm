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

#include "labyrinth/shared/debugger.h"

#include "common/util.h"
#include "labyrinth/shared/game/scene_controller.h"

namespace Labyrinth {

namespace {

struct SceneInfo {
	SceneId id;
	const char *name;
	byte entry;
};

const SceneInfo kScenes[] = {
	{kMovieBeginsScene, "movie", 1},
	{kEntranceGate, "gate", 1},
	{kLabyrinthScene, "labyrinth", 1},
	{kBrickHallway, "hallway", 35},
	{kAlphAndRalph, "guards", 2},
	{kWallOfHands, "hands", 1},
	{kStoneCorridor, "corridor", 5},
	{kHedgeMazeSideA, "hedge", 2},
	{kPersecutionOfLudo, "rescue", 7},
	{kWiseMansGarden, "garden", 8},
	{kHedgeMazeSideB, "outer hedge", 1},
	{kDoorKnockers, "knockers", 2},
	{kForest, "forest", 1},
	{kWiseMansGardenReturn, "garden return", 7},
	{kForestReturn, "forest return", 3},
	{kStoneFaces, "faces", 2},
	{kBogOfEternalStench, "bog", 1},
	{kBogReturn, "bog return", 1},
	{kGoblinVillage, "village", 4},
	{kUndergroundScene, "underground", 5},
	{kGoblinKingCastle, "castle", 2},
	{kDoorKnockersReturn, "knockers return", 2},
	{kSecretCorridor, "secret", 3},
	{kUpsideDownRoom, "upside", 2},
	{kFinalConfrontation, "final", 1}
};

const char *const kItems[] = {
	"", "arm", "bracelet", "camcorder", "crystal ball", "cup", "dollar bill", "head",
	"helmet", "key", "leg", "log", "nickel", "peach", "perfume", "plank", "popcorn",
	"quarter", "ring", "rock", "rule book", "shears", "spray bottle", "ticket"
};

static_assert(ARRAYSIZE(kItems) == kItemCount + 1, "Missing inventory names");

int readNumber(const char *text) {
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

Common::String readName(int argc, const char **argv, int &number) {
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

}

Debugger::Debugger() {
	registerCmd("goblin", WRAP_METHOD(Debugger, cmdGoblin));
	registerCmd("scene", WRAP_METHOD(Debugger, cmdScene));
	registerCmd("map", WRAP_METHOD(Debugger, cmdScene));
	registerCmd("give", WRAP_METHOD(Debugger, cmdGive));
}

void Debugger::setWorld(const SceneLoader &loader, const ResidentImage &resident) {
	_loader = &loader;
	_resident = &resident;
}

bool Debugger::requestScene(byte scene, byte entry) {
	if (_game)
		return _game->jumpToScene(scene, entry);
	Room room;
	if (!_loader || !SceneController::prepareJump(*_loader, *_resident, scene, entry, room))
		return false;
	_scene = scene;
	_entry = entry;
	_pending = true;
	return true;
}

bool Debugger::startGame(SceneController &game, byte scene) {
	if (!_pending)
		return game.load(scene);
	_pending = false;
	return game.load(_scene, _entry);
}

void Debugger::setGame(SceneController *game) {
	_game = game;
	if (_game)
		_game->setGoblinCapture(_capture);
}

bool Debugger::cmdGoblin(int argc, const char **argv) {
	if (argc == 2 && (!scumm_stricmp(argv[1], "on") || !scumm_stricmp(argv[1], "off"))) {
		_capture = !scumm_stricmp(argv[1], "on");
		if (_game)
			_game->setGoblinCapture(_capture);
	} else if (argc != 1) {
		debugPrintf("Usage: goblin [on|off]\n");
		return true;
	}
	debugPrintf("Goblin capture is %s.\n", _capture ? "on" : "off");
	return true;
}

bool Debugger::cmdScene(int argc, const char **argv) {
	int entry = -1;
	const Common::String name = readName(argc, argv, entry);
	const bool byMap = !scumm_stricmp(argv[0], "map");
	const int id = byMap ? -1 : readNumber(name.c_str());
	const SceneInfo *target = nullptr;
	bool shared = false;
	for (const SceneInfo &scene : kScenes) {
		if (!_resident || !Room::mapSuffix(*_resident, scene.id))
			continue;
		if (byMap) {
			if (!name.equalsIgnoreCase(Common::String::format("M%c", Room::mapSuffix(*_resident, scene.id))))
				continue;
		} else if (scene.id != id && !name.equalsIgnoreCase(scene.name)) {
			continue;
		}
		if (target) {
			if (!shared)
				debugPrintf("Select a visit with scene <number>.\n%2d  %s\n", target->id, target->name);
			shared = true;
			debugPrintf("%2d  %s\n", scene.id, scene.name);
		}
		target = &scene;
	}
	if (shared)
		return true;
	if (target) {
		const SceneInfo &scene = *target;
		if (entry < 0)
			entry = scene.entry;
		if (!requestScene(scene.id, entry))
			debugPrintf("Cannot enter %s at cell %d.\n", scene.name, entry);
		else
			debugPrintf("Loading %s (scene %d, entry %d).\n", scene.name, scene.id, entry);
		return true;
	}
	if (!name.empty())
		debugPrintf("Unknown or unimplemented %s.\n", byMap ? "map" : "scene");
	debugPrintf("Usage: scene <number or name> [entry cell] or map M<suffix> [entry cell]\n");
	if (_game)
		debugPrintf("Current scene %d, map M%c\n", _game->scene(), _game->mapSuffix(_game->scene()));
	for (const SceneInfo &scene : kScenes) {
		if (!_resident || !Room::mapSuffix(*_resident, scene.id))
			continue;
		debugPrintf("M%c  ", Room::mapSuffix(*_resident, scene.id));
		debugPrintf("%2d  %s\n", scene.id, scene.name);
	}
	return true;
}

bool Debugger::cmdGive(int argc, const char **argv) {
	int amount = 1;
	const Common::String name = readName(argc, argv, amount);
	int item = readNumber(name.c_str());
	for (int i = 1; i <= kItemCount; ++i) {
		if (name.equalsIgnoreCase(kItems[i]))
			item = i;
	}
	if (item < 1 || item > kItemCount || amount < 1 || amount > kMaxItemCount + 1) {
		debugPrintf("Usage: give <number or name> [quantity 1-%d]\n", kMaxItemCount + 1);
		for (int i = 1; i <= kItemCount; ++i)
			debugPrintf("%2d  %s\n", i, kItems[i]);
	} else if (!_game || !_game->giveItem(item, amount)) {
		debugPrintf("Give items while the room word wheels are active.\n");
	} else {
		debugPrintf("Inventory updated: %s.\n", kItems[item]);
	}
	return true;
}

}
