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

#include "labyrinth/msx/rooms/passage.h"

namespace Labyrinth {

namespace MSX2 {

namespace {

enum {
	kGuardStream = 0x1003,
	kRepeatColor = 0x11,
	kBrickTop = 0xa0,
	kBrickPair = 0x84,
	kFloor = 0x80,
	kClosedDoor = 14,
	kOpenTiles = 18,
	kWarning = 0x8c,
	kDoorRow = 11,
	kDoorY = 104,
	kMidpoint = 128,
	kHallEdge = 240,
	kWrongDoor = 3,
	kDoorDelay = 3,
	kLastVisit = 4,
	kReverseVisit = 3,
	kSpeechCycles = 4,
	kNobody = 0xa19f,
	kNoAction = 0xa16d,
	kCallReply = 0xa7ca,
	kOffended = 0xa7c2,
	kForgive = 0xa7f5,
	kThanks = 0xa7b6,
	kExplainDoors = 0xa773,
	kExplainSigns = 0xa7e4,
	kLostSigns = 0xa87c,
	kThirdVisit = 0xabd4,
	kLastLine = 0xabe5,
	kDarkness = 0xa8ac,
	kCastle = 0xa8cb,
	kWelcomeBack = 0xa870,
	kGoodbye = 0xa812
};

struct GuardInfo {
	uint face;
	uint door;
	byte left;
	byte right;
	byte greetEnd;
	byte openStart;
	byte openEnd;
	byte forward;
	byte talking;
	uint16 greeting;
};

const GuardInfo kGuardsInfo[] = {
	{0x79, 0xa7, 40, 80, 84, 72, 120, 2, 12, 0xa737},
	{0x179, 0x127, 168, 208, 228, 128, 184, 8, 76, 0xa755}
};

const byte kTrim[] = {0xa2, 0xa3, 0xb2};
const byte kLegend[][2] = {
	{0, 72}, {88, 80}, {120, 88}, {56, 96}, {0, 112}, {104, 120},
	{24, 128}, {136, 144}, {0, 152}, {88, 160}, {120, 168}, {56, 176}
};

} // namespace

void PassageRoom::putBlock(uint start, byte tile, uint width, uint height) {
	for (uint x = 0; x < width; ++x)
		for (uint y = 0; y < height; ++y)
			_tiles[start + x * kRows + y] = tile + x + y * kColumns;
}

void PassageRoom::buildGuards() {
	for (uint x = 0; x < kColumns; ++x) {
		byte *dest = _tiles + x * kRows;
		const byte side = x & 1;
		for (byte tile : kTrim)
			*dest++ = tile;
		*dest++ = kBrickTop + side;
		for (uint pair = 0; pair < 4; ++pair) {
			*dest++ = kBrickPair + side + 2 * pair;
			*dest++ = kBrickPair + side + 2 * pair + kColumns;
		}
		for (uint y = 0; y < 4; ++y)
			*dest++ = kFloor + y;
	}
	for (const GuardInfo &guard : kGuardsInfo) {
		putBlock(guard.face, guard.forward, 2, 4);
		putBlock(guard.door, kClosedDoor, 4, 6);
	}
}

bool PassageRoom::enterGuards(Bytes assets) {
	_entering = _greeted = false;
	_doors[kLeftGuard] = _doors[kRightGuard] = kUnknown;
	_room.motion.blockRight = _room.motion.blockLeft = true;
	buildGuards();
	Pages &pages = _room.pages;
	pages.selectPages(0, kPatternPage);
	uint pos = kGuardStream;
	uint dest = 0;
	while (pos < assets.size() && assets[pos]) {
		const byte value = assets[pos++];
		uint count = 1;
		if (value == kRepeatColor) {
			if (pos + 2 > assets.size())
				return false;
			count = assets.getUint16LEAt(pos);
			pos += 2;
		}
		if (!count || count > kPageSize - dest)
			return false;
		memset(pages.active() + dest, value, count);
		dest += count;
	}
	if (pos == assets.size())
		return false;
	byte sourceY = 0;
	for (const auto &tile : kLegend)
		pages.copyStripTile(tile[0], tile[1], sourceY);
	return true;
}

void PassageRoom::visitGuards() {
	GuardState &state = _room.game.guards;
	if (state.visits >= kLastVisit)
		return;
	if (state.visits && state.sawSigns)
		_room.game.corridors.signs = false;
	else if (_room.game.corridors.signs)
		state.sawSigns = true;
	++state.visits;
}

void PassageRoom::turnGuard(Guard guard) {
	const GuardInfo &info = kGuardsInfo[guard];
	const byte x = _room.motion.x;
	const byte tile = info.forward + (x < info.left ? -2 : x >= info.right ? 2 : 0);
	putBlock(info.face, tile, 2, 4);
	for (byte page = 0; page < 2; ++page)
		_room.pages.copyArea({kPatternPage, page, byte(tile * 8), 0, byte(info.face / kRows * 8),
							  104, 16, 32, kPackedCopy});
}

void PassageRoom::animateGuard(Guard guard) {
	const GuardInfo &info = kGuardsInfo[guard];
	for (uint i = 0; i < kSpeechCycles; ++i) {
		putBlock(info.face, info.talking, 2, 2);
		draw();
		putBlock(info.face, info.forward, 2, 2);
		draw();
	}
	_room.pages.resetMode();
}

bool PassageRoom::randomBit() {
	CorridorState &hall = _room.game.corridors;
	const byte next = _source.readRefresh() + hall.entrySide + hall.doorDepth;
	hall.entrySide = hall.doorDepth;
	hall.doorDepth = next;
	return next & 1;
}

void PassageRoom::openDoor() {
	const byte x = _room.motion.x;
	const Guard guard = x < kMidpoint ? kLeftGuard : kRightGuard;
	const GuardInfo &info = kGuardsInfo[guard];
	if (x < info.openStart || x >= info.openEnd || _doors[guard] == kDisabled)
		return;
	if (_doors[guard] == kUnknown) {
		const bool leftDanger = randomBit();
		_doors[kLeftGuard] = leftDanger ? kDanger : kSafe;
		_doors[kRightGuard] = leftDanger ? kSafe : kDanger;
	}
	const uint start = info.door + kRows;
	if (_room.game.corridors.signs) {
		putBlock(start, kOpenTiles, 2, 5);
		if (_doors[guard] == kDanger)
			putBlock(start + 2, kWarning, 2, 2);
	} else {
		for (uint col = 0; col < 2; ++col) {
			byte *dest = _tiles + start + col * kRows;
			dest[0] = kOpenTiles + col;
			memset(dest + 1, kOpenTiles + col + kColumns, 4);
		}
	}
	draw();
	draw();
}

bool PassageRoom::guardExit() {
	const Motion &actor = _room.motion;
	Adventure &game = _room.game;
	if (_room.input._controls.held[kUp]) {
		const byte tile = _tiles[(2 * actor.x) | kDoorRow];
		_entering = actor.y == kDoorY && (tile == kWarning + kColumns ||
					tile == kOpenTiles + 4 * kColumns || tile == kOpenTiles + kColumns);
	}
	if (!actor.x || actor.x == kHallEdge) {
		game.selector = kBrickHallway;
		return true;
	}
	if (!_entering)
		return false;
	if (_doors[actor.x < kMidpoint ? kLeftGuard : kRightGuard] == kSafe) {
		game.stone.fallSound = true;
		game.selector = kHelpingHands;
	} else {
		game.clock.overrideCode = kWrongDoor;
	}
	handleCommand();
	_room.input.delayOuter(kDoorDelay);
	return true;
}

void PassageRoom::speakGuard(uint16 message) {
	say(message);
	animateGuard(_room.game.command.flags[kAlph] ? kLeftGuard : kRightGuard);
}

void PassageRoom::askGuard() {
	const GuardState &state = _room.game.guards;
	if (_doors[kLeftGuard] == kUnknown) {
		speakGuard(kExplainDoors);
		_room.input.waitOrSkip();
		if (_room.game.corridors.signs || !state.sawSigns) {
			speakGuard(kExplainSigns);
		} else {
			speakGuard(kLostSigns);
			if (state.visits >= kReverseVisit) {
				_room.input.waitOrSkip();
				speakGuard(state.visits == kReverseVisit ? kThirdVisit : kLastLine);
			}
		}
		return;
	}
	const Guard guard = _room.game.command.flags[kAlph] ? kLeftGuard : kRightGuard;
	const bool danger = _doors[guard] == kDanger;
	const bool dark = state.visits >= kLastVisit ? randomBit() : danger != (state.visits == kReverseVisit);
	speakGuard(dark ? kDarkness : kCastle);
}

bool PassageRoom::guardCommand() {
	Adventure &game = _room.game;
	const byte *flags = game.command.flags;
	const bool named = flags[kAlph] || flags[kRalph];
	GuardState &state = game.guards;
	if (flags[kOpen] && flags[kDoor]) {
		openDoor();
	} else if (flags[kCall]) {
		if (named)
			speakGuard(kCallReply);
		else
			say(kNoAction);
	} else if (flags[kHit] || flags[kInsult]) {
		if (named)
			state.anger = 2;
		say(named ? kOffended : kNobody);
	} else if (flags[kPraise]) {
		if (state.anger) {
			--state.anger;
			say(kForgive);
		} else {
			say(kThanks);
		}
	} else if (flags[kAsk]) {
		if (named)
			askGuard();
		else
			say(kNobody);
	} else {
		const byte x = _room.motion.x;
		const Guard guard = x < kMidpoint ? kLeftGuard : kRightGuard;
		const GuardInfo &info = kGuardsInfo[guard];
		if (!_greeted && x >= info.left && x < info.greetEnd) {
			_greeted = true;
			animateGuard(guard);
			if (state.visits == 1) {
				say(info.greeting);
				animateGuard(guard);
				say(kLastLine);
			} else {
				say(kWelcomeBack);
			}
		} else if (_entering && !game.clock.overrideCode) {
			animateGuard(guard);
			say(kGoodbye);
		} else {
			return false;
		}
	}
	return true;
}

} // namespace MSX2

} // namespace Labyrinth
