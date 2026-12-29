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

#include "labyrinth/msx/rooms/capture.h"

namespace Labyrinth {

namespace MSX2 {

namespace {

enum {
	kRoomBank = 7,
	kAssetBank = 16,
	kTextBank = 12,
	kDoorOffset = 0x148,
	kDoorTheme = 0,
	kDoorTrack = 1,
	kPalette = 0x1a90,
	kOdorPalette = 0x1ab0,
	kArtStart = 0x1500,
	kTileBytes = 8192,
	kSlotStart = 0x3630,
	kCoinCell = 0,
	kFloorCell = 1,
	kKeyCell = 2,
	kClimbCell = 6,
	kLeftLimit = 64,
	kRightLimit = 176,
	kSlotLeft = 80,
	kSlotRight = 112,
	kFloorY = 120,
	kClimbX = 136,
	kClimbEnd = 72,
	kLockX = 144,
	kDoorX = 168,
	kDoorY = 112,
	kEmpty = 0x26,
	kLocked = 0x10,
	kUnlocked = 0x13,
	kGiveReply = 0xa349,
	kTooFar = 0xa4d7,
	kJammed = 0xa402,
	kJamSlot = 0xa3f7,
	kMissing = 0xa16d,
	kSilent = 1
};

} // namespace

void Capture::floorTiles(byte tile) {
	for (uint x = 0; x < 3; ++x)
		memset(_tiles + 0xbc + x * kRows, tile, 2);
}

void Capture::doorTiles(byte tile) {
	for (uint x = 0; x < 3; ++x)
		for (uint y = 0; y < 4; ++y)
			_tiles[kDoorOffset + x * kRows + y] = tile + x + y * kColumns;
}

void Capture::buildMap() {
	static const byte center[] = {11, 0, 0, 0, 0, 32, 1, 33, 7, 39, 71, 12};
	static const byte wall[] = {0, 32, 1, 33};
	static const uint sides[] = {0x78, 0x168};
	static const uint slopes[][3] = {
		{0x67, 4, 0x60}, {0x77, 3, 0x61}, {0x16f, 4, 0x6c}, {0x16e, 3, 0x4c},
		{0x6c, 4, 8}, {0x7c, 3, 9}, {0x164, 4, 4}, {0x165, 3, 0x24}
	};
	static const uint details[][2] = {
		{0x87, 0}, {0x96, 0}, {0x97, 0}, {0x8c, 7}, {0x9c, 7}, {0x9d, 39},
		{0x177, 0}, {0x166, 0}, {0x167, 0}, {0x17c, 7}, {0x16c, 7}, {0x16d, 39}
	};
	memset(_tiles, kEmpty, sizeof(_tiles));
	for (uint i = 0; i < 12; ++i)
		memcpy(_tiles + 0xa4 + i * kRows, center, sizeof(center));
	memset(_tiles + 0x68, 0x63, 4);
	memset(_tiles + 0x198, 0x64, 4);
	for (uint pos : sides)
		for (uint i = 0; i < 3; ++i)
			memcpy(_tiles + pos + i * kRows, wall, sizeof(wall));
	for (uint i = 0; i < ARRAYSIZE(slopes); ++i) {
		const int direction = i < 4 ? -1 : 1;
		for (int j = 0; j < int(slopes[i][1]); ++j)
			_tiles[slopes[i][0] + j * (kRows + direction)] = slopes[i][2] + j * (1 + kColumns * direction);
	}
	for (const auto &detail : details)
		_tiles[detail[0]] = detail[1];
	if (_variant == kFloorCell)
		floorTiles(2);
	else if (_variant == kKeyCell)
		doorTiles(kLocked);
}

void Capture::draw() {
	for (uint i = 0; i < 2; ++i)
		_room.pages.drawTileColumns(tiles(), 4, kRows, 0);
}

void Capture::checkEscape() {
	Motion &actor = _room.motion;
	const bool up = _room.input._controls.held[kUp] == Controls::kHeld;
	if (_variant == kFloorCell) {
		if (actor.x >= kSlotLeft && actor.x < kSlotRight && actor.y < kFloorY) {
			_onFloor = true;
			if (_wear >= 3)
				actor.descending = true;
		} else if (_onFloor) {
			_onFloor = false;
			if (!_wear)
				floorTiles(5);
			else
				floorTiles(_wear == 1 ? 6 : kEmpty);
			++_wear;
			draw();
		}
	} else if (_variant == kKeyCell) {
		if (_unlocked && actor.x >= kDoorX && actor.y < kDoorY && up)
			_escape = true;
	} else if (_variant == kClimbCell) {
		if (actor.x != kClimbX || actor.y >= kDoorY) {
			actor.canClimb = false;
		} else if (up) {
			actor.canClimb = true;
			if (actor.y < kClimbEnd)
				_escape = true;
		}
	}
}

Scene Capture::destination() const {
	switch (_room.game.captureScene) {
	case kBrickHallway:
		return kOuterWall;
	case kHelpingHands:
	case kStoneCorridor:
	case kFirstHedge:
		return kAlphAndRalph;
	case kPersecutionOfLudo:
		return kLongHedge;
	case kGoblinVillage:
	case kGoblinCastle:
		return kWiseMansGarden;
	default:
		return kGoblinVillage;
	}
}

void Capture::say(uint16 message) {
	_room.messages.clear(kCapture);
	_room.messages.show(kCapture, message);
}

uint16 Capture::reply() {
	Adventure &game = _room.game;
	CommandState &command = game.command;
	byte *flags = command.flags;
	if (flags[kGive])
		return kGiveReply;
	if ((flags[kEat] && flags[kPeach]) || (flags[kUse] && flags[kRuleBook])) {
		_escape = true;
		return 0;
	}
	if (!flags[kPut])
		return 0;
	const byte x = _room.motion.x;
	if (_variant == kKeyCell && flags[kKey]) {
		--flags[kKey];
		if (x >= kLockX) {
			_unlocked = true;
			doorTiles(kUnlocked);
			draw();
		}
		return _unlocked ? kSilent : kTooFar;
	}
	if (_variant != kCoinCell)
		return 0;
	if (x >= kSlotLeft && x < kSlotRight)
		_atSlot = true;
	if (!_atSlot)
		return 0;
	if (game.coinSlotJammed)
		return kJammed;
	if (flags[kQuarter]) {
		if (!command.stock(kQuarter))
			return kMissing;
		--command.stock(kQuarter);
		_escape = true;
		return kSilent;
	}
	if (flags[kCent]) {
		if (!command.stock(kCent))
			return kMissing;
		--command.stock(kCent);
		game.coinSlotJammed = true;
		return kJamSlot;
	}
	return 0;
}

void Capture::runCommand() {
	_room.banks.select(kUpperWindow, kTextBank);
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

bool Capture::enter(const SceneData &data) {
	_room.banks.select(kRoomWindow, kRoomBank);
	_room.banks.select(kUpperWindow, kAssetBank);
	Motion &actor = _room.motion;
	_variant = _room.game.captureReturn;
	_onFloor = _escape = _atSlot = _unlocked = false;
	_wear = 0;
	buildMap();
	_room.pages.selectPages(0, kPatternPage);
	if (data.room.size() < kOdorPalette + kPaletteSize || data.assets.size() <= kArtStart ||
			!_room.pages.unpackTiles(data.assets.subspan(kArtStart), 0, kTileBytes))
		return false;
	_room.wheels.reset();
	_choosing = _finished = false;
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
	actor.init(kCapture);
	actor.left = kLeftLimit;
	actor.right = kRightLimit;
	if (_variant == kCoinCell) {
		for (uint page = 0; page < 2; ++page)
			for (uint y = 0; y < 8; ++y)
				_room.pages.page(page)[kSlotStart + y * kRowBytes] = kDarkPair;
	}
	_room.pages.resetMode();
	_room.pages.fade(_room.input, data.room.subspan(actor.odor ? kOdorPalette : kPalette, kPaletteSize));
	return true;
}

void Capture::leave() {
	_room.music.silence(_room.sound);
	_room.pages.fade(_room.input);
	_room.pages.clearRoom(0);
	_finished = true;
}

bool Capture::step(byte second, const ControlSample &input) {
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
	_choosing = _room.wheels.update(controls, kCapture, game.clock.digits[Countdown::kSecondUnits],
								   actor.descending, actor.ascending);
	if (_choosing)
		return true;
	runCommand();
	if (game.slotRequest) {
		leave();
		return true;
	}
	actor.update(kCapture);
	_room.sprites.publish();
	checkEscape();
	if (_escape || actor.descending) {
		game.selector = destination();
		leave();
	}
	return true;
}

} // namespace MSX2

} // namespace Labyrinth
