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

#include "labyrinth/msx/rooms/door_knockers.h"

namespace Labyrinth {

namespace MSX2 {

namespace {

enum {
	kRoomBank = 8,
	kAssetBank = 23,
	kTextBank = 12,
	kDoorTheme = 10,
	kDoorTrack = 8,
	kArtStart = 0xe3f,
	kPalette = 0x3dd,
	kOdorPalette = 0x3fd,
	kLeftDoor = 0x55,
	kRightDoor = 0x155,
	kLeftOpening = 0x66,
	kRightOpening = 0x166,
	kLeftFace = 0x78,
	kRightFace = 0x179,
	kKeyTile = 0x9b,
	kEmptyKey = 0x13,
	kInsertedKey = 0xc4,
	kKeyLeft = 56,
	kKeyRight = 88,
	kKeyBottom = 120,
	kRingLeft = 168,
	kRingRight = 216,
	kDoorSplit = 128,
	kDoorRow = 11,
	kThresholdY = 104,
	kForestTile = 0xcd,
	kHallTile = 0xd1,
	kApproaching = 1,
	kThroughDoor = 2,
	kReplyDelay = 32,
	kNoAnswer = 0xae49,
	kDoorReply = 0xae6b,
	kKeyTaken = 0xae2d,
	kFittedBracelet = 0xae08,
	kSilent = 1
};

const uint16 kExchange[] = {0xae92, 0xae9d, 0xaeae, 0xaec6, 0xaede, 0xaef2, 0xaf12, 0xaf24};
const byte kLegend[][2] = {
	{152, 56}, {56, 64}, {32, 72}, {24, 88}, {112, 96}, {112, 104}, {136, 112}, {80, 128},
	{104, 136}, {112, 144}, {16, 152}, {80, 160}, {32, 168}, {136, 176}, {144, 184}
};

} // namespace

void DoorKnockers::stamp(uint start, byte width, byte height, byte tile) {
	for (uint x = 0; x < width; ++x)
		for (uint y = 0; y < height; ++y)
			_tiles[start + x * kRows + y] = tile + x + y * kColumns;
}

void DoorKnockers::buildMap() {
	for (uint x = 0; x < kColumns; ++x) {
		byte *column = _tiles + x * kRows;
		for (uint row = 0; row < 12; ++row)
			column[row] = 0x14 + x % 4 + kColumns * (row % 4);
		for (uint row = 0; row < 4; ++row)
			column[row + 12] = 0x94 + row;
	}
	placeDoor(false, true);
	placeDoor(true, false);
}

void DoorKnockers::placeDoor(bool right, bool keyCheck) {
	stamp(right ? kRightDoor : kLeftDoor, 6, 7, right ? 6 : 0);
	if (keyCheck && !_room.game.doorKeyPresent)
		_tiles[kKeyTile] = kEmptyKey;
	if (right && _room.game.ringRemoved) {
		_tiles[kRightFace] = 0x0e;
		_tiles[kRightFace + kRows] = 0x0f;
		_tiles[kRightFace + 1] = _tiles[kRightFace + kRows + 1] = 0x12;
	}
}

void DoorKnockers::draw() {
	_room.pages.drawTileColumns(tiles(), 4, kRows, 0);
}

void DoorKnockers::redraw() {
	draw();
	draw();
}

void DoorKnockers::setDoor(bool open) {
	_room.music._psg.playEffect(open ? kOpenDoor : kCloseDoor);
	const bool right = _room.motion.x >= kDoorSplit;
	(right ? _rightOpen : _leftOpen) = open;
	if (open) {
		stamp(right ? kRightOpening : kLeftOpening, 4, 6, right ? 0x30 : 0x2c);
		if (!right && _room.game.doorKeyPresent)
			stamp(kLeftFace + 2, 2, 1, 0xb4);
	} else {
		placeDoor(right, !right);
	}
	redraw();
}

void DoorKnockers::animate(bool right) {
	const uint face = right ? kRightFace : kLeftFace;
	stamp(face, 2, 1, right ? 0x10 : 0x0c);
	draw();
	stamp(face, 2, 1, right ? 0x0e : 0x62);
	redraw();
}

void DoorKnockers::say(uint16 message) {
	_room.messages.clear(kDoorKnockers);
	_room.messages.show(kDoorKnockers, message);
}

void DoorKnockers::speak() {
	if (!_state.speaking)
		return;
	if (_state.delay >= kReplyDelay) {
		++_state.delay;
		return;
	}
	if (_state.line >= ARRAYSIZE(kExchange) - 1) {
		_state.speaking = false;
		_state.line = 0;
		say(kExchange[ARRAYSIZE(kExchange) - 1]);
	} else {
		say(kExchange[_state.line++]);
	}
	animate(_state.line & 1);
	_state.delay = 0;
}

bool DoorKnockers::nearRing() const {
	return _room.motion.x >= kRingLeft && _room.motion.x < kRingRight;
}

bool DoorKnockers::take() {
	Adventure &game = _room.game;
	const Motion &actor = _room.motion;
	const bool nearKey = actor.x >= kKeyLeft && actor.x < kKeyRight && actor.y < kKeyBottom;
	game.garden.seedLow = nearKey ? 0xff : 0;
	game.garden.seedHigh = game.forest.exit = nearRing() ? 0xff : 0;
	if (_leftOpen || _rightOpen)
		return false;
	if (nearKey && game.doorKeyPresent) {
		_tiles[kKeyTile] = kEmptyKey;
		redraw();
		_room.music._psg.playEffect(kPickupSound);
		game.doorKeyPresent = 0;
		++game.command.stock(kKey);
		return true;
	}
	if (nearRing() && !game.ringRemoved) {
		game.ringRemoved = 1;
		placeDoor(true, true);
		redraw();
		++game.command.stock(kRing);
		return true;
	}
	return false;
}

bool DoorKnockers::put(WheelWord item) {
	Adventure &game = _room.game;
	byte &count = game.command.stock(item);
	if (item == kKey) {
		if (!game.doorKeyPresent) {
			_tiles[kKeyTile] = kInsertedKey;
			redraw();
			game.doorKeyPresent = 1;
		}
	} else {
		if (!_state.speaking || !count)
			return false;
		if (nearRing() && game.ringRemoved) {
			game.ringRemoved = 0;
			placeDoor(true, true);
		}
		redraw();
		if (game.ringRemoved)
			return false;
		_state.speaking = false;
	}
	--count;
	return true;
}

uint16 DoorKnockers::reply() {
	const byte *flags = _room.game.command.flags;
	if (flags[kKnocker] && (flags[kAsk] || flags[kHit])) {
		if (!_room.game.ringRemoved || _rightOpen || _leftOpen)
			return flags[kAsk] ? kNoAnswer : kDoorReply;
		_state.speaking = true;
		return kSilent;
	}
	if (flags[kOpen] && flags[kDoor]) {
		const bool right = _room.motion.x >= kDoorSplit;
		if (!right || !_room.game.ringRemoved) {
			setDoor(true);
			return right ? kDoorReply : kSilent;
		}
	}
	if (flags[kClose] && flags[kDoor]) {
		setDoor(false);
		return kSilent;
	}
	if (flags[kTake] && take())
		return nearRing() ? kSilent : kKeyTaken;
	if (flags[kPut]) {
		if (flags[kRing]) {
			if (put(kRing))
				return kSilent;
		} else if (flags[kBracelet] && put(kBracelet)) {
			return kFittedBracelet;
		}
		if (flags[kKey] && put(kKey))
			return kSilent;
	}
	return 0;
}

void DoorKnockers::checkExit() {
	if (_room.input._controls.held[kUp] != Controls::kHeld)
		return;
	const Motion &actor = _room.motion;
	const byte tile = _tiles[(actor.x * 2) | kDoorRow];
	const bool forest = tile == kForestTile || tile == kForestTile + 1;
	if (!forest && tile != kHallTile && tile != kHallTile + 1) {
		_passage = 0;
		return;
	}
	_passage = kApproaching;
	if (actor.y == kThresholdY) {
		_passage = kThroughDoor;
		_room.game.forest.entry = _passage;
		if (forest)
			_room.game.selector = kForest;
		else
			_room.game.selector = _room.game.tunnelWood == kPlankTaken ? kSecretCorridor : kStoneFaces;
	}
}

void DoorKnockers::runCommand() {
	_room.banks.select(kUpperWindow, kTextBank);
	speak();
	const uint16 message = reply();
	if (message) {
		if (message != kSilent)
			say(message);
		_room.game.command.clearFlags();
	} else {
		Commands commands(_room.game, _room.motion, _room.pages, _room.messages, _room.input);
		commands.runShared(_room.banks);
	}
	_room.pages.resetMode();
}

bool DoorKnockers::enter(const SceneData &data) {
	_room.banks.select(kRoomWindow, kRoomBank);
	_room.banks.select(kUpperWindow, kAssetBank);
	Motion &actor = _room.motion;
	buildMap();
	_room.pages.selectPages(0, kPatternPage);
	if (data.room.size() < kOdorPalette + kPaletteSize || data.assets.size() <= kArtStart ||
			!_room.pages.unpackTiles(data.assets.subspan(kArtStart), 0))
		return false;
	byte sourceY = 0;
	for (const auto &tile : kLegend)
		_room.pages.copyStripTile(tile[0], tile[1], sourceY);
	if (!_room.pages.unpackTiles(data.assets.subspan(kArtStart), 0))
		return false;
	_room.wheels.reset();
	_choosing = _finished = _leftOpen = _rightOpen = false;
	_passage = 0;
	actor.blockLeft = actor.blockRight = true;
	if (_room.music.available())
		_room.music.playTrack(kDoorTrack);
	else if (!_room.music.playTheme(_room.game.clock, kDoorTheme))
		return false;
	for (byte page = 0; page < 2; ++page) {
		_room.pages.selectPages(page, 1 - page);
		_room.sprites.reset();
		draw();
	}
	actor.init(kDoorKnockers);
	_room.pages.fade(_room.input, data.room.subspan(actor.odor ? kOdorPalette : kPalette, kPaletteSize));
	return true;
}

void DoorKnockers::leave() {
	_room.music.silence(_room.sound);
	_room.pages.fade(_room.input);
	_room.pages.clearRoom(0);
	_finished = true;
}

bool DoorKnockers::step(byte second, const ControlSample &input) {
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
	_choosing = _room.wheels.update(controls, kDoorKnockers, game.clock.digits[Countdown::kSecondUnits],
								   actor.descending, actor.ascending);
	if (_choosing)
		return true;
	runCommand();
	if (game.slotRequest) {
		leave();
		return true;
	}
	actor.update(kDoorKnockers);
	_room.sprites.publish();
	checkExit();
	if (_passage == kThroughDoor)
		leave();
	return true;
}

} // namespace MSX2

} // namespace Labyrinth
