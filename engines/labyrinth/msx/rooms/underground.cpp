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

#include "labyrinth/msx/rooms/underground.h"

namespace Labyrinth {

namespace MSX2 {

namespace {

enum {
	kRoomBank = 11,
	kAssetBank = 25,
	kTextBank = 12,
	kTunnelTheme = 12,
	kTunnelTrack = 6,
	kPalette = 0x765,
	kOdorPalette = 0x785,
	kLastSection = MapPosition::kHallSections - 1,
	kDoorColumn = 90,
	kDoorRow = 11,
	kLeftDoor = 0xaa,
	kRightDoor = 0xab,
	kThresholdY = 112,
	kBodyY = 88,
	kBodyWidth = 32,
	kBodyHeight = 56,
	kBaseHeight = 8,
	kBackdropY = 112,
	kWoodWidth = 24,
	kWoodY = 128,
	kLogSource = 112,
	kPlankSource = 136,
	kSlasherReach = 40,
	kSlasherStep = 4,
	kSlasherReset = 248,
	kCaptureTicks = 32,
	kFloorCell = 1,
	kPlayerStart = 0x5660,
	kMarkerLeft = 0x12,
	kMarkerRight = 0x6f,
	kMarkerSplit = 0x90,
	kNextRowLeft = kMarkerLeft + kRowBytes,
	kNextRowRight = kMarkerRight + kRowBytes,
	kSlasherStart = 0x5613,
	kTrackColor = 0x11,
	kPlayerColor = 0x33,
	kSlasherColor = 0xff,
	kTakenLog = 0xa5dd,
	kTakenPlank = 0xa983,
	kNoAction = 0xa16d,
	kSilent = 1
};

const byte kWalls[][16] = {
	{175, 175, 175, 175, 200, 200, 202, 54, 53, 52, 111, 143, 204, 205, 56, 57},
	{175, 175, 175, 175, 201, 201, 203, 55, 52, 53, 110, 142, 204, 205, 56, 57}
};
const byte kLegend[][2] = {
	{152, 64}, {56, 72}, {32, 80}, {160, 96}, {104, 104}, {24, 112}, {32, 120},
	{136, 128}, {48, 136}, {136, 144}, {112, 152}, {160, 160}, {104, 168}, {24, 176}
};

} // namespace

void Underground::buildMap() {
	const uint columns = (kLastSection + 1) * kColumns;
	for (uint i = 0; i < columns; ++i)
		memcpy(_tiles + i * kRows, kWalls[i & 1], kRows);
	for (uint x = 0; x < 6; ++x)
		for (uint y = 0; y < 6; ++y)
			_tiles[(kDoorColumn + x) * kRows + 6 + y] = 8 + x + y * kColumns;
	byte *bar = _tiles + columns * kRows;
	memset(bar, 28, kColumns);
	memset(bar + 4, 112, 23);
	bar[27] = 114;
}

void Underground::draw() {
	_room.pages.drawTileColumns(tiles().subspan(_section * kColumns * kRows), 4, kRows, 0);
}

void Underground::cacheBackdrop() {
	_room.pages.copyArea({0, kPatternPage, 0, kBodyY, 0, kBackdropY, 255, kBodyHeight + kBaseHeight, kTransparentCopy});
}

void Underground::restore(byte x, byte width) {
	for (byte page = 0; page < 2; ++page)
		_room.pages.copyArea({kPatternPage, page, x, kBackdropY, x, kBodyY, width, kBodyHeight + kBaseHeight, kTransparentCopy});
}

void Underground::copy(byte sx, byte x, byte y, byte width, byte height) {
	for (byte page = 0; page < 2; ++page)
		_room.pages.copyArea({kPatternPage, page, sx, 0, x, y, width, height, kPackedCopy});
}

void Underground::drawLog() {
	copy(kLogSource, _logX, kWoodY, kWoodWidth, kWoodWidth);
	_wood = kFallenLog;
	_logSection = _section;
}

uint16 Underground::reply() {
	CommandState &command = _room.game.command;
	const byte *flags = command.flags;
	if (flags[kDrop] && flags[kLog]) {
		if (!command.stock(kLog))
			return kNoAction;
		--command.stock(kLog);
		if (_wood == kNoWood) {
			_logX = _room.motion.x;
			if (_logX >= kBodyWidth)
				_logX -= kWoodWidth;
			drawLog();
		}
		return kSilent;
	}
	if (flags[kTake] && (_wood == kFallenLog || _wood == kCutPlank)) {
		_room.music._psg.playEffect(kPickupSound);
		restore(_logX, kWoodWidth);
		if (_wood == kCutPlank) {
			_wood = kPlankTaken;
			++command.stock(kPlank);
			return kTakenPlank;
		}
		_wood = kNoWood;
		++command.stock(kLog);
		return kTakenLog;
	}
	return 0;
}

void Underground::runCommand() {
	_room.banks.select(kUpperWindow, kTextBank);
	const uint16 message = reply();
	if (message) {
		if (message != kSilent) {
			_room.messages.clear(kUnderground);
			_room.messages.show(kUnderground, message);
		}
		_room.game.command.clearFlags();
	} else {
		Commands commands(_room.game, _room.motion, _room.pages, _room.messages, _room.input);
		commands.runShared(_room.banks);
	}
	_room.pages.resetMode();
}

void Underground::marker(uint16 address, byte color) {
	for (int page = 1; page >= 0; --page) {
		_room.pages.setActive(page);
		_room.pages.writeRange(address, Bytes(&color, 1));
	}
}

void Underground::moveMarker(int delta) {
	marker(_playerMark, kTrackColor);
	_playerMark += delta;
}

bool Underground::steer() {
	Motion &actor = _room.motion;
	const byte *held = _room.input._controls.held;
	const byte low = _playerMark;
	const byte high = _playerMark >> 8;
	if (held[kRight]) {
		if (actor.wrappedRight && _section < kLastSection) {
			actor.blockLeft = false;
			actor.blockRight = ++_section == kLastSection;
		}
		if (!actor.blockRight || low < kMarkerRight || (low >= kMarkerSplit && low < kNextRowRight))
			moveMarker(1);
	} else if (held[kLeft]) {
		if (actor.wrappedLeft && _section) {
			actor.blockRight = false;
			actor.blockLeft = --_section == 0;
		}
		if (!actor.blockLeft || (low >= kMarkerLeft && low < kMarkerSplit) || low >= kNextRowLeft)
			moveMarker(-1);
	} else if (held[kUp]) {
		const uint offset = _section * kColumns * kRows + 2 * actor.x;
		const byte tile = _tiles[offset | kDoorRow];
		if (high >= (kPlayerStart >> 8) || low >= kRowBytes)
			moveMarker(-kRowBytes);
		return actor.y < kThresholdY && offset / 256 == 5 && (tile == kLeftDoor || tile == kRightDoor);
	} else if (held[kDown] && (high < (kPlayerStart >> 8) || low < kRowBytes)) {
		moveMarker(kRowBytes);
	}
	return false;
}

void Underground::updateMarkers() {
	marker(_playerMark, kPlayerColor);
	if (!_room.motion.descending && _wood != kCutPlank && (++_markerTick & 1)) {
		marker(_slasherMark, kTrackColor);
		marker(++_slasherMark, kSlasherColor);
	}
	if (_section < _slasherSection) {
		_slasherSection = _section;
		_slasherX = kSlasherReset;
	}
}

void Underground::advanceSlasher() {
	Motion &actor = _room.motion;
	if (actor.descending)
		return;
	_room.music._psg.playEffect(kSlasherSound);
	const byte reach = _slasherX + kSlasherReach;
	if (_slasherSection == _section) {
		const bool odd = ++_phase & 1;
		restore(_slasherX - 8, 8);
		const byte x = MIN<int>(_slasherX, kScreenWidth - kBodyWidth);
		copy(odd ? 32 : 0, x, kBodyY, kBodyWidth, kBodyHeight);
		copy(odd ? 192 : 160, x, kBodyY + kBodyHeight, kBodyWidth, kBaseHeight);
		if (reach < _slasherX ? byte(actor.x - kSlasherReach) < _slasherX : actor.x < reach) {
			actor.descending = true;
			return;
		}
		if (_wood == kCutPlank || (_wood == kFallenLog && _logX < reach)) {
			copy(kPlankSource, _slasherX + 36, kWoodY, kWoodWidth, kWoodWidth);
			_wood = kCutPlank;
		} else if (_wood == kFallenLog) {
			drawLog();
		}
	} else if (_wood == kFallenLog && _logSection == _slasherSection && _logX < reach) {
		_wood = kCutPlank;
	}
	if (_wood != kCutPlank) {
		_slasherX += kSlasherStep;
		if (!_slasherX && _slasherSection < kLastSection)
			++_slasherSection;
	}
}

bool Underground::enter(const SceneData &data) {
	_room.banks.select(kRoomWindow, kRoomBank);
	_room.banks.select(kUpperWindow, kAssetBank);
	Motion &actor = _room.motion;
	buildMap();
	_room.pages.selectPages(0, kPatternPage);
	if (data.room.size() < kOdorPalette + kPaletteSize ||
			!_room.pages.unpackTiles(data.assets, 0))
		return false;
	byte sourceY = 0;
	for (const auto &tile : kLegend)
		_room.pages.copyStripTile(tile[0], tile[1], sourceY);
	runCommand();
	_room.wheels.reset();
	_choosing = _finished = false;
	_logX = _logSection = _slasherX = _slasherSection = _phase = _fallTicks = _markerTick = 0;
	if (!_room.game.slotReturned) {
		_playerMark = kPlayerStart;
		_section = kLastSection;
	}
	_slasherMark = kSlasherStart;
	actor.blockLeft = false;
	actor.blockRight = true;
	if (_room.music.available())
		_room.music.playTrack(kTunnelTrack);
	else if (!_room.music.playTheme(_room.game.clock, kTunnelTheme))
		return false;
	for (byte page = 0; page < 2; ++page) {
		_room.pages.selectPages(page, 1 - page);
		_room.sprites.reset();
		draw();
		_room.pages.drawTileColumns(tiles().subspan(sizeof(_tiles) - kColumns), 21, 1, 0);
	}
	cacheBackdrop();
	actor.init(kUnderground);
	_room.pages.fade(_room.input, data.room.subspan(actor.odor ? kOdorPalette : kPalette, kPaletteSize));
	return true;
}

void Underground::leave() {
	_room.game.rescueEdges.remember(tiles());
	_room.game.village.seedLow = _slasherMark >> 8;
	_room.game.village.seedHigh = _markerTick;
	_room.game.stairs.target = _slasherSection;
	_room.music.silence(_room.sound);
	_room.pages.fade(_room.input);
	_room.pages.clearRoom(0);
	_finished = true;
}

bool Underground::step(byte second, const ControlSample &input) {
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
	_choosing = _room.wheels.update(controls, kUnderground, game.clock.digits[Countdown::kSecondUnits],
								   actor.descending, actor.ascending);
	if (_choosing)
		return true;
	runCommand();
	if (game.slotRequest) {
		leave();
		return true;
	}
	actor.update(kUnderground);
	_room.sprites.publish();
	const byte old = _section;
	const bool exit = steer();
	updateMarkers();
	if (exit) {
		game.selector = _wood == kPlankTaken ? kDoorKnockers : kGoblinVillage;
		game.castle.seedLow = 1;
		game.castle.seedHigh = 0;
		leave();
	} else if (actor.descending && ++_fallTicks >= kCaptureTicks) {
		game.selector = kCapture;
		game.captureScene = kUnderground;
		game.captureReturn = kFloorCell;
		leave();
	} else {
		if (_section != old) {
			draw();
			draw();
			cacheBackdrop();
		}
		advanceSlasher();
	}
	return true;
}

} // namespace MSX2

} // namespace Labyrinth
