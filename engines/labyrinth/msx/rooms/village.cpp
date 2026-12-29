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

#include "labyrinth/msx/rooms/village.h"

namespace Labyrinth {

namespace MSX2 {

namespace {

enum {
	kRoomBank = 7,
	kRoomSize = 8192,
	kMapBase = 0xc000,
	kAssetBank = 26,
	kTextBank = 12,
	kVillageTheme = 9,
	kVillageTrack = 3,
	kPalette = 0x71c,
	kOdorPalette = 0x73c,
	kSequence = 0xac3,
	kExitCenters = 0xaff,
	kExitLimits = 0xb1f,
	kExitDirections = 0xb3f,
	kGiveReply = 0xa349,
	kStreet = 9,
	kSky = 15,
	kEdge = 16,
	kPlayerSlot = 24,
	kGuardSlot = 0,
	kStartY = 152,
	kGuardY = 184,
	kCaptureDrop = 13,
	kKeyCell = 2,
	kExitCount = 16
};

const PatrolLayout kVillageLayout = {
	24, 0xa13, 248, 0x89d, 54, 0x87f, 0xc91, 0x1051, 0x1231, 0x1531, 0x75c
};

const byte kLegend[][2] = {
	{152, 56}, {56, 64}, {32, 72}, {48, 88}, {112, 96}, {8, 104}, {88, 112}, {64, 120},
	{104, 128}, {168, 144}, {64, 152}, {88, 160}, {88, 168}, {0, 176}, {48, 184}, {32, 192}
};

} // namespace

Village::Village(RoomServices &room, RefreshSource &source) :
	Patrol(room, source, kVillageLayout, room.game.village.seedLow, room.game.village.seedHigh) {}

void Village::stamp(uint pos, uint width, uint height, byte tile) {
	for (uint x = 0; x < width; ++x)
		for (uint y = 0; y < height; ++y)
			_tiles[pos + x * kRows + y] = tile + x + y * kColumns;
}

void Village::buildMap() {
	static const uint corners[][2] = {{3, 56}, {25, 25}, {49, 26}, {697, 12}, {721, 13}, {747, 46}};
	static const uint houses[][2] = {{79, 5}, {343, 1}, {583, 5}, {40, 1}, {232, 5}, {448, 1}, {640, 5}};
	static const uint pairs[] = {218, 434, 650};
	memset(_tiles, kStreet, sizeof(_tiles));
	for (uint x = 0; x < kColumns; ++x) {
		_tiles[x * kRows] = kSky;
		if (x && x < kColumns - 1)
			stamp(x * kRows + 1, 1, 3, 11);
	}
	for (const auto &corner : corners)
		stamp(corner[0], 1, 4, corner[1]);
	_tiles[2] = _tiles[746] = kSky;
	_tiles[29] = 153;
	_tiles[725] = 141;
	stamp(120, 4, 5, 16);
	stamp(336, 4, 5, 20);
	stamp(552, 4, 5, 16);
	for (const auto &house : houses) {
		const uint pos = house[0];
		const bool left = house[1] == 1;
		stamp(pos + (left ? kRows : 0), 4, 6, house[1]);
		stamp(pos + (left ? 0 : 4 * kRows) + 1, 1, 5, left ? 32 : 41);
		memset(_tiles + pos + 5 * kRows + 4, 0, 2);
	}
	for (uint pos : pairs) {
		_tiles[pos] = 106;
		_tiles[pos + 1] = 79;
	}
	memset(_tiles + kRows * kColumns, kEdge, kRows);
}

void Village::runCommand() {
	_room.banks.select(kUpperWindow, kTextBank);
	if (_room.game.command.flags[kGive]) {
		_room.messages.clear(kGoblinVillage);
		_room.messages.show(kGoblinVillage, kGiveReply);
		_room.game.command.clearFlags();
	} else {
		Commands commands(_room.game, _room.motion, _room.pages, _room.messages, _room.input);
		commands.runShared(_room.banks);
	}
	_room.pages.resetMode();
}

void Village::startGuard() {
	_guardX = 8;
	_guardY = kGuardY;
	_heading = kEast;
	_pose = 0;
	memset(_blocked, 0, sizeof(_blocked));
	_room.motion.otherSlot = kGuardSlot;
}

bool Village::updateGuard() {
	const int cell = guardCell(8);
	const bool outside = _heading == kWest && _guardX >= kScreenWidth - kStride;
	auto pass = [&](int delta) {
		const int pos = cell + delta;
		if (outside || pos >= int(sizeof(_tiles)))
			return false;
		const byte tile = pos < 0 ? _room.banks.view(kMapBase + pos)[0] : _tiles[pos];
		return tile == 0 || tile == kStreet;
	};
	_blocked[kNorth] = !pass(1) || !pass(kRows + 1);
	_blocked[kSouth] = !pass(2) || !pass(kRows + 2);
	_blocked[kWest] = !pass(2 - kRows) && (!pass(1 - kRows) || !pass(-kRows));
	_blocked[kEast] = !pass(2 * kRows + 2) && (!pass(2 * kRows + 1) || !pass(2 * kRows));
	turn(true);
	stepGuard();
	return drawGuard();
}

Scene Village::findExit() {
	static const Control directions[] = {kUp, kRight, kDown, kLeft};
	static const Scene routes[] = {
		kOpening, kBogOfEternalStench, kForest, kStoneFaces, kWiseMansGarden, kWiseMansGarden,
		kForest, kWiseMansGarden, kBogOfEternalStench, kWiseMansGarden, kGoblinCastle
	};
	const Motion &actor = _room.motion;
	_room.game.garden.previous = 0;
	_room.game.garden.clue = ABS(int(actor.x) - _data[kExitCenters + 2]);
	for (uint i = 0; i < kExitCount; ++i) {
		const uint center = kExitCenters + 2 * i;
		const uint limit = kExitLimits + 2 * i;
		if (ABS(int(actor.x) - _data[center]) >= _data[limit] || ABS(int(actor.y) - _data[center + 1]) >= _data[limit + 1])
			continue;
		const byte direction = _data[kExitDirections + i];
		if (direction >= ARRAYSIZE(directions) || !_room.input._controls.held[directions[direction]])
			continue;
		byte &index = _room.game.village.sequence;
		if (i == _data[kSequence] || (_data[kSequence + index] & 15) != i)
			index = 0;
		index = (index + 1) & 15;
		return i < ARRAYSIZE(routes) ? routes[i] : kWiseMansGarden;
	}
	return kOpening;
}

bool Village::enter(const SceneData &data) {
	_room.banks.select(kRoomWindow, kRoomBank);
	_room.banks.select(kUpperWindow, kAssetBank);
	_data = data.room;
	_finished = false;
	_turnTick = 0;
	buildMap();
	_room.pages.selectPages(0, kPatternPage);
	if (_data.size() < kRoomSize || !_room.pages.unpackRuns(data.assets))
		return false;
	byte sourceY = 0;
	for (const auto &tile : kLegend)
		_room.pages.copyStripTile(tile[0], tile[1], sourceY);
	runCommand();
	if (_room.music.available())
		_room.music.playTrack(kVillageTrack);
	else if (!_room.music.playTheme(_room.game.clock, kVillageTheme))
		return false;
	for (byte page = 0; page < 2; ++page) {
		_room.pages.selectPages(page, 1 - page);
		_room.sprites.reset();
		_room.pages.drawTileColumns(tiles(), 1, kRows, 0);
	}
	Motion &actor = _room.motion;
	actor.init(kGoblinVillage);
	actor.y = kStartY;
	startGuard();
	actor.slot = kPlayerSlot;
	_room.pages.fade(_room.input, _data.subspan(actor.odor ? kOdorPalette : kPalette, kPaletteSize));
	return true;
}

void Village::leave() {
	_room.game.rescueEdges.remember(tiles());
	_room.game.forest.entry = _heading;
	_room.game.garden.seedLow = _pose;
	_room.game.garden.seedHigh = _room.game.forest.exit = _blocked[kNorth];
	_room.game.castle.seedLow = _heading;
	_room.game.castle.seedHigh = _guardX;
	_room.game.faces.seedLow = _blocked[kSouth];
	_room.game.faces.seedHigh = _blocked[kWest];
	_room.music.silence(_room.sound);
	_room.pages.fade(_room.input);
	_room.pages.clearRoom(0);
	_finished = true;
}

bool Village::step(byte second, const ControlSample &input) {
	if (_finished)
		return false;
	Adventure &game = _room.game;
	game.clock.sample(second);
	if (game.clock.overrideCode) {
		leave();
		return true;
	}
	_room.input._controls.poll(input);
	turn(false);
	Motion &actor = _room.motion;
	if (!placePlayer(tiles(), actor.slot))
		return false;
	const Scene exit = findExit();
	_room.sprites.publish();
	if (exit != kOpening) {
		game.selector = exit;
		leave();
		return true;
	}
	if (!updateGuard())
		return false;
	if (_room.input._captureEnabled && contact()) {
		if (!drawTrap(actor.x, actor.y))
			return false;
		actor.y += kCaptureDrop;
		game.selector = kCapture;
		game.captureScene = kGoblinVillage;
		game.captureReturn = kKeyCell;
		leave();
	}
	return true;
}

} // namespace MSX2

} // namespace Labyrinth
