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

#include "labyrinth/msx/rooms/stone_corridor.h"

namespace Labyrinth {

namespace MSX2 {

namespace {

enum {
	kRoomBank = 3,
	kFirstMapPage = 0xc0,
	kAssetBank = 23,
	kTextBank = 12,
	kGoblinBank = 15,
	kHallPalette = 0xc03,
	kFallFrames = 0xe72,
	kHallTrack = 1,
	kHallTheme = 11,
	kGuardSection = 2,
	kGoblinX = 72,
	kGoblinY = 104,
	kGoblinReach = 16,
	kSleepFrame = 9,
	kGoblinSlot = 24,
	kGoblinPatterns = 0xada0,
	kGoblinColors = 0xb160,
	kFirstBit = 8,
	kFirstMarker = 0x5610,
	kLastMarker = 0x5670,
	kPlayerColor = 0x33,
	kMarkerTop = 0x5580,
	kMarkerBottom = 0x5680,
	kTrack = 0x70,
	kClosedMark = 0x90,
	kOpenMark = 0xb0,
	kLeftEdge = 0x8e,
	kRightEdge = 0x8f,
	kFirstBrick = 14,
	kGround = 11,
	kFloor = 13,
	kBase = 80,
	kDoorRow = 11,
	kStairRow = 12,
	kStairFace = 78,
	kStairBase = 110,
	kOpenInset = 38,
	kFixedInset = 42,
	kLeftDoor = 0xc2,
	kRightDoor = 0xc3,
	kOpenTile = 0xc7,
	kPassageTile = 0xcb,
	kLeftOffset = 0x1b,
	kRightOffset = 0x2b,
	kDoorY = 104,
	kApproach = 112,
	kPickupY = 120,
	kPickupStart = 0x50,
	kPickupEnd = 0xa0,
	kScissorsEnd = 0xa8,
	kItemRow = 0x8e,
	kDoorOpened = 1,
	kGuarded = 0xadde,
	kDoorTooFar = 0xa4d7,
	kNoAction = 0xa16d,
	kGuardReply = 0xa719,
	kGuardAttacks = 0xadf5,
	kGivePeach = 0xad76,
	kEatPeach = 0xad8e,
	kGuardAsleep = 0xad9c,
	kFoundHelmet = 0xadb1
};

struct HallPlan {
	uint doors[4];
	uint passages[4];
	uint stairs;
	byte marks[4];
	byte exits[4];
};

const HallPlan kPlans[] = {
	{{0xa5, 0x265, 0x465, 0x665}, {0x165, 0x325, 0x525, 0x725}, 0x40, {3, 10, 18, 26}, {6, 13, 21, 29}},
	{{0xa5, 0x2a5, 0x465, 0x6a5}, {0x165, 0x365, 0x535, 0x725}, 0x5b0, {3, 11, 18, 27}, {6, 14, 21, 29}}
};

struct Pickup {
	WheelWord word;
	byte section;
	bool inner;
	byte image;
	uint16 marker;
	byte color;
	uint16 message;
};

const Pickup kPickups[] = {
	{kPeach, 2, false, 6, 0x5649, 0x77, 0xa643},
	{kStone, 1, false, 8, 0x5629, 0x66, 0xa604},
	{kScissors, 3, true, 9, 0x5669, 0x44, 0xad5f},
	{kCrystalBall, 0, true, 7, 0x5609, 0x55, 0xa65f}
};

struct Route {
	bool inner;
	bool right;
};

const Route kRoutes[][8] = {
	{{false, true}, {true, true}, {true, true}, {true, true}, {true, true}, {true, true}, {true, false}, {false, false}},
	{{true, true}, {true, true}, {false, true}, {true, true}, {false, false}, {true, false}, {true, false}, {true, true}}
};

const byte kLegend[][2] = {
	{152, 56}, {56, 64}, {32, 72}, {144, 88}, {152, 96}, {112, 104}, {104, 112}, {32, 120},
	{16, 136}, {112, 144}, {136, 152}, {136, 160}, {64, 168}, {24, 176}, {112, 184}, {136, 192}
};

} // namespace

void StoneCorridor::stampDoor(int start, Door door) {
	for (int x = 0; x < 6; ++x) {
		for (int y = 0; y < 7; ++y) {
			const int offset = start + x * kRows + y;
			if (offset < 0 || uint(offset) >= sizeof(_tiles))
				continue;
			if (door != kClosed && x > 0 && x < 5 && y > 0)
				_tiles[offset] = (door == kFixed ? kFixedInset : kOpenInset) + x - 1 + (y - 1) * kColumns;
			else
				_tiles[offset] = x + y * kColumns;
		}
	}
}

void StoneCorridor::buildHall() {
	const HallPlan &plan = kPlans[_state.inner];
	memset(_strip, kTrack, sizeof(_strip));
	for (uint x = 0; x < kSections * kColumns; ++x) {
		byte *column = _tiles + x * kRows;
		if (x < 2 || x >= kSections * kColumns - 2) {
			const byte edge = x < 2 ? kLeftEdge : kRightEdge;
			const uint height = !x || x == kSections * kColumns - 1 ? 14 : 12;
			memset(column, edge, height);
			column[height] = edge + kColumns;
			column[height + 1] = edge + 2 * kColumns;
			if (height == 14)
				continue;
		} else {
			for (uint pair = 0; pair < 6; ++pair) {
				const byte tile = kFirstBrick + (x - 1 + pair) % 3;
				column[pair * 2] = tile;
				column[pair * 2 + 1] = tile + kColumns;
			}
			column[12] = kGround;
			column[13] = kGround + 1;
		}
		column[14] = kFloor;
		column[15] = kBase;
	}
	for (uint i = 0; i < kSections; ++i) {
		const bool open = _state.doors[_state.inner] & (kFirstBit >> i);
		stampDoor(plan.doors[i], open ? kOpened : kClosed);
		stampDoor(plan.passages[i], kFixed);
		_strip[plan.marks[i]] = open ? kOpenMark : kClosedMark;
		_strip[plan.exits[i]] = kOpenMark;
	}
	for (uint i = 0; i < 2; ++i) {
		byte *stairs = _tiles + plan.stairs + i * kRows;
		memset(stairs, kStairFace + i, kStairRow);
		stairs[kStairRow] = kStairBase + i;
	}
	for (uint i = 0; i < ARRAYSIZE(kPickups); ++i) {
		const Pickup &item = kPickups[i];
		if (item.inner != _state.inner || _state.pickup[i])
			continue;
		const uint offset = item.section * kSectionSize + kItemRow;
		_tiles[offset] = item.image;
		if (item.word == kScissors)
			_tiles[offset + kRows] = item.image + 1;
	}
}

void StoneCorridor::drawPages() {
	for (uint i = 0; i < 2; ++i)
		_room.pages.drawTileColumns(tiles().subspan(_section * kSectionSize, kSectionSize), 4, kRows, 0);
}

void StoneCorridor::drawStrip() {
	_room.pages.drawTileColumns(strip(), 21, 1, 0);
}

void StoneCorridor::startHall() {
	_changeHall = false;
	if (!_room.game.slotReturned) {
		_section = _state.fromRight ? kSections - 1 : 0;
		_marker = _state.fromRight ? kLastMarker : kFirstMarker;
	}
	_room.motion.blockRight = _state.fromRight;
	_room.motion.blockLeft = !_state.fromRight;
	_room.game.corridors.entrySide = 0;
	_room.game.corridors.doorDepth = kFirstMapPage + 2 * _section;
	_room.pages.selectPages(0, 1);
	_room.sprites.reset();
	drawStrip();
	_room.pages.selectPages(1, 0);
	_room.sprites.reset();
	drawPages();
	drawStrip();
	_room.motion.init(kStoneCorridor);
	_room.pages.resetMode();
}

void StoneCorridor::mark(uint16 address, byte color) {
	for (uint page = 0; page < 2; ++page)
		_room.pages.page(page)[address] = color;
	_room.pages.setActive(0);
}

void StoneCorridor::drawMarkers() {
	mark(_marker, kPlayerColor);
	for (uint i = 0; i < ARRAYSIZE(kPickups); ++i) {
		const Pickup &item = kPickups[i];
		if (item.inner == _state.inner && !_state.pickup[i])
			mark(item.marker, item.color);
	}
}

void StoneCorridor::shift(int delta) {
	mark(_marker, kDarkPair);
	_marker += delta;
}

void StoneCorridor::moveAcross(bool right) {
	Motion &actor = _room.motion;
	const int delta = right ? 1 : -1;
	if (right ? actor.wrappedRight && _section < kSections - 1 : actor.wrappedLeft && _section) {
		_section += delta;
		_redraw = true;
		actor.blockRight = _section == kSections - 1;
		actor.blockLeft = _section == 0;
		shift(delta);
	}
	if (actor.canClimb)
		return;
	const byte x = _marker & (kRowBytes - 1);
	if (right ? actor.blockRight && x == kRowBytes - 1 : actor.blockLeft && x < 2)
		return;
	shift(delta);
}

uint StoneCorridor::column() const {
	return _section * kSectionSize + 2 * _room.motion.x;
}

bool StoneCorridor::testDoor() {
	const byte tile = _tiles[column() | kDoorRow];
	if (tile == kOpenTile || tile == kPassageTile)
		return true;
	if (tile != kLeftDoor && tile != kRightDoor)
		return false;
	_state.doorOffset = tile == kLeftDoor ? kLeftOffset : kRightOffset;
	return _room.motion.y == kDoorY;
}

void StoneCorridor::followDoor() {
	const uint slot = column() / (kSectionSize / 2);
	if (!(slot & 1) && !(_state.doors[_state.inner] & (kFirstBit >> _section))) {
		_changeHall = false;
		return;
	}
	const Route &route = kRoutes[_state.inner][slot];
	if (_state.inner && slot == 1)
		_exit = kFirstHedge;
	_state.inner = route.inner;
	_state.fromRight = route.right;
	_room.game.forest.exit = route.right;
	_changeHall = true;
}

void StoneCorridor::steer() {
	const byte *held = _room.input._controls.held;
	if (held[kUp]) {
		if (_marker >= kMarkerTop)
			shift(-kRowBytes);
	} else if (held[kDown] && _marker < kMarkerBottom) {
		shift(kRowBytes);
	}
	if (held[kRight] || held[kLeft])
		moveAcross(held[kRight]);
	else if (held[kUp] && _room.motion.y < kApproach && testDoor())
		followDoor();
}

void StoneCorridor::checkAscent() {
	Motion &actor = _room.motion;
	if (!actor.canClimb) {
		if (actor.y < kApproach && _room.input._controls.held[kUp] && _tiles[column() | kStairRow] == kStairBase)
			actor.canClimb = true;
	} else if (actor.atPeak) {
		if (_state.inner)
			_exit = kHelpingHands;
		_state.inner = !_state.inner;
		_state.fromRight = _state.inner;
		_changeHall = true;
	}
}

uint16 StoneCorridor::openDoor() {
	if (_state.inner && _section == kGuardSection)
		return kGuarded;
	if (!testDoor())
		return kDoorTooFar;
	stampDoor(int(column()) - _state.doorOffset, kOpened);
	drawPages();
	_room.music._psg.playEffect(kOpenDoor);
	_state.doors[_state.inner] |= kFirstBit >> _section;
	_strip[kPlans[_state.inner].marks[_section]] = kOpenMark;
	drawStrip();
	drawStrip();
	return kDoorOpened;
}

uint16 StoneCorridor::take() {
	CommandState &command = _room.game.command;
	if (_state.nearGoblin && _state.inner && _section == kGuardSection) {
		if (!_state.sleeping || _state.hasHelmet)
			return kNoAction;
		_state.hasHelmet = true;
		command.stock(kHelmet) = 1;
		return kFoundHelmet;
	}
	const uint pos = column();
	for (uint i = 0; i < ARRAYSIZE(kPickups); ++i) {
		const Pickup &item = kPickups[i];
		const byte end = item.word == kScissors ? kScissorsEnd : kPickupEnd;
		if (item.inner != _state.inner || item.section != _section || _room.motion.y != kPickupY ||
				pos % kSectionSize >= kSectionSize / 2 || byte(pos) < kPickupStart || byte(pos) >= end)
			continue;
		const uint offset = _section * kSectionSize + kItemRow;
		_tiles[offset] = _tiles[offset + kRows] = kFloor;
		drawPages();
		_state.pickup[i] = 1;
		mark(item.marker, kDarkPair);
		_room.music._psg.playEffect(kPickupSound);
		break;
	}
	for (uint i = 0; i < ARRAYSIZE(kPickups); ++i) {
		if (_state.pickup[i] == 1) {
			_state.pickup[i] = 2;
			++command.stock(kPickups[i].word);
			return kPickups[i].message;
		}
	}
	return 0;
}

void StoneCorridor::say(uint16 message) {
	_room.messages.clear(kStoneCorridor);
	_room.messages.show(kStoneCorridor, message);
}

uint16 StoneCorridor::reply() {
	CommandState &command = _room.game.command;
	const byte *flags = command.flags;
	if (flags[kGoblin] && _state.nearGoblin) {
		if (flags[kAsk])
			return _state.sleeping ? kGuardAsleep : kGuardReply;
		if (_room.input._captureEnabled && flags[kHit] && !_state.sleeping) {
			_room.motion.descending = true;
			return kGuardAttacks;
		}
	}
	if (flags[kOpen] && flags[kDoor])
		return openDoor();
	if (flags[kGive] && flags[kPeach] && _state.nearGoblin) {
		if (_state.sleeping)
			return kNoAction;
		_state.sleeping = _state.sleepPose = true;
		if (!command.stock(kPeach))
			return kNoAction;
		--command.stock(kPeach);
		say(kGivePeach);
		_room.input.waitOrSkip();
		say(kEatPeach);
		_room.input.waitOrSkip();
		return kGuardAsleep;
	}
	return flags[kTake] ? take() : 0;
}

void StoneCorridor::runCommand() {
	_room.banks.select(kUpperWindow, kTextBank);
	const uint16 message = reply();
	if (message) {
		if (message != kDoorOpened)
			say(message);
		_room.game.command.clearFlags();
	} else {
		Commands commands(_room.game, _room.motion, _room.pages, _room.messages, _room.input);
		commands.runShared(_room.banks);
	}
	_room.pages.resetMode();
}

bool StoneCorridor::updateGoblin() {
	if (!_state.inner)
		return true;
	const Motion &actor = _room.motion;
	_room.game.hedge.lastPursuer = kGoblinY;
	const int distance = (int(_section) - kGuardSection) * kScreenWidth + actor.x - kGoblinX;
	if (ABS(distance) < kGoblinReach)
		_state.nearGoblin = true;
	_room.banks.select(kMiddleWindow, kGoblinBank);
	_room.banks.select(kUpperWindow, kGoblinBank + 1);
	if (_section != kGuardSection || actor.wrappedLeft || actor.wrappedRight) {
		_room.sprites.clearGroup(kGoblinSlot);
		return true;
	}
	_room.sprites._layout = kVertical;
	_room.sprites.place(kGoblinSlot, kGoblinX, kGoblinY);
	byte frame = _state.sleepPose ? kSleepFrame : 0;
	if (actor.descending)
		frame = _data[kFallFrames + (actor.tick & 3)];
	return _room.sprites.uploadFrame(kGoblinSlot, frame, _room.banks.view(kGoblinColors), _room.banks.view(kGoblinPatterns));
}

bool StoneCorridor::enter(const SceneData &data) {
	_data = data.room;
	_finished = _choosing = _redraw = false;
	_exit = kOpening;
	if (!_room.game.slotReturned)
		_state.inner = _state.fromRight = false;
	_room.banks.select(kRoomWindow, kRoomBank);
	_room.banks.select(kUpperWindow, kAssetBank);
	buildHall();
	_room.pages.selectPages(0, kPatternPage);
	if (!_room.pages.unpackTiles(data.assets, 0))
		return false;
	byte sourceY = 0;
	for (const auto &tile : kLegend)
		_room.pages.copyStripTile(tile[0], tile[1], sourceY);
	_room.wheels.reset();
	if (_room.music.available())
		_room.music.playTrack(kHallTrack);
	else if (!_room.music.playTheme(_room.game.clock, kHallTheme))
		return false;
	startHall();
	_room.pages.fade(_room.input, _data.subspan(kHallPalette, kPaletteSize));
	return true;
}

void StoneCorridor::leave() {
	_room.music.silence(_room.sound);
	_room.pages.fade(_room.input);
	_room.pages.clearRoom(0);
	_finished = true;
}

bool StoneCorridor::step(byte second, const ControlSample &input) {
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
	_choosing = _room.wheels.update(controls, kStoneCorridor, game.clock.digits[Countdown::kSecondUnits],
								   actor.descending, actor.ascending);
	if (_choosing)
		return true;
	runCommand();
	if (game.slotRequest) {
		leave();
		return true;
	}
	actor.update(kStoneCorridor);
	if (!updateGoblin())
		return false;
	_room.sprites.publish();
	steer();
	drawMarkers();
	checkAscent();
	if (_exit != kOpening) {
		game.selector = _exit;
		leave();
	} else if (actor.arrived) {
		game.selector = kCapture;
		game.captureScene = game.captureReturn = kStoneCorridor;
		leave();
	} else if (actor.descending) {
		if (!_state.fallSound) {
			_state.fallSound = true;
			_room.music._psg.playEffect(kCorridorSound);
		}
	} else if (_changeHall) {
		buildHall();
		startHall();
	} else if (_redraw) {
		drawPages();
		drawStrip();
		drawStrip();
		_redraw = false;
	}
	return true;
}

} // namespace MSX2

} // namespace Labyrinth
