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

#include "labyrinth/msx/rooms/stone_faces.h"

namespace Labyrinth {

namespace MSX2 {

namespace {

enum {
	kRoomBank = 8,
	kAssetBank = 22,
	kTextBank = 12,
	kFaceTheme = 10,
	kFaceTrack = 6,
	kArtStart = 0x9a5,
	kPalette = 0xdda,
	kOdorPalette = 0xdfa,
	kDoorTile = 0xa7,
	kDoorRow = 11,
	kThresholdY = 112,
	kFirstDoorHalf = 1,
	kMiddleDoorHalf = 3,
	kEyeY = 88,
	kMouthY = 104,
	kMouthSteps = 6,
	kRemarkDelay = 64
};

const byte kFaceColumns[][3] = {{8, 39, 73}, {20, 38, 72}};
const byte kDoorColumns[][3] = {{20, 53, 85}, {6, 52, 83}};
const byte kWallRows[] = {10, 42, 10, 42, 74, 106, 74, 106, 138, 170, 12, 44};
const byte kLegend[][2] = {
	{144, 80}, {152, 88}, {112, 96}, {104, 104}, {32, 112},
	{40, 128}, {0, 136}, {16, 144}, {32, 152}, {144, 160}
};
const uint16 kReplies[] = {
	0xaf51, 0xaf5a, 0xaf77, 0xafa1, 0xafb8, 0xafcf, 0xaff3, 0xb015, 0xb032, 0xb04d, 0xb067, 0xb07f
};
const uint16 kRemarks[] = {0xb092, 0xb0ce, 0xb100, 0xb125, 0xb141};

} // namespace

void StoneFaces::buildMap() {
	const uint end = kSections * kColumns;
	for (uint x = 2; x < end + 2; ++x) {
		byte *column = _tiles + x * kRows;
		for (uint y = 0; y < ARRAYSIZE(kWallRows); ++y)
			column[y] = kWallRows[y] + (x & 1);
		for (uint y = 0; y < 4; ++y)
			column[12 + y] = 160 + y;
	}
	for (int side = 0; side < 2; ++side) {
		byte *edge = _tiles + (side ? end - 1 : 0) * kRows;
		memset(edge, 165, 14);
		edge[14] = side ? 109 : 140;
		edge[15] = side ? 141 : 172;
		byte *trim = _tiles + (side ? end - 2 : 1) * kRows;
		memset(trim, side ? 76 : 164, 12);
		trim[12] = 100 + side;
		trim[13] = 132 + side;
		trim[14] = trim[15] = side ? 77 : 108;
	}
	for (uint i = 0; i < kSections; ++i) {
		const uint face = kFaceColumns[_state.secondHall][i];
		const uint door = kDoorColumns[_state.secondHall][i];
		for (uint x = 0; x < 4; ++x) {
			for (uint y = 0; y < 5; ++y)
				_tiles[(face + x) * kRows + 6 + y] = x + y * kColumns;
			for (uint y = 0; y < 6; ++y)
				_tiles[(door + x) * kRows + 6 + y] = 6 + x + y * kColumns;
		}
	}
}

void StoneFaces::draw() {
	const Bytes section = tiles().subspan(_state.section * kSectionSize, kSectionSize);
	for (int page = 0; page < 2; ++page)
		_room.pages.drawTileColumns(section, 4, kRows, 0);
}

void StoneFaces::startHall() {
	if (!_room.game.slotReturned)
		_state.section = _state.fromRight ? kSections - 1 : 0;
	Motion &actor = _room.motion;
	actor.blockRight = _state.fromRight;
	actor.blockLeft = !_state.fromRight;
	for (byte page = 0; page < 2; ++page) {
		_room.pages.selectPages(page, 1 - page);
		_room.sprites.reset();
	}
	_room.pages.resetMode();
	draw();
	actor.init(kStoneFaces);
}

void StoneFaces::takeDoor(uint half) {
	if (_state.secondHall) {
		_state.passageOpen = half == 0;
		_state.fromRight = _state.passageOpen;
		_state.secondHall = false;
	} else {
		_state.secondHall = _state.fromRight = half != kMiddleDoorHalf;
		if (half == kFirstDoorHalf && _state.passageOpen) {
			_room.game.selector = kBogOfEternalStench;
			leave();
			return;
		}
	}
	buildMap();
	startHall();
}

void StoneFaces::steer() {
	const byte *held = _room.input._controls.held;
	Motion &actor = _room.motion;
	if (held[kUp]) {
		const uint offset = _state.section * kSectionSize + actor.x * 2;
		if (actor.y < kThresholdY && _tiles[offset | kDoorRow] == kDoorTile) {
			takeDoor(offset / (kSectionSize / 2));
			return;
		}
	} else if (!held[kDown]) {
		const byte previous = _state.section;
		if (held[kRight]) {
			if (actor.wrappedRight && _state.section < kSections - 1)
				++_state.section;
		} else if (held[kLeft] && actor.wrappedLeft && _state.section) {
			--_state.section;
		}
		if (previous != _state.section) {
			actor.blockLeft = !_state.section;
			actor.blockRight = _state.section == kSections - 1;
			draw();
		}
	}
	trackEyes();
}

void StoneFaces::animate(byte sourceX, byte sourceY, byte y) {
	const byte x = (kFaceColumns[_state.secondHall][_state.section] % kColumns + 1) * 8;
	for (byte page = 0; page < 2; ++page)
		_room.pages.copyArea({kPatternPage, page, sourceX, sourceY, x, y, 16, 8, kPackedCopy});
}

void StoneFaces::trackEyes() {
	const byte x = (kFaceColumns[_state.secondHall][_state.section] % kColumns + 1) * 8;
	const byte player = _room.motion.x;
	animate(player > x && player <= x + 16 ? 8 : 32, player <= x ? 0 : 8, kEyeY);
}

void StoneFaces::say(uint16 message) {
	_room.messages.clear(kStoneFaces);
	_room.messages.show(kStoneFaces, message);
	const bool odd = _state.mouth & 1;
	animate(odd ? 8 : 32, odd ? 24 : 16, kMouthY);
	if (++_state.mouth >= kMouthSteps)
		_state.mouth = 0;
}

byte StoneFaces::rollRemark() {
	const byte next = _state.seedLow + _state.seedHigh + _source.readRefresh();
	_state.seedLow = _state.seedHigh;
	_state.seedHigh = next;
	return next & 7;
}

void StoneFaces::runCommand() {
	_room.banks.select(kUpperWindow, kTextBank);
	if (_state.delay < kRemarkDelay) {
		++_state.delay;
	} else {
		byte index;
		do {
			index = rollRemark();
		} while (index >= ARRAYSIZE(kRemarks));
		say(kRemarks[index]);
		_state.delay = 0;
	}
	const byte *flags = _room.game.command.flags;
	if (flags[kWall] && (flags[kHit] || flags[kPraise])) {
		if (++_state.reply > ARRAYSIZE(kReplies)) {
			_state.reply = 0;
			say(kReplies[0]);
		} else {
			say(kReplies[_state.reply ? _state.reply - 1 : 1]);
		}
		_room.game.command.clearFlags();
	} else {
		Commands commands(_room.game, _room.motion, _room.pages, _room.messages, _room.input);
		commands.runShared(_room.banks);
	}
	_room.pages.resetMode();
}

bool StoneFaces::enter(const SceneData &data) {
	_room.banks.select(kRoomWindow, kRoomBank);
	_room.banks.select(kUpperWindow, kAssetBank);
	_state.passageOpen = false;
	_state.mouth = 0;
	if (!_room.game.slotReturned)
		_state.secondHall = _state.fromRight = false;
	buildMap();
	_room.pages.selectPages(0, kPatternPage);
	if (data.room.size() < kOdorPalette + kPaletteSize || data.assets.size() <= kArtStart ||
			!_room.pages.unpackRuns(data.assets.subspan(kArtStart)))
		return false;
	byte sourceY = 0;
	for (const auto &tile : kLegend)
		_room.pages.copyStripTile(tile[0], tile[1], sourceY);
	runCommand();
	_room.wheels.reset();
	_choosing = _finished = false;
	if (_room.music.available())
		_room.music.playTrack(kFaceTrack);
	else if (!_room.music.playTheme(_room.game.clock, kFaceTheme))
		return false;
	startHall();
	_room.pages.fade(_room.input, data.room.subspan(_room.motion.odor ? kOdorPalette : kPalette, kPaletteSize));
	return true;
}

void StoneFaces::leave() {
	_room.game.rescueEdges.remember(tiles());
	_room.music.silence(_room.sound);
	_room.pages.fade(_room.input);
	_room.pages.clearRoom(0);
	_finished = true;
}

bool StoneFaces::step(byte second, const ControlSample &input) {
	if (_finished)
		return false;
	Adventure &game = _room.game;
	if (!_choosing) {
		game.clock.sample(second);
		if (game.clock.overrideCode) {
			game.selector = kBogOfEternalStench;
			leave();
			return true;
		}
	}
	Controls &controls = _room.input._controls;
	controls.poll(input);
	Motion &actor = _room.motion;
	_choosing = _room.wheels.update(controls, kStoneFaces, game.clock.digits[Countdown::kSecondUnits],
								   actor.descending, actor.ascending);
	if (_choosing)
		return true;
	runCommand();
	if (game.slotRequest) {
		leave();
		return true;
	}
	actor.update(kStoneFaces);
	_room.sprites.publish();
	steer();
	return true;
}

} // namespace MSX2

} // namespace Labyrinth
