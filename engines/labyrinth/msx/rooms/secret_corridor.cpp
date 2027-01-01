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

#include "labyrinth/msx/rooms/secret_corridor.h"

namespace Labyrinth {

namespace MSX2 {

namespace {

enum {
	kRoomBank = 9,
	kAssetBank = 22,
	kTextBank = 12,
	kHallTheme = 2,
	kHallTrack = 8,
	kArtStart = 0x1444,
	kPalette = 0x1a51,
	kOdorPalette = 0x1a71,
	kBoardHall = 1,
	kLastSection = MapPosition::kHallSections - 1,
	kBoardColumn = 79,
	kDoorColumn = 83,
	kBoardLeft = 104,
	kBoardRight = 128,
	kKeyLeft = 160,
	kKeyRight = 208,
	kRevealStep = 10,
	kOpenStep = 3,
	kDoorRow = 11,
	kPassageTile = 7,
	kExitTile = 13,
	kThresholdY = 112,
	kMissingKey = 0xba57,
	kMissingBoard = 0xa16d,
	kSilent = 1
};

const byte kWallPattern[] = {0, 1, 2, 1, 2, 3, 0, 1, 2, 1, 2, 1, 2, 3};
const byte kPassages[][2] = {{25, 67}, {11, 39}, {25, 81}};
const byte kInterior[] = {166, 198, 198, 167};
const byte kLegend[][2] = {
	{152, 48}, {56, 56}, {32, 64}, {144, 80}, {32, 88}, {16, 96}, {136, 104}, {32, 112},
	{152, 120}, {16, 136}, {112, 144}, {136, 152}, {136, 160}, {64, 168}, {24, 176}, {112, 184}, {136, 192}
};

struct Connection {
	byte hall;
	byte half;
	byte nextHall;
	bool fromRight;
};

const Connection kDoors[] = {
	{0, 1, 1, true}, {0, 4, 1, false}, {1, 0, 2, true}, {1, 2, 0, false}, {2, 1, 0, true}, {2, 5, 1, true}
};

} // namespace

void SecretCorridor::wall(uint column, byte base) {
	byte *tiles = _tiles + column * kRows + 2;
	memset(tiles, base, 4);
	for (uint y = 1; y <= 6; ++y)
		tiles[3 + y] = base + y * kColumns;
}

void SecretCorridor::edge(byte *tiles, byte base, byte height) {
	tiles[0] = base;
	tiles[1] = base + kColumns;
	memset(tiles + 2, base + 2 * kColumns, height);
	for (uint y = 0; y < 3; ++y)
		tiles[height + 2 + y] = base + (3 + y) * kColumns;
}

void SecretCorridor::passage(uint column) {
	byte *tiles = _tiles + column * kRows;
	edge(tiles, 4, 7);
	for (uint x = 1; x <= 2; ++x) {
		byte *inner = tiles + x * kRows;
		memset(inner, 6, 4);
		for (uint y = 1; y <= 3; ++y)
			inner[3 + y] = 6 + y * kColumns;
		memset(inner + 7, kPassageTile, 5);
	}
	tiles[kRows + 9] = 134;
	tiles[kRows + 10] = 135;
	edge(tiles + 3 * kRows, 5, 7);
}

void SecretCorridor::buildMap() {
	const uint columns = kSections * kColumns;
	for (uint x = 0; x < columns; ++x) {
		byte *tiles = _tiles + x * kRows;
		tiles[0] = tiles[1] = 196;
		for (uint y = 0; y < 4; ++y)
			tiles[12 + y] = 7 + y * kColumns;
	}
	for (uint x = 0; x < columns + 2; ++x)
		wall(x, kWallPattern[x % ARRAYSIZE(kWallPattern)]);
	for (byte column : kPassages[_state.hall <= 2 ? _state.hall : 0])
		passage(column);
	if (_state.hall == kBoardHall) {
		wall(kBoardColumn, 3);
		wall(kBoardColumn + 1, 0);
	}
	edge(_tiles + 2, 4, 9);
	edge(_tiles + (columns - 1) * kRows + 2, 5, 9);
}

void SecretCorridor::draw() {
	const Bytes section = tiles().subspan(_state.section * kSectionSize, kSectionSize);
	for (int page = 0; page < 2; ++page)
		_room.pages.drawTileColumns(section, 4, kRows, 0);
}

void SecretCorridor::startHall() {
	if (!_room.game.slotReturned) {
		_state.revealed = false;
		_state.keyStep = _state.boardStep = 0;
		_state.section = _state.fromRight ? kLastSection : 0;
	}
	Motion &actor = _room.motion;
	actor.blockRight = _state.fromRight;
	actor.blockLeft = !_state.fromRight;
	for (byte page = 0; page < 2; ++page) {
		_room.pages.selectPages(page, 1 - page);
		_room.sprites.reset();
		_room.pages.drawTileColumns(tiles().subspan(_state.section * kSectionSize), 4, kRows, 0);
	}
	actor.init(kSecretCorridor);
}

void SecretCorridor::doorRow(uint row, byte base) {
	for (uint x = 0; x < 4; ++x)
		_tiles[(kDoorColumn + x) * kRows + row] = base ? base + x : kInterior[x];
}

void SecretCorridor::insertBoard() {
	if (_state.hall != kBoardHall || _state.section != kLastSection ||
			_room.motion.x < kBoardLeft || _room.motion.x >= kBoardRight)
		return;
	if (_state.boardStep >= kRevealStep) {
		for (uint y = 0; y < 6; ++y)
			doorRow(6 + y, 40 + y * kColumns);
		_state.revealed = true;
		draw();
	} else if (!(_state.boardStep++)) {
		wall(kBoardColumn, 1);
		wall(kBoardColumn + 1, 2);
		draw();
	}
}

void SecretCorridor::insertKey() {
	switch (_state.keyStep) {
	case 0:
		if (_state.hall != kBoardHall || _state.section != kLastSection ||
				_room.motion.x < kKeyLeft || _room.motion.x >= kKeyRight)
			return;
		_room.music._psg.playEffect(kOpenDoor);
		doorRow(7, 136);
		doorRow(8, 168);
		doorRow(9, 104);
		doorRow(10, 0);
		doorRow(11, 12);
		break;
	case 1:
		doorRow(7, 104);
		for (uint y = 8; y <= 10; ++y)
			doorRow(y, 0);
		break;
	case 2:
		doorRow(6, 44);
		for (uint y = 7; y <= 10; ++y)
			doorRow(y, 0);
		break;
	default:
		return;
	}
	draw();
	++_state.keyStep;
}

uint16 SecretCorridor::reply() {
	CommandState &command = _room.game.command;
	const byte *flags = command.flags;
	if (flags[kPut] && flags[kKey]) {
		if (!command.stock(kKey))
			return kMissingKey;
		do {
			insertKey();
			if (!_state.keyStep)
				return 0;
		} while (_state.keyStep != kOpenStep);
		--command.stock(kKey);
		return kSilent;
	}
	if (flags[kPut] && flags[kPlank]) {
		if (!command.stock(kPlank))
			return kMissingBoard;
		do {
			insertBoard();
			if (!_state.boardStep)
				return 0;
		} while (!_state.revealed);
		--command.stock(kPlank);
		return kSilent;
	}
	return flags[kHit] && flags[kWall] ? kSilent : 0;
}

void SecretCorridor::runCommand() {
	_room.banks.select(kUpperWindow, kTextBank);
	const uint16 message = reply();
	if (message) {
		if (message != kSilent) {
			_room.messages.clear(kSecretCorridor);
			_room.messages.show(kSecretCorridor, message);
		}
		_room.game.command.clearFlags();
	} else {
		Commands commands(_room.game, _room.motion, _room.pages, _room.messages, _room.input);
		commands.runShared(_room.banks);
	}
	_room.pages.resetMode();
}

bool SecretCorridor::changeHall(uint half) {
	for (const Connection &door : kDoors) {
		if (_state.hall == door.hall && half == door.half) {
			_state.hall = door.nextHall;
			_state.fromRight = door.fromRight;
			buildMap();
			startHall();
			return true;
		}
	}
	return false;
}

void SecretCorridor::steer() {
	const byte *held = _room.input._controls.held;
	Motion &actor = _room.motion;
	const byte previous = _state.section;
	if (held[kUp]) {
		if (actor.y < kThresholdY) {
			const uint offset = _state.section * kSectionSize + actor.x * 2;
			const byte tile = _tiles[offset | kDoorRow];
			if (tile == kExitTile)
				_exit = true;
			else
				_passage = tile == kPassageTile;
			if (_passage && changeHall(offset / (kSectionSize / 2)))
				return;
		}
	} else if (held[kDown]) {
		_passage = false;
	} else if (held[kRight]) {
		if (actor.wrappedRight && _state.section < kLastSection)
			++_state.section;
	} else if (held[kLeft] && actor.wrappedLeft && _state.section) {
		--_state.section;
	}
	if (_exit) {
		_room.game.selector = kUpsideDownRoom;
		leave();
	} else if (previous != _state.section) {
		actor.blockLeft = !_state.section;
		actor.blockRight = _state.section == kLastSection;
		draw();
	}
}

bool SecretCorridor::enter(const SceneData &data) {
	_room.banks.select(kRoomWindow, kRoomBank);
	_room.banks.select(kUpperWindow, kAssetBank);
	buildMap();
	_room.pages.selectPages(0, kPatternPage);
	if (data.room.size() < kOdorPalette + kPaletteSize || data.assets.size() <= kArtStart ||
			!_room.pages.unpackTiles(data.assets.subspan(kArtStart), 0))
		return false;
	byte sourceY = 0;
	for (const auto &tile : kLegend)
		_room.pages.copyStripTile(tile[0], tile[1], sourceY);
	runCommand();
	_room.wheels.reset();
	_passage = _exit = _choosing = _finished = false;
	if (_room.music.available())
		_room.music.playTrack(kHallTrack);
	else if (!_room.music.playTheme(_room.game.clock, kHallTheme))
		return false;
	startHall();
	_room.pages.fade(_room.input, data.room.subspan(_room.motion.odor ? kOdorPalette : kPalette, kPaletteSize));
	return true;
}

void SecretCorridor::leave() {
	_room.game.finale.flash = _state.keyStep;
	_room.game.stairs.lastTarget = _state.fromRight;
	_room.music.silence(_room.sound);
	_room.pages.fade(_room.input);
	_room.pages.clearRoom(0);
	_finished = true;
}

bool SecretCorridor::step(byte second, const ControlSample &input) {
	if (_finished)
		return false;
	Adventure &game = _room.game;
	if (!_choosing) {
		game.clock.sample(second);
		if (game.clock.overrideCode) {
			game.selector = kUpsideDownRoom;
			leave();
			return true;
		}
	}
	Controls &controls = _room.input._controls;
	controls.poll(input);
	Motion &actor = _room.motion;
	_choosing = _room.wheels.update(controls, kSecretCorridor, game.clock.digits[Countdown::kSecondUnits],
								   actor.descending, actor.ascending);
	if (_choosing)
		return true;
	runCommand();
	if (game.slotRequest) {
		leave();
		return true;
	}
	actor.update(kSecretCorridor);
	_room.sprites.publish();
	steer();
	return true;
}

} // namespace MSX2

} // namespace Labyrinth
