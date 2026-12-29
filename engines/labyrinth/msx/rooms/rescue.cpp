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

#include "labyrinth/msx/rooms/rescue.h"

namespace Labyrinth {

namespace MSX2 {

namespace {

enum {
	kRoomBank = 6,
	kRoomSize = 8192,
	kAssetBank = 20,
	kTextBank = 12,
	kRescueTheme = 9,
	kRescueTrack = 3,
	kPalette = 0x110a,
	kOdorPalette = 0x112a,
	kArtStart = 0x15de,
	kHiddenTrap = 0x116a,
	kFloor = 0xa9,
	kSolidWall = 0x29,
	kWallTop = 7,
	kPost = 0x49,
	kPath = 0xc9,
	kTrapTile = 0x68,
	kTrapStride = 32,
	kOpenTrap = 3,
	kFallEnd = 16,
	kHidden = 239,
	kStartY = 152,
	kBottom = 160,
	kUpperSeam = 136,
	kLowerSeam = 88,
	kShift = kUpperSeam - kLowerSeam,
	kAskLudo = 0xb41f,
	kHitLudo = 0xb431,
	kCannotCut = 0xb40d,
	kCutRope = 0xb44d,
	kLudoReply = 0xb457
};

const PatrolLayout kRescueLayout = {
	20, 0x1458, 240, 0x1312, 15, 0x1302, 0x1586, 0x1946, 0x1b26, 0x1e26, 0x114a
};

const byte kLegend[][2] = {
	{120, 48}, {32, 56}, {136, 64}, {32, 72}, {144, 80}, {0, 88},
	{16, 96}, {160, 104}, {152, 112}, {64, 120}, {112, 128}, {104, 136},
	{112, 152}, {40, 160}, {88, 176}, {160, 184}, {24, 192}, {112, 200}
};

struct Trap {
	uint offset[2];
	uint left;
	uint right;
	uint playerTop;
	uint playerEnd;
	bool lower;
	uint guardTop[2];
	uint guardEnd[2];
};

const Trap kTraps[] = {
	{{88, 82}, 24, 60, 64, 84, false, {64, 0}, {84, 36}},
	{{58, 52}, 8, 48, 96, 116, true, {144, 96}, {160, 116}},
	{{158, 152}, 48, 84, 96, 116, true, {144, 96}, {160, 116}},
	{{483, 0}, 184, 220, 24, 44, false, {24, 0}, {44, 0}},
	{{493, 487}, 184, 220, 104, 256, false, {104, 56}, {124, 76}},
	{{0, 497}, 184, 220, 136, 168, true, {0, 136}, {0, 256}}
};

} // namespace

static bool guardPasses(byte tile) {
	return tile == kFloor || tile == kPath || tile == kTrapTile || tile == kTrapTile + kTrapStride ||
		   tile == kTrapTile + 2 * kTrapStride || tile == kTrapTile + 3 * kTrapStride;
}

void RescueEdges::remember(Bytes tiles) {
	for (uint section = 0; section < ARRAYSIZE(open); ++section) {
		const uint start = section * kSectionStride + kTileCount;
		for (uint i = 0; i < kMargin && start + i < tiles.size(); ++i)
			open[section][i] = guardPasses(tiles[start + i]);
	}
}

bool RescueEdges::allows(bool lower, int offset) const {
	return offset >= 0 && offset < kMargin && open[lower][offset];
}

Rescue::Rescue(RoomServices &room, RefreshSource &source) :
	Patrol(room, source, kRescueLayout, room.game.garden.previous, room.game.garden.clue) {}

void Rescue::buildMap(bool lower) {
	byte *map = _tiles[lower];
	memset(map, kFloor, kMapSize);
	auto column = [&](uint pos, uint height, byte tile) {
		for (uint y = 0; y < height; ++y)
			map[pos + y] = tile + kColumns * y;
	};
	auto wall = [&](uint pos, uint length, uint height, bool end) {
		const byte middle = kWallTop + (3 - height) * kColumns;
		for (uint x = 0; x <= length; ++x)
			column(pos + x * kRows, height, middle + (end && x == length) - (!end && !x));
	};
	if (lower) {
		wall(564, 3, 3, false);
		wall(4, 1, 3, false);
		memset(map + 20, kSolidWall, 14);
		memset(map + 130, kSolidWall, 4);
		memset(map + 225, kSolidWall, 5);
		memset(map + 460, kSolidWall, 4);
		memset(map + 605, kSolidWall, 15);
		memset(map + 475, kSolidWall, 4);
		wall(14, 1, 3, false);
		wall(84, 6, 3, false);
		wall(229, 16, 3, false);
		wall(234, 6, 3, false);
		wall(40, 1, 2, true);
		wall(120, 16, 2, false);
		wall(560, 3, 2, false);
		wall(494, 3, 3, true);
		wall(54, 1, 3, true);
		wall(354, 1, 3, true);
		wall(529, 1, 3, true);
		wall(89, 1, 3, false);
		for (uint x = 0; x < 6; ++x)
			column(300 + x * kRows, 7, x);
		column(134, 3, kPost);
		column(464, 3, kPost);
		for (uint i = 0; i < kTrapCount; ++i)
			paintTrap(i);
		memset(map + 81, kPath, 1);
		memset(map + 42, kPath, 10);
		memset(map + 96, kPath, 1);
		memset(map + 151, kPath, 1);
		memset(map + 154, kPath, 3);
		memset(map + 246, kPath, 3);
		memset(map + 481, kPath, 6);
		memset(map + 396, kPath, 1);
		memset(map + 571, kPath, 1);
		memset(map + 576, kPath, 1);
		memset(map + 627, kPath, 12);
		for (uint x = 0; x < kColumns; ++x)
			map[x * kRows + kRows - 1] = kWallTop;
		map[24] = 0xc6;
		map[34] = 0xa6;
		map[129] = 0x67;
		map[224] = 0x67;
		map[229] = 0x86;
		map[474] = 0x66;
		map[479] = 0xa6;
		map[604] = 0xa7;
		map[619] = 0xa6;
	} else {
		wall(570, 3, 3, false);
		wall(10, 1, 3, false);
		memset(map + 20, kSolidWall, 20);
		memset(map + 136, kSolidWall, 4);
		memset(map + 230, kSolidWall, 5);
		memset(map + 466, kSolidWall, 4);
		memset(map + 600, kSolidWall, 5);
		memset(map + 611, kSolidWall, 9);
		wall(80, 14, 3, false);
		wall(420, 6, 3, false);
		wall(125, 16, 3, false);
		wall(565, 3, 3, false);
		wall(90, 6, 3, false);
		wall(235, 15, 3, false);
		wall(95, 1, 3, false);
		wall(45, 1, 3, true);
		wall(340, 1, 3, true);
		wall(520, 1, 3, true);
		wall(535, 1, 3, true);
		for (uint x = 0; x < 6; ++x)
			column(306 + x * kRows, 7, x);
		column(470, 3, kPost);
		for (uint i = 0; i < kTrapCount; ++i)
			paintTrap(i);
		memset(map + 40, kPath, 5);
		memset(map + 87, kPath, 1);
		memset(map + 48, kPath, 10);
		memset(map + 157, kPath, 1);
		memset(map + 252, kPath, 3);
		memset(map + 382, kPath, 1);
		memset(map + 487, kPath, 6);
		memset(map + 562, kPath, 1);
		memset(map + 577, kPath, 1);
		memset(map + 620, kPath, 5);
		memset(map + 633, kPath, 7);
		map[25] = 0xc7;
		map[30] = 0xc6;
		map[135] = 0x67;
		map[230] = 0x67;
		map[235] = 0x86;
		map[465] = 0x67;
		map[605] = 0xa6;
		map[610] = 0xa7;
	}
}

void Rescue::draw() {
	for (uint page = 0; page < 2; ++page)
		_room.pages.drawTileColumns(tiles(_lower), 2, kRows, 0);
}

void Rescue::paintTrap(uint trap) {
	const byte tile = kTrapTile + _stage[trap] * kColumns;
	for (uint section = 0; section < 2; ++section) {
		const uint pos = kTraps[trap].offset[section];
		if (pos) {
			for (uint x = 0; x < 4; ++x)
				memset(_tiles[section] + pos + x * kRows, tile, 2);
		}
	}
}

void Rescue::releaseTrap(bool guard) {
	for (uint i = 0; i < kTrapCount; ++i) {
		if (!_latched[guard][i] || (!guard && kTraps[i].lower != _lower))
			continue;
		if (!guard || _stage[i] >= kOpenTrap) {
			_stage[i] = (_stage[i] + 1) & 3;
			paintTrap(i);
			if (!kTraps[i].offset[_lower])
				return;
			draw();
		}
		_latched[guard][i] = false;
		return;
	}
}

void Rescue::checkTraps(bool guard) {
	const byte x = guard ? _guardX : _room.motion.x;
	const byte y = guard ? _guardY : _room.motion.y;
	for (uint i = 0; i < kTrapCount; ++i) {
		const Trap &trap = kTraps[i];
		if (x < trap.left || x >= trap.right)
			continue;
		if (guard ? y < trap.guardTop[_lower] || y >= trap.guardEnd[_lower] :
				trap.lower != _lower || y < trap.playerTop || y >= trap.playerEnd)
			continue;
		_latched[guard][i] = true;
		if (_stage[i] == kOpenTrap) {
			if (!guard)
				_caught = true;
			else if (!_fall)
				_fall = 1;
		}
		return;
	}
	releaseTrap(guard);
}

bool Rescue::updatePlayer() {
	return placePlayer(tiles(_lower), 0);
}

void Rescue::startGuard(bool second) {
	memset(_blocked, 0, sizeof(_blocked));
	_pose = _fall = 0;
	if (second) {
		_second = kActive;
		_guardX = 240;
		_guardY = _lower ? 32 : 80;
		_heading = kWest;
	} else {
		_first = kActive;
		_second = kWaiting;
		_guardX = 0;
		_guardY = kStartY;
		_heading = kEast;
	}
}

void Rescue::scanWalls(bool lower) {
	if (_guardY < 24) {
		_blocked[kNorth] = _blocked[kWest] = _blocked[kEast] = true;
		_blocked[kSouth] = false;
		return;
	}
	const int cell = guardCell(kTop);
	const bool pastLast = _heading == kWest && _guardX >= kScreenWidth - kStride;
	auto pass = [&](int delta) {
		const int pos = cell + delta;
		if (pastLast) {
			const int offset = pos - kMapSize;
			if (!lower)
				return offset < 0 ? _room.game.rescueEdges.allows(false, RescueEdges::kMargin + offset) :
									guardPasses(_tiles[true][offset]);
			static const int kOpenRomOffsets[] = {-19, -17, -15, -9, 40, 60};
			for (int probe : kOpenRomOffsets)
				if (offset == probe)
					return true;
			return false;
		}
		if (pos >= kMapSize)
			return _room.game.rescueEdges.allows(lower, pos - kMapSize);
		return pos >= 0 && guardPasses(_tiles[lower][pos]);
	};
	_blocked[kNorth] = !pass(1) || !pass(kRows + 1);
	_blocked[kSouth] = _guardY >= kBottom || !pass(2) || !pass(kRows + 2);
	_blocked[kWest] = _guardX < 20 || (!pass(2 - kRows) && (!pass(1 - kRows) || !pass(-kRows)));
	_blocked[kEast] = !pass(2 * kRows + 2) && (!pass(2 * kRows + 1) || !pass(2 * kRows));
}

void Rescue::moveGuard(bool lower) {
	scanWalls(lower);
	turn(true);
	if (lower && _guardX == 96 && _guardY == 80)
		_guardY -= 16;
	stepGuard();
}

bool Rescue::hideGuard() {
	const byte y = _guardY;
	_guardY = kHidden;
	if (!drawGuard())
		return false;
	if (_first != kFallen || (_second != kWaiting && _second != kFallen))
		_guardY = y;
	return true;
}

bool Rescue::updateGuard() {
	if (_fall) {
		if (_fall == 1) {
			if (!drawTrap(_guardX, _guardY))
				return false;
			(_first == kFallen ? _second : _first) = kFallen;
		}
		if (++_fall < kFallEnd) {
			++_guardY;
			return drawGuard();
		}
		_fall = 0;
		if (!hideGuard() || !drawTrap(_guardX, _data[kHiddenTrap]))
			return false;
		releaseTrap(true);
		return true;
	}
	GuardState &guard = _first == kFallen ? _second : _first;
	if (guard == kWaiting) {
		startGuard(true);
	} else if (guard == kOutside) {
		const int offset = _lower ? kShift : -kShift;
		_guardY += offset;
		moveGuard(!_lower);
		_guardY -= offset;
		if (_guardY < kBottom && (!_lower || _guardY >= kTop))
			guard = kActive;
	} else if (guard == kActive) {
		moveGuard(_lower);
		return drawGuard();
	}
	return true;
}

bool Rescue::scroll() {
	const byte *held = _room.input._controls.held;
	Motion &actor = _room.motion;
	if (_lower ? actor.y != kLowerSeam || held[kUp] != Controls::kHeld : actor.y != kUpperSeam || held[kDown] != Controls::kHeld)
		return true;
	_lower = !_lower;
	const bool borrow = _guardY < kShift;
	_guardY += _lower ? -kShift : kShift;
	const bool outside = _lower ? borrow || _guardY < kTop : _guardY >= kBottom;
	const byte y = _guardY;
	if (outside) {
		if (_first == kActive)
			_first = kOutside;
		else if (_second == kActive)
			_second = kOutside;
		if (!hideGuard())
			return false;
	} else {
		_guardY = kHidden;
		if (!drawGuard())
			return false;
		if (_first == kOutside)
			_first = kActive;
		if (_second == kOutside)
			_second = kActive;
	}
	actor.y = kHidden;
	if (!updatePlayer())
		return false;
	_room.sprites.publish();
	draw();
	actor.y = _lower ? kLowerSeam : kUpperSeam;
	if (!outside)
		_guardY = y;
	if (_first == kFallen || _second == kFallen) {
		if (outside)
			_fall = kFallEnd;
		else if (_fall)
			return drawTrap(_guardX, y);
	}
	return true;
}

void Rescue::say(uint16 message) {
	_room.messages.clear(kPersecutionOfLudo);
	_room.messages.show(kPersecutionOfLudo, message);
}

void Rescue::runCommand() {
	_room.banks.select(kUpperWindow, kTextBank);
	Adventure &game = _room.game;
	const Motion &actor = _room.motion;
	const byte *flags = game.command.flags;
	const bool inReach = actor.x >= 104 && actor.x <= 136 && actor.y >= 80 && actor.y <= 128;
	if (flags[kLudo] && (flags[kAsk] || flags[kHit]) && inReach) {
		say(flags[kAsk] ? kAskLudo : kHitLudo);
		game.command.clearFlags();
	} else if (flags[kUse] && flags[kScissors] && !(flags[kLudo] && (flags[kAsk] || flags[kHit]))) {
		if (inReach && _first == kFallen && _second == kFallen) {
			_rescued = game.rescuedLudo = true;
			say(kCutRope);
			_room.input.waitOrSkip();
			say(kLudoReply);
			_room.input.waitOrSkip();
		} else {
			say(kCannotCut);
		}
		game.command.clearFlags();
	} else {
		Commands commands(game, _room.motion, _room.pages, _room.messages, _room.input);
		commands.runShared(_room.banks);
	}
	_room.pages.resetMode();
}

bool Rescue::enter(const SceneData &data) {
	_room.banks.select(kRoomWindow, kRoomBank);
	_room.banks.select(kUpperWindow, kAssetBank);
	Motion &actor = _room.motion;
	_data = data.room;
	if (_data.size() < kRoomSize || data.assets.size() <= kArtStart)
		return false;
	memset(_stage, 0, sizeof(_stage));
	buildMap(false);
	buildMap(true);
	_room.pages.selectPages(0, kPatternPage);
	if (!_room.pages.unpackRuns(data.assets.subspan(kArtStart)))
		return false;
	byte sourceY = 0;
	for (const auto &tile : kLegend)
		_room.pages.copyStripTile(tile[0], tile[1], sourceY);
	runCommand();
	_room.wheels.reset();
	_rescued = _caught = _choosing = _finished = false;
	_lower = true;
	_turnTick = 0;
	memset(_latched, 0, sizeof(_latched));
	if (_room.music.available())
		_room.music.playTrack(kRescueTrack);
	else if (!_room.music.playTheme(_room.game.clock, kRescueTheme))
		return false;
	for (byte page = 0; page < 2; ++page) {
		_room.pages.selectPages(page, 1 - page);
		_room.sprites.reset();
		draw();
	}
	actor.init(kPersecutionOfLudo);
	actor.y = kStartY;
	startGuard(false);
	_room.pages.resetMode();
	_room.pages.fade(_room.input, data.room.subspan(actor.odor ? kOdorPalette : kPalette, kPaletteSize));
	return true;
}

void Rescue::leave() {
	Adventure &game = _room.game;
	game.forest.entry = _lower;
	game.garden.seedLow = _latched[false][2];
	game.garden.seedHigh = game.forest.exit = _latched[false][3];
	game.secret.fromRight = _caught;
	_room.music.silence(_room.sound);
	_room.pages.fade(_room.input);
	_room.pages.clearRoom(0);
	_finished = true;
}

bool Rescue::step(byte second, const ControlSample &input) {
	if (_finished)
		return false;
	Adventure &game = _room.game;
	if (!_choosing) {
		game.clock.sample(second);
		if (game.clock.overrideCode) {
			leave();
			return true;
		}
	}
	Controls &controls = _room.input._controls;
	controls.poll(input);
	Motion &actor = _room.motion;
	_choosing = _room.wheels.update(controls, kPersecutionOfLudo, game.clock.digits[Countdown::kSecondUnits],
								   actor.descending, actor.ascending);
	if (_choosing)
		return true;
	runCommand();
	if (game.slotRequest) {
		leave();
		return true;
	}
	turn(false);
	checkTraps(false);
	checkTraps(true);
	if (!scroll() || !updatePlayer() || !updateGuard())
		return false;
	_room.sprites.publish();
	if (_room.input._captureEnabled && contact())
		_caught = true;
	if (_rescued || _caught) {
		game.selector = _rescued ? kBogOfEternalStench : kCapture;
		if (!_rescued) {
			game.captureReturn = 1;
			game.captureScene = kPersecutionOfLudo;
			_caught = false;
		}
		leave();
	}
	return true;
}

} // namespace MSX2

} // namespace Labyrinth
