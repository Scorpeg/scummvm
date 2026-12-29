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

#include "labyrinth/msx/rooms/wise_garden.h"

namespace Labyrinth {

namespace MSX2 {

namespace {

enum {
	kRoomBank = 4,
	kAssetBank = 21,
	kTextBank = 12,
	kRightColumn = 0x26c,
	kGardenTheme = 5,
	kGardenTrack = 2,
	kArtStart = 0xcce,
	kPalette = 0x409,
	kOdorPalette = 0x429,
	kWalkUp = 0x14a9,
	kWalkDown = 0x14ad,
	kWalkLeft = 0x14b1,
	kWalkRight = 0x14b5,
	kWalkable = 0x14b9,
	kProbeX = 0x15fb,
	kProbeY = 0x160b,
	kProbeBias = 0xf0,
	kDoors = 0x1739,
	kDoorBounds = 0x1759,
	kDirections = 0x1779,
	kDestinations = 0x1782,
	kPatterns = 0x18d8,
	kColors = 0x1c98,
	kStartX = 120,
	kStartY = 152,
	kTopEdge = 16,
	kBottomEdge = 160,
	kRightEdge = 244,
	kStride = 4,
	kWiseManPos = 120,
	kReach = 32,
	kGrass = 0x50,
	kPath = 0x51,
	kUpperPair = 0x133,
	kLowerPair = 0x135,
	kUpperTalk = 0x0e,
	kUpperIdle = 0x0c,
	kUpperEnd = 0x2e,
	kLowerTalk = 0x6e,
	kLowerIdle = 0x4c,
	kPraiseReply = 0xb57d,
	kOddPraisePtr = 0x55c,
	kEvenPraise = 0xb5a6,
	kHitReply = 0xb5b8,
	kHitResponse = 0xb5eb,
	kMockReply = 0xb6d1,
	kNearCall = 0xb6e1,
	kFarCall = 0xb6a6,
	kLastClue = 0xb720,
	kLastReply = 0xb73c,
	kAskAgain = 0xb4d6,
	kPayFirst = 0xb4fc,
	kOfferChange = 0xb51d,
	kTakeChange = 0xb62a,
	kOfferBook = 0xb529,
	kTakeBook = 0xb56c,
	kNoAction = 0xa16d,
	kPennies = 1,
	kQuarters = 2,
	kFinalDoor = 0x80,
	kDoorMask = 15
};

const uint16 kClues[] = {0x16ab, 0x16ae, 0x16b2, 0x16bb, 0x16bd};
const uint16 kHints[] = {0xb490, 0xb63d, 0xb667, 0xb67f};
const uint16 kRefusals[] = {0xb50d, 0xb603, 0xb700, 0xb50d};
const byte kLegend[][3] = {
	{152, 40}, {56, 48}, {32, 56}, {176, 72}, {64, 80}, {144, 88},
	{32, 96}, {96, 112}, {0, 120}, {104, 128}, {104, 136, 200}, {144, 144},
	{48, 160}, {0, 168}, {136, 176}, {24, 184}, {32, 192}, {104, 200}
};

} // namespace

void WiseGarden::stamp(uint start, byte width, byte height, byte tile) {
	for (uint x = 0; x < width; ++x)
		for (uint y = 0; y < height; ++y)
			_tiles[start + x * kRows + y] = tile + x + y * kColumns;
}

void WiseGarden::buildMap() {
	static const uint blocks[] = {8, 14, 0x24c, 0x252};
	static const uint sides[] = {0x14, 0x244};
	static const uint stripes[] = {0x3c, 0x230, 0x11e, 0x132, 0x146, 0x15a};
	static const uint panels[] = {0x50, 0xb4, 0xf0, 0x154, 0x190, 0x1f4, 0xe2, 0x16e};
	static const uint paths[][2] = {
		{0x40, 2}, {0x45, 3}, {0x4b, 3}, {0x8d, 3}, {0xbb, 5},
		{0x12d, 3}, {0x15e, 1}, {0x1ab, 3}, {0x1cd, 3}, {0x1fb, 11}
	};
	static const uint details[][2] = {
		{0x92, 4}, {0x94, 0x24}, {0x96, 0x24}, {0x98, 0x24}, {0x9a, 0x48}, {0x9c, 0x40},
		{0x1d2, 4}, {0x1d4, 0x24}, {0x1d6, 0x24}, {0x1d8, 0x24}, {0x1da, 0x4a}, {0x1dc, 0x42}
	};
	static const uint figures[][2] = {
		{0xc0, 0x10}, {0xe8, 0x12}, {0x188, 0x10}, {0x1b0, 0x12},
		{kUpperPair, kUpperIdle}, {kLowerPair, kLowerIdle}
	};
	memset(_tiles, kGrass, sizeof(_tiles));
	for (uint start : blocks)
		stamp(start, 3, 4, 0x14);
	for (uint start : sides) {
		stamp(start, 2, 2, start == sides[0] ? 8 : 10);
		stamp(start + 2, 2, 1, 0x44);
		stamp(start + 3, 2, 3, 0x26);
	}
	stamp(3, 3, 3, 0x34);
	stamp(0x247, 3, 3, 0x34);
	_tiles[0] = 8;
	_tiles[1] = _tiles[2] = 0x28;
	_tiles[kRightColumn] = 11;
	_tiles[kRightColumn + 1] = _tiles[kRightColumn + 2] = 0x2b;
	for (uint start : {0x14, 0x258}) {
		_tiles[start] = 9;
		_tiles[start + 1] = _tiles[start + 2] = 0x17;
	}
	for (uint start : stripes)
		stamp(start, 1, 4, 1);
	for (uint i = 0; i < ARRAYSIZE(panels); ++i)
		stamp(panels[i], 3, 4, (i < 6) != bool(i & 1));
	for (const auto &item : details)
		stamp(item[0], 2, 2, item[1]);
	for (uint i = 0; i < 14; ++i)
		stamp(0xc2 + i * kRows, 1, 4, 1);
	for (const auto &path : paths)
		memset(_tiles + path[0], kPath, path[1]);
	for (const auto &item : figures)
		stamp(item[0], 2, 2, item[1]);
}

void WiseGarden::draw() {
	_room.pages.drawTileColumns(tiles(), 2, kRows, 0);
}

bool WiseGarden::loadArt(Bytes assets) {
	_room.pages.selectPages(0, kPatternPage);
	if (assets.size() <= kArtStart || !_room.pages.unpackRuns(assets.subspan(kArtStart)))
		return false;
	for (const auto &tile : kLegend) {
		byte y = tile[2];
		_room.pages.copyStripTile(tile[0], tile[1], y);
	}
	return true;
}

bool WiseGarden::passable(uint probe) const {
	const Motion &actor = _room.motion;
	const uint16 point = (actor.x << 8) + actor.y + probe + (_data[kProbeX + probe] << 8) +
						 _data[kProbeY + probe] + kProbeBias;
	const uint index = (point >> 11) * kRows + (byte(point) >> 3);
	if (index >= sizeof(_tiles))
		return false;
	for (uint i = 0; i < 20; ++i)
		if (_data[kWalkable + i] == _tiles[index])
			return true;
	return false;
}

void WiseGarden::move() {
	Motion &actor = _room.motion;
	const byte *held = _room.input._controls.held;
	bool clear[16];
	for (uint i = 0; i < ARRAYSIZE(clear); ++i)
		clear[i] = passable(i);
	if (held[kUp] && actor.y >= kTopEdge && clear[1] && clear[2])
		actor.y -= kStride;
	if (held[kDown] && actor.y < kBottomEdge && clear[13] && clear[14])
		actor.y += kStride;
	if (held[kLeft] && actor.x && clear[4] && clear[8])
		actor.x -= kStride;
	if (held[kRight] && actor.x < kRightEdge && clear[7] && clear[11])
		actor.x += kStride;
}

void WiseGarden::advanceClue(byte door) {
	if (!_state.clue)
		return;
	if (_state.clue != _state.previous) {
		_state.previous = _state.clue;
		_state.progress = 0;
	}
	if (_state.clue > ARRAYSIZE(kClues))
		return;
	const byte expected = _data[kClues[_state.clue - 1] + _state.progress];
	if ((expected & kDoorMask) != door) {
		_state.progress = 0;
		return;
	}
	_state.progress = (_state.progress + 1) & kDoorMask;
	_solved = expected & kFinalDoor;
}

void WiseGarden::warp() {
	static const Control directions[] = {kUp, kRight, kDown, kLeft};
	Motion &actor = _room.motion;
	for (uint i = 0; i < kDestinations - kDirections; ++i) {
		const int dx = int(actor.x) - _data[kDoors + 2 * i];
		const int dy = int(actor.y) - _data[kDoors + 2 * i + 1];
		if (ABS(dx) >= _data[kDoorBounds + 2 * i] || ABS(dy) >= _data[kDoorBounds + 2 * i + 1])
			continue;
		const byte direction = _data[kDirections + i];
		if (direction >= ARRAYSIZE(directions) || !_room.input._controls.held[directions[direction]])
			continue;
		advanceClue(i);
		const uint destination = kDoors + 2 * _data[kDestinations + i];
		actor.x = _data[destination];
		actor.y = _data[destination + 1];
		return;
	}
}

bool WiseGarden::updatePlayer() {
	if (_solved)
		return true;
	Motion &actor = _room.motion;
	_room.sprites._layout = kCompact;
	++actor.tick;
	move();
	const byte *held = _room.input._controls.held;
	byte frame = 0;
	if (held[kDown])
		frame = _data[kWalkDown + (actor.tick & 1)];
	if (held[kUp])
		frame = _data[kWalkUp + (actor.tick & 3)];
	if (held[kRight])
		frame = _data[kWalkRight + (actor.tick & 3)];
	if (held[kLeft])
		frame = _data[kWalkLeft + (actor.tick & 3)];
	_room.sprites.place(0, actor.x, actor.y);
	warp();
	return _room.sprites.uploadFrame(0, frame, _data.subspan(kColors), _data.subspan(kPatterns));
}

void WiseGarden::animate(bool upper) {
	const uint offset = upper ? kUpperPair : kLowerPair;
	for (uint i = 0; i < 4; ++i) {
		stamp(offset, 2, 1, upper ? kUpperTalk : kLowerTalk);
		draw();
		stamp(offset, 2, 1, upper ? kUpperIdle : kLowerIdle);
		draw();
	}
	stamp(offset, 2, 1, upper ? kUpperEnd : kLowerIdle);
	draw();
	if (upper)
		draw();
}

void WiseGarden::say(uint16 message) {
	_room.messages.clear(kWiseMansGarden);
	_room.messages.show(kWiseMansGarden, message);
}

void WiseGarden::exchange(uint16 first, uint16 second) {
	say(first);
	animate(false);
	_room.input.waitOrSkip();
	say(second);
	animate(true);
}

bool WiseGarden::nearWiseMan() const {
	const Motion &actor = _room.motion;
	return !rangeSide(kWiseManPos, actor.x - kReach, actor.x + kReach, true) &&
		   !rangeSide(kWiseManPos, actor.y - kReach, actor.y + kReach, true);
}

void WiseGarden::ask() {
	if (_state.asked) {
		say(kAskAgain);
		animate(false);
		_room.input.waitOrSkip();
		say(kPayFirst);
		return;
	}
	_state.asked = true;
	byte clue = _state.visits;
	while (clue >= 6)
		clue = _room.game.mixRoomSeed(_source.readRefresh()) & 7;
	_state.clue = clue ? clue : 1;
	if (clue == 5) {
		_state.visits = 0;
		say(kLastClue);
		_room.input.waitOrSkip();
		say(kLastReply);
	} else {
		say(kHints[_state.clue - 1]);
		_room.game.command.clearFlags();
		animate(false);
	}
}

uint16 WiseGarden::give(byte seconds) {
	CommandState &command = _room.game.command;
	const byte *flags = command.flags;
	if (!flags[kDollar] && !flags[kQuarter] && !flags[kCent])
		return kRefusals[seconds & 3];
	WheelWord coin = kCent;
	if (flags[kDollar])
		coin = kDollar;
	else if (flags[kQuarter])
		coin = kQuarter;
	if (!command.stock(coin))
		return kNoAction;
	--command.stock(coin);
	_state.asked = false;
	if (coin == kCent)
		return kPraiseReply;
	_state.change = coin == kQuarter ? kPennies : kQuarters;
	if (coin == kDollar && !_state.bookTaken)
		_state.bookReady = true;
	return kOfferChange;
}

uint16 WiseGarden::take() {
	CommandState &command = _room.game.command;
	if (_state.change) {
		const bool quarters = _state.change == kQuarters;
		_state.change = 0;
		command.stock(quarters ? kQuarter : kCent) += quarters ? 3 : 2;
		return quarters && !_state.bookTaken ? kOfferBook : kTakeChange;
	}
	if (!_state.bookReady)
		return 0;
	++command.stock(kRuleBook);
	_state.bookReady = false;
	_state.bookTaken = true;
	return kTakeBook;
}

void WiseGarden::runCommand(byte seconds) {
	_room.banks.select(kUpperWindow, kTextBank);
	const byte *flags = _room.game.command.flags;
	const bool wise = flags[kWiseMan];
	if (wise && flags[kPraise]) {
		exchange(kPraiseReply, seconds & 1 ? _data.getUint16LEAt(kOddPraisePtr) : uint16(kEvenPraise));
	} else if (wise && flags[kHit]) {
		exchange(kHitReply, kHitResponse);
	} else if (wise && flags[kInsult]) {
		say(kMockReply);
		animate(true);
	} else if (wise && flags[kCall]) {
		const bool near = nearWiseMan();
		say(near ? kNearCall : kFarCall);
		if (!near)
			animate(false);
	} else if (wise && flags[kAsk] && nearWiseMan()) {
		ask();
	} else {
		uint16 message = 0;
		if (flags[kGive])
			message = give(seconds);
		else if (flags[kTake] && nearWiseMan())
			message = take();
		if (!message) {
			Commands commands(_room.game, _room.motion, _room.pages, _room.messages, _room.input);
			commands.runShared(_room.banks);
			_room.pages.resetMode();
			return;
		}
		say(message);
	}
	_room.game.command.clearFlags();
	_room.pages.resetMode();
}

bool WiseGarden::enter(const SceneData &data) {
	_data = data.room;
	_room.banks.select(kRoomWindow, kRoomBank);
	_room.banks.select(kUpperWindow, kAssetBank);
	_room.game.forest.entry = 0;
	_solved = _choosing = _finished = false;
	buildMap();
	if (!loadArt(data.assets))
		return false;
	_room.wheels.reset();
	if (_room.music.available())
		_room.music.playTrack(kGardenTrack);
	else if (!_room.music.playTheme(_room.game.clock, kGardenTheme))
		return false;
	for (byte page = 0; page < 2; ++page) {
		_room.pages.selectPages(page, 1 - page);
		_room.sprites.reset();
		draw();
	}
	_room.motion.init(kWiseMansGarden);
	_room.motion.x = kStartX;
	_room.motion.y = kStartY;
	++_state.visits;
	_state.clue = 0;
	_state.asked = false;
	_room.pages.fade(_room.input, _data.subspan(_room.motion.odor ? kOdorPalette : kPalette, kPaletteSize));
	return true;
}

void WiseGarden::leave() {
	_room.music.silence(_room.sound);
	_room.pages.fade(_room.input);
	_room.pages.clearRoom(0);
	_finished = true;
}

bool WiseGarden::step(byte second, const ControlSample &input) {
	if (_finished)
		return false;
	Adventure &game = _room.game;
	if (!_choosing) {
		game.clock.sample(second);
		if (game.clock.overrideCode) {
			game.selector = kLongHedge;
			leave();
			return true;
		}
	}
	Controls &controls = _room.input._controls;
	controls.poll(input);
	const byte seconds = game.clock.digits[Countdown::kSecondUnits];
	_choosing = _room.wheels.update(controls, kWiseMansGarden, seconds, _room.motion.descending, _room.motion.ascending);
	if (_choosing)
		return true;
	runCommand(seconds);
	if (game.slotRequest) {
		leave();
		return true;
	}
	if (!updatePlayer())
		return false;
	_room.sprites.publish();
	if (_solved) {
		game.selector = kLongHedge;
		leave();
	}
	return true;
}

} // namespace MSX2

} // namespace Labyrinth
