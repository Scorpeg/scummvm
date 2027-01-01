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

#include "labyrinth/msx/rooms/corridors.h"

namespace Labyrinth {

namespace MSX2 {

namespace {

enum {
	kRoomBank = 2,
	kAssetBank = 21,
	kHallTrack = 8,
	kHallTheme = 1,
	kHallPalette = 0xdf2,
	kUpperLimit = 0x5580,
	kLowerLimit = 0x5680,
	kCologneStart = 0x78,
	kCologneEnd = 0xe0,
	kStoneStart = 0x508,
	kStoneEnd = 0x560,
	kPeachStart = 0x130,
	kPeachEnd = 0x160,
	kCrystalStart = 0x530,
	kCrystalEnd = 0x560,
	kMarkerSplit = 0x90,
	kRightStop = 0x6f,
	kRightStopLow = 0xef,
	kLeftStop = 0x12,
	kLeftStopLow = 0x92,
	kDoorCount = 6,
	kAllDoors = 63,
	kFirstDoor = 32,
	kHalfSection = 256,
	kClosedMarker = 203,
	kOpenMarker = 204,
	kMargin = 18,
	kTrack = 202,
	kBrickTop = 14,
	kBrickBase = 16,
	kFloor = 6,
	kFloorEnd = 205,
	kDoorInset = 37,
	kCrystalTile = 0x55e,
	kPeachTile = 0x15e,
	kCrystalImage = 9,
	kPeachImage = 207,
	kCrystalMarker = 0x5666,
	kPeachMarker = 0x5626,
	kPlayerLeft = 0x5621,
	kPlayerRight = 0x5661,
	kPursuerStart = 0x5640,
	kPlayerColor = 0x33,
	kItemColor = 0x44,
	kPursuerColor = 0xff,
	kLeftDoor = 194,
	kRightDoor = 195,
	kLeftOpen = 199,
	kRightOpen = 200,
	kDoorHeight = 104,
	kDoorApproach = 112,
	kDoorRow = 11,
	kCologneTile = 0xcb,
	kStoneTile = 0x54b,
	kBottleLeft = 208,
	kBottleRight = 209,
	kStoneImage = 206,
	kEmptyLeft = 139,
	kEmptyRight = 140,
	kCommandBank = 12,
	kNoAction = 0xa16d,
	kDoorTooFar = 0xa4d7,
	kMachineJammed = 0xa3f7,
	kFoundPeach = 0xa643,
	kFoundCrystal = 0xa65f,
	kFoundCologne = 0xa6a5,
	kFoundStone = 0xa604,
	kBuyCologne = 0xa688,
	kBuyStone = 0xa696,
	kGiveReply = 0xa349,
	kDoorOpened = 1
};

const byte kLegend[][2] = {
	{8, 72}, {136, 80}, {64, 88}, {16, 96}, {80, 104}, {56, 120},
	{0, 128}, {88, 136}, {88, 144}, {176, 152}, {0, 160}, {192, 168}
};

struct Exit {
	Hall destination;
	bool right;
	bool guards;
};

const Exit kExits[kHallCount][kDoorCount] = {
	{{kGuardHall, true, false}, {kPeachHall, true, false}, {kPeachHall, false, false},
	 {kCrystalHall, false, false}, {kGuardHall, false, false}, {kPeachHall, true, false}},
	{{kCrystalHall, true, false}, {kPeachHall, true, false}, {kGuardHall, true, false},
	 {kCrystalHall, false, false}, {kPeachHall, true, false}, {kCrystalHall, false, false}},
	{{kPeachHall, true, false}, {kCrystalHall, true, false}, {kCrystalHall, true, true},
	 {kPeachHall, true, false}, {kPeachHall, false, false}, {kPeachHall, true, false}}
};

} // namespace

bool Corridors::enter(const SceneData &data) {
	_data = data.room;
	_finished = _choosing = _fallSound = false;
	_room.banks.select(kRoomWindow, kRoomBank);
	_room.banks.select(kUpperWindow, kAssetBank);
	buildMap();
	_room.pages.selectPages(0, kPatternPage);
	if (!_room.pages.unpackTiles(data.assets, 0))
		return false;
	byte sourceY = 0;
	for (const auto &tile : kLegend)
		_room.pages.copyStripTile(tile[0], tile[1], sourceY);
	_room.wheels.reset();
	startSection(_enemy.x);
	if (_room.music.available())
		_room.music.playTrack(kHallTrack);
	else if (!_room.music.playTheme(_room.game.clock, kHallTheme))
		return false;
	mark(_player, kPlayerColor);
	_room.pages.fade(_room.input, _data.subspan(kHallPalette, kPaletteSize));
	return true;
}

void Corridors::leave() {
	_room.music.silence(_room.sound);
	_room.pages.fade(_room.input);
	_room.pages.clearRoom(0);
	_finished = true;
}

bool Corridors::step(byte second, const ControlSample &input) {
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
	_choosing = _room.wheels.update(controls, kBrickHallway, game.clock.digits[Countdown::kSecondUnits],
								   actor.descending, actor.ascending);
	if (_choosing)
		return true;
	runCommand();
	if (game.slotRequest) {
		leave();
		return true;
	}
	actor.update(kBrickHallway);
	if (!_enemy.update(_room, _section, 0, _data, _source))
		return false;
	_room.sprites.publish();
	updateMap();
	drawMarkers(_enemy.x);
	_room.game.hedge.lastPursuer = _lastPursuer;
	_room.game.hedge.playerDepth = _enemy.playerDepth;
	_room.game.hedge.upward = _enemy.upward;
	if (actor.arrived) {
		game.selector = kCapture;
		game.captureScene = kBrickHallway;
		game.captureReturn = 0;
		leave();
	} else if (actor.descending) {
		if (!_fallSound) {
			_fallSound = true;
			_room.music._psg.playEffect(kCorridorSound);
		}
	} else if (!_changeHall) {
		redraw();
	} else if (_state.guards) {
		_state.checkSigns();
		_state.guards = false;
		game.selector = kAlphAndRalph;
		leave();
	} else {
		buildMap();
		startSection(_enemy.x);
	}
	return true;
}

void CorridorState::checkSigns() {
	if (doors[kCrystalHall] == kAllDoors && doors[kPeachHall] == kAllDoors && doors[kGuardHall] == kAllDoors)
		signs = true;
}

void Corridors::makeBay(uint offset, Bay kind) {
	assert(offset + kBaySize <= sizeof(_tiles));
	byte *out = _tiles + offset;
	auto vertical = [&](byte tile, uint count) {
		while (count--) {
			*out++ = tile;
			tile += kColumns;
		}
	};
	for (uint x = 0; x < 8; ++x) {
		const byte trim = kBrickTop + (x & 1);
		const byte base = kBrickBase + (x & 1);
		const bool door = kind == kOpened || kind == kClosed;
		vertical(trim, door ? 5 : 6);
		byte floor = kFloor;
		if (door) {
			if (!x || x == 7) {
				*out++ = trim + 5 * kColumns;
				vertical(base, 6);
			} else if (kind == kOpened && x >= 2 && x <= 5) {
				*out++ = x - 1;
				vertical(x - 1 + kDoorInset, 6);
			} else {
				vertical(x - 1, 7);
			}
		} else if (kind == kVendor && x >= 3 && x <= 6) {
			*out++ = base;
			vertical(x + 7, 5);
			floor = x + 7 + 5 * kColumns;
		} else {
			vertical(base, 6);
		}
		*out++ = floor;
		*out++ = kFloor + 1;
		*out++ = kFloor + 2;
		*out++ = kFloorEnd;
	}
}

void Corridors::markDoor(uint slot, bool open) {
	const uint mark = !slot && _state.hall == kCrystalHall ? 5 : 7 + 4 * slot;
	_strip[mark] = open ? kOpenMarker : kClosedMarker;
}

void Corridors::buildMap() {
	memset(_strip, kMargin, sizeof(_strip));
	memset(_strip + 4, kTrack, kColumns - 8);
	for (uint slot = 0; slot < kDoorCount; ++slot) {
		const bool open = _state.doors[_state.hall] & (kFirstDoor >> slot);
		const uint offset = slot * kHalfSection;
		const bool first = !slot && _state.hall == kCrystalHall;
		const bool vendor = first || (slot == 5 && _state.hall == kPeachHall);
		makeBay(offset + (first ? 0 : kBaySize), open ? kOpened : kClosed);
		makeBay(offset + (first ? kBaySize : 0), vendor ? kVendor : kBrick);
		if (vendor)
			_room.game.stone.doorOffset = kBrickBase + 1 + 6 * kColumns;
		markDoor(slot, open);
	}
	if (_state.hall == kCrystalHall && !_state.crystal)
		_tiles[kCrystalTile] = kCrystalImage;
	if (_state.hall == kPeachHall && !_state.peach)
		_tiles[kPeachTile] = kPeachImage;
}

void Corridors::drawPages() {
	for (uint page = 0; page < 2; ++page)
		_room.pages.drawTileColumns(tiles().subspan(_section * kSectionSize, kSectionSize), 4, 16, 0);
}

void Corridors::drawStrip() {
	_room.pages.drawTileColumns(strip(), 21, 1, 0);
}

void Corridors::redraw() {
	if (!_redraw)
		return;
	drawPages();
	drawStrip();
	drawStrip();
	_redraw = false;
	_room.pages.resetMode();
}

uint Corridors::column() const {
	return _section * kSectionSize + 2 * _room.motion.x;
}

bool Corridors::testDoor() {
	const uint pos = column();
	const byte tile = _tiles[pos | kDoorRow];
	if (tile == kLeftDoor || tile == kLeftOpen) {
		_doorStart = pos - 3 * 16;
	} else if (tile == kRightDoor || tile == kRightOpen) {
		_doorStart = pos - 4 * 16;
	} else {
		_state.doorDepth = 0;
		return false;
	}
	_state.doorDepth = _room.motion.y == kDoorHeight ? 2 : 1;
	return _state.doorDepth == 2;
}

bool Corridors::openDoor() {
	if (!testDoor())
		return false;
	makeBay(_doorStart, kOpened);
	_room.music._psg.playEffect(kOpenDoor);
	const uint slot = column() / kHalfSection;
	_state.doors[_state.hall] |= kFirstDoor >> slot;
	markDoor(slot, true);
	drawPages();
	drawStrip();
	drawStrip();
	return true;
}

bool Corridors::passDoor(uint slot) {
	assert(slot < kDoorCount);
	if (!(_state.doors[_state.hall] & (kFirstDoor >> slot)))
		return false;
	const Exit &exit = kExits[_state.hall][slot];
	_state.hall = exit.destination;
	_state.entrySide = exit.right;
	if (exit.guards)
		_state.guards = true;
	return true;
}

void Corridors::mark(uint16 address, byte color) {
	for (uint i = 0; i < 2; ++i)
		_room.pages.page(i)[address] = color;
	_room.pages.setActive(0);
}

void Corridors::startSection(byte pursuerX) {
	_changeHall = false;
	_state.cologneReady = false;
	_lastPursuer = pursuerX;
	_pursuer = kPursuerStart;
	if (!_room.game.slotReturned) {
		_section = _state.entrySide ? kSectionCount - 1 : 0;
		_player = _state.entrySide ? kPlayerRight : kPlayerLeft;
	}
	_room.motion.blockRight = _state.entrySide;
	_room.motion.blockLeft = !_state.entrySide;
	_room.pages.selectPages(0, 1);
	_room.sprites.reset();
	drawStrip();
	_room.pages.selectPages(1, 0);
	_room.sprites.reset();
	drawPages();
	drawStrip();
	_room.motion.init(kBrickHallway);
	_enemy.spawn();
	_room.pages.resetMode();
}

void Corridors::drawMarkers(byte pursuerX) {
	mark(_player, kPlayerColor);
	if (!_state.crystal && _state.hall == kCrystalHall)
		mark(kCrystalMarker, kItemColor);
	if (!_state.peach && _state.hall == kPeachHall)
		mark(kPeachMarker, kItemColor);
	if (_state.hall != kGuardHall) {
		mark(_pursuer, kDarkPair);
	} else if (ABS(int(pursuerX) - _lastPursuer) >= 8) {
		mark(_pursuer, kDarkPair);
		_pursuer += pursuerX < _lastPursuer ? -1 : 1;
		_lastPursuer = pursuerX;
		mark(_pursuer, kPursuerColor);
	}
}

void Corridors::shift(int delta) {
	mark(_player, kDarkPair);
	_player += delta;
}

void Corridors::moveAcross(bool right) {
	Motion &actor = _room.motion;
	const int delta = right ? 1 : -1;
	if (right ? actor.wrappedRight && _section < kSectionCount - 1 : actor.wrappedLeft && _section > 0) {
		_section += delta;
		_redraw = true;
		actor.blockRight = _section == kSectionCount - 1;
		actor.blockLeft = _section == 0;
		shift(delta);
	}
	if (actor.descending)
		return;
	const byte x = byte(_player);
	if (right && actor.blockRight && (x < kMarkerSplit ? x >= kRightStop : x >= kRightStopLow))
		return;
	if (!right && actor.blockLeft && (x < kMarkerSplit ? x < kLeftStop : x < kLeftStopLow))
		return;
	shift(delta);
}

void Corridors::updateMap() {
	const byte *held = _room.input._controls.held;
	if (held[kUp]) {
		if (_player >= kUpperLimit)
			shift(-kRowBytes);
	} else if (held[kDown] && _player < kLowerLimit) {
		shift(kRowBytes);
	}
	if (held[kRight] || held[kLeft])
		moveAcross(held[kRight]);
	else if (held[kUp] && _room.motion.y < kDoorApproach && testDoor())
		_changeHall = passDoor(column() / kHalfSection);
	else if (held[kDown] && !held[kUp])
		_state.doorDepth = 0;
}

bool Corridors::atMachine(bool cologne) const {
	const uint pos = column();
	if (cologne)
		return _state.hall == kCrystalHall && pos >= kCologneStart && pos < kCologneEnd;
	return _state.hall == kPeachHall && pos >= kStoneStart && pos < kStoneEnd;
}

void Corridors::setMachine(bool cologne, bool ready) {
	bool &pending = cologne ? _state.cologneReady : _state.stoneReady;
	if (pending == ready)
		return;
	if (cologne) {
		_tiles[kCologneTile] = ready ? kBottleLeft : kEmptyLeft;
		_tiles[kCologneTile + 16] = ready ? kBottleRight : kEmptyRight;
	} else {
		_tiles[kStoneTile] = ready ? kStoneImage : kEmptyRight;
	}
	drawPages();
	pending = ready;
	if (!ready)
		_room.music._psg.playEffect(kPickupSound);
}

uint16 Corridors::take() {
	CommandState &command = _room.game.command;
	const uint pos = column();
	if (!_state.peach && _state.hall == kPeachHall && pos >= kPeachStart && pos < kPeachEnd) {
		_tiles[kPeachTile] = kFloor + 2;
		drawPages();
		_state.peach = 1;
		mark(kPeachMarker, kDarkPair);
		_room.music._psg.playEffect(kPickupSound);
	}
	if (_state.peach == 1) {
		_state.peach = 2;
		++command.stock(kPeach);
		return kFoundPeach;
	}
	if (!_state.crystal && _state.hall == kCrystalHall && pos >= kCrystalStart && pos < kCrystalEnd) {
		_tiles[kCrystalTile] = kFloor + 2;
		drawPages();
		_state.crystal = 1;
		mark(kCrystalMarker, kDarkPair);
		_room.music._psg.playEffect(kPickupSound);
	}
	if (_state.crystal == 1) {
		_state.crystal = 2;
		command.stock(kCrystalBall) = 2;
		return kFoundCrystal;
	}
	if (_state.cologneReady && atMachine(true)) {
		setMachine(true, false);
		++command.stock(kCologne);
		return kFoundCologne;
	}
	if (_state.stoneReady && atMachine(false)) {
		setMachine(false, false);
		++command.stock(kStone);
		return kFoundStone;
	}
	return 0;
}

uint16 Corridors::reply() {
	CommandState &command = _room.game.command;
	const byte *flags = command.flags;
	if (flags[kDoor]) {
		if (!flags[kOpen])
			return kNoAction;
		return openDoor() ? kDoorOpened : kDoorTooFar;
	}
	if (flags[kTake]) {
		const uint16 message = take();
		if (message)
			return message;
	}
	if (flags[kPut] && (flags[kCent] || flags[kQuarter])) {
		const bool cent = flags[kCent];
		byte &stock = command.stock(cent ? kCent : kQuarter);
		if (!stock)
			return kNoAction;
		const bool cologne = atMachine(true);
		if (cologne || atMachine(false)) {
			bool &jam = cologne ? _state.cologneJammed : _state.stoneJammed;
			if (cent) {
				jam = true;
				--stock;
				return kMachineJammed;
			}
			if (jam)
				return kMachineJammed;
			setMachine(cologne, true);
			--stock;
			return cologne ? kBuyCologne : kBuyStone;
		}
		if (!cent)
			return 0;
	}
	return flags[kGive] ? kGiveReply : 0;
}

uint16 Corridors::runCommand() {
	_room.banks.select(kUpperWindow, kCommandBank);
	const uint16 message = reply();
	if (!message) {
		Commands commands(_room.game, _room.motion, _room.pages, _room.messages, _room.input);
		commands.runShared(_room.banks);
	} else {
		if (message != kDoorOpened) {
			_room.messages.clear(kBrickHallway);
			_room.messages.show(kBrickHallway, message);
		}
		_room.game.command.clearFlags();
	}
	_room.pages.resetMode();
	return message;
}

} // namespace MSX2

} // namespace Labyrinth
