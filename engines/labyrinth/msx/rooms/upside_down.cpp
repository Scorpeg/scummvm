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

#include "labyrinth/msx/rooms/upside_down.h"

namespace Labyrinth {

namespace MSX2 {

namespace {

enum {
	kRoomBank = 10,
	kAssetBank = 24,
	kTextBank = 12,
	kWallBank = 15,
	kStairTheme = 7,
	kStairTrack = 2,
	kArtStart = 0x1151,
	kPalette = 0x563,
	kOdorPalette = 0x583,
	kPathStart = 0x8a9,
	kSegmentSize = 16,
	kRightWall = 2,
	kLeftWall = 6,
	kWallStep = 4,
	kBallBounds = 0xed9,
	kBallPatterns = 0x169b,
	kBallColors = 0x1a7b,
	kHiddenY = 239,
	kBallStep = 16,
	kAskJareth = 0xaaaf,
	kCallJareth = 0xab05,
	kCloseJareth = 0xab51,
	kPraiseJareth = 0xab65,
	kCallLudo = 0xab31,
	kSilent = 1
};

const byte kLegend[][2] = {
	{152, 48}, {56, 56}, {32, 64}, {160, 80}, {120, 88}, {144, 96}, {64, 104}, {24, 112}, {32, 120},
	{16, 128}, {24, 136}, {112, 144}, {176, 152}, {104, 160}, {136, 176}, {112, 184}, {112, 192}, {96, 200}
};
const uint16 kIntroduction[] = {0xa99d, 0xa9d3, 0xa9eb};
const uint16 kWarnings[] = {0xab1e, 0xaada, 0xaa3f, 0xaa08};
const uint16 kFigures[] = {0, 0x1495, 0x11dc, 0x1598, 0x133a};

struct WallFrame {
	uint16 patterns;
	uint16 colors;
};

const WallFrame kClimbLeft = {0x9c80, 0xa060};
const WallFrame kClimbRight = {0x9120, 0x9500};
const WallFrame kFaceLeft = {0x96e0, 0x9aa0};
const WallFrame kStepLeft = {0x98e0, 0x9ba0};
const WallFrame kFaceRight = {0x8b80, 0x8f40};
const WallFrame kStepRight = {0x8d80, 0x9040};

struct Shortcut {
	bool alternate;
	Control direction;
	byte x;
	byte y;
	byte radiusX;
	byte radiusY;
	byte segment;
	byte destX;
	byte destY;
};

const Shortcut kShortcuts[] = {
	{false, kLeft, 208, 48, 8, 16, 12, 144, 120},
	{false, kUp, 128, 120, 16, 8, 19, 104, 40},
	{true, kRight, 144, 120, 8, 16, 2, 216, 48},
	{true, kDown, 104, 40, 16, 8, 4, 128, 120}
};

} // namespace

void UpsideDown::stripe(uint offset, uint count, uint pitch, byte first, byte step) {
	for (uint i = 0; i < count; ++i)
		_tiles[offset + i * pitch] = first + i * step;
}

void UpsideDown::band(uint offset, uint width, uint height, byte tile) {
	for (uint i = 0; i < width; ++i)
		memset(_tiles + offset + i * kRows, tile, height);
}

void UpsideDown::buildMap(bool alternate) {
	for (uint i = 0; i < kColumns; ++i)
		memset(_tiles + i * kRows, i & 1 ? 64 : 7, kRows);
	_tiles[kColumns * kRows] = 66;
	band(197, alternate ? 5 : 14, 3, 10);
	band(180, alternate ? 14 : 5, 3, 9);
	band(9, 3, 2, 33);
	band(alternate ? 589 : 582, 3, 9, 34);
	if (alternate) {
		band(263, 4, 5, 4);
		_tiles[267] = 8;
		stripe(268, 4, kRows, 40, 1);
		_tiles[327] = 11;
		band(372, 5, 4, 4);
		_tiles[452] = 44;
		stripe(472, 4, 1, 45, 32);
		_tiles[455] = 140;
	} else {
		band(332, 4, 5, 4);
		stripe(331, 4, kRows, 0, 1);
		_tiles[332] = 32;
		_tiles[392] = 35;
		band(484, 5, 4, 4);
		stripe(484, 4, 1, 54, 32);
		_tiles[504] = 55;
		_tiles[507] = 151;
	}
	stripe(11, 4, kRows, 12, 1);
	stripe(52, 2, kRows, 46, 1);
	for (uint i = 53; i <= 116; i += 21) {
		stripe(i, 3, kRows, 78, 1);
		_tiles[i + 39] = 48;
	}
	stripe(136, 2, kRows, 79, 1);
	stripe(137, 2, kRows, 111, 1);
	stripe(176, 4, 1, 81, 32);
	if (alternate) {
		stripe(460, 4, 1, 6, 32);
		stripe(482, 2, kRows, 71, 1);
		stripe(483, 2, kRows, 103, 1);
		for (uint i = 483; i <= 546; i += 21) {
			stripe(i, 3, kRows, 103, 1);
			_tiles[i + 1] = 135;
		}
		stripe(547, 3, kRows, 135, 1);
		_tiles[586] = 105;
		stripe(568, 4, kRows, 168, 1);
	} else {
		stripe(476, 4, 1, 82, 32);
		stripe(496, 2, kRows, 83, 1);
		stripe(497, 2, kRows, 115, 1);
		for (uint i = 495; i <= 552; i += 19) {
			_tiles[i] = 51;
			stripe(i + 1, 3, kRows, 83, 1);
		}
		stripe(571, 4, kRows, 20, 1);
		stripe(572, 2, kRows, 52, 1);
	}
	stripe(8, 2, kRows, 160, 1);
	stripe(47, 2, kRows, 130, 1);
	stripe(48, 2, kRows, 162, 1);
	for (uint i = 46; i <= 103; i += 19) {
		stripe(i, 3, kRows, 98, 1);
		_tiles[i + 41] = 132;
	}
	stripe(122, 2, kRows, 67, 1);
	stripe(123, 2, kRows, 99, 1);
	stripe(160, 4, 1, 5, 32);
	if (alternate) {
		stripe(292, 2, 1, 17, 32);
		band(294, 1, 3, 34);
		stripe(297, 3, 1, 75, 32);
		band(312, 2, 2, 10);
		stripe(352, 2, 1, 18, 32);
		band(354, 1, 6, 33);
		stripe(498, 2, kRows, 96, 1);
		band(499, 2, 1, 34);
		band(538, 3, 1, 10);
		stripe(598, 3, kRows, 174, 1);
	} else {
		stripe(280, 3, 1, 74, 32);
		band(283, 1, 3, 34);
		stripe(286, 2, 1, 133, 32);
		band(306, 2, 2, 9);
		band(340, 1, 6, 33);
		stripe(346, 2, 1, 134, 32);
		band(480, 2, 1, 34);
		stripe(481, 2, kRows, 128, 1);
		band(521, 3, 1, 9);
		stripe(581, 3, kRows, 142, 1);
	}
}

void UpsideDown::draw() {
	for (byte page = 0; page < 2; ++page) {
		_room.pages.selectPages(page, 1 - page);
		_room.sprites.reset();
		_room.pages.drawTileColumns(tiles(), 2, kRows, 0);
	}
}

void UpsideDown::say(uint16 message) {
	_room.messages.clear(kUpsideDownRoom);
	_room.messages.show(kUpsideDownRoom, message);
}

void UpsideDown::updateClock() {
	Countdown &clock = _room.game.clock;
	if (!_state.clockStarted) {
		_state.clockStarted = true;
		_state.minute = 0;
		memset(clock.digits, 0, sizeof(clock.digits));
		clock.digits[Countdown::kMinuteTens] = 1;
		for (uint i = 0; i < ARRAYSIZE(kIntroduction); ++i) {
			if (i) {
				_room.input.waitOrSkip();
				_room.input.waitOrSkip();
			}
			say(kIntroduction[i]);
		}
	}
	const byte minute = clock.digits[Countdown::kMinuteUnits];
	if (_state.minute != minute) {
		_state.minute = minute;
		if (minute >= 5 && minute <= 8)
			say(kWarnings[minute - 5]);
	}
}

uint16 UpsideDown::reply() {
	CommandState &command = _room.game.command;
	const byte *flags = command.flags;
	if (flags[kJareth]) {
		if (flags[kAsk])
			return kAskJareth;
		if (flags[kCall])
			return kCallJareth;
		if (flags[kClose])
			return kCloseJareth;
		if (flags[kPraise])
			return kPraiseJareth;
	}
	if (flags[kCall] && flags[kLudo])
		return kCallLudo;
	if (flags[kCrystalBall] && flags[kThrow] && command.stock(kCrystalBall)) {
		_room.motion.requestSequence = _throw = true;
		return kSilent;
	}
	return 0;
}

void UpsideDown::runCommand() {
	updateClock();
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

void UpsideDown::loadSegment(byte segment) {
	if (segment == 255)
		segment = StairState::kSegments - 1;
	else if (segment == StairState::kSegments)
		segment = 0;
	const byte *path = _data.data() + kPathStart + segment * kSegmentSize;
	_state.segment = segment;
	_segment = path[0];
	_room.sprites._pose = path[1];
	_slope = path[6];
	_previous = path[7];
	_next = path[8];
	_useAlternate = path[9];
	_useInitial = path[10];
	Motion &actor = _room.motion;
	if (_switched ? _useInitial : _useAlternate) {
		_state.switched = _switched = !_switched;
		if (path[12])
			actor.x = path[12];
		if (path[13])
			actor.y = path[13];
	}
	actor.left = path[2];
	actor.top = path[3];
	actor.right = path[4];
	actor.bottom = path[5];
	actor.x = CLIP(actor.x, actor.left, actor.right);
	actor.y = CLIP(actor.y, actor.top, actor.bottom);
}

byte UpsideDown::direction(bool diagonal) const {
	const byte *held = _room.input._controls.held;
	if (diagonal) {
		if (held[kUp] && held[kRight])
			return 1;
		if (held[kDown] && held[kRight])
			return 3;
		if (held[kDown] && held[kLeft])
			return 5;
		if (held[kUp] && held[kLeft])
			return 7;
	}
	if (held[kUp])
		return 0;
	if (held[kRight])
		return 2;
	if (held[kDown])
		return 4;
	return held[kLeft] ? 6 : 255;
}

void UpsideDown::checkLinks() {
	Motion &actor = _room.motion;
	for (const Shortcut &link : kShortcuts) {
		if (_alternate != link.alternate || !_room.input._controls.held[link.direction] ||
				ABS(int(actor.x) - link.x) > link.radiusX || ABS(int(actor.y) - link.y) > link.radiusY)
			continue;
		loadSegment(link.segment);
		if (_alternate)
			_useInitial = true;
		else
			_useAlternate = true;
		actor.x = link.destX;
		actor.y = link.destY;
	}
	const byte dir = direction(false);
	if ((dir == 6 && actor.x <= actor.left) || (dir == 2 && actor.x >= actor.right) ||
			(dir == 0 && actor.y <= actor.top) || (dir == 4 && actor.y >= actor.bottom)) {
		if (dir == _next)
			loadSegment(_segment + 1);
		else if (dir == _previous)
			loadSegment(_segment - 1);
	}
}

bool UpsideDown::moveOnWall() {
	_room.banks.select(kMiddleWindow, kWallBank);
	_room.banks.select(kUpperWindow, kWallBank + 1);
	Motion &actor = _room.motion;
	Sprites &sprites = _room.sprites;
	const byte *held = _room.input._controls.held;
	const bool vertical = held[kUp] || held[kDown];
	if (vertical && (held[kRight] || held[kLeft]))
		return true;
	actor.beginStep();
	const bool leftWall = sprites._pose == kLeftWall;
	byte frame = 0;
	WallFrame art;
	if (vertical) {
		sprites._layout = kHorizontal;
		frame = 3 * (actor.tick & 3);
		if (held[kUp] && actor.y != actor.top)
			actor.y -= kWallStep;
		if (held[kDown] && actor.y != actor.bottom)
			actor.y += kWallStep;
		art = leftWall ? kClimbLeft : kClimbRight;
	} else {
		sprites._layout = kWide;
		if (held[kRight] && actor.x != actor.right)
			actor.x += kWallStep;
		if (held[kLeft] && actor.x != actor.left)
			actor.x -= kWallStep;
		if (leftWall)
			art = held[kLeft] ? kStepLeft : kFaceLeft;
		else
			art = held[kRight] ? kStepRight : kFaceRight;
	}
	sprites.place(actor.slot, actor.x, actor.y);
	return sprites.uploadFrame(actor.slot, frame, _room.banks.view(art.colors), _room.banks.view(art.patterns));
}

bool UpsideDown::moveActor() {
	const byte dir = direction(true);
	if ((_slope == 1 && dir != 7 && dir != 3) || (_slope == 2 && dir != 5 && dir != 1))
		return true;
	if (_useAlternate || _useInitial) {
		_state.alternate = _alternate = _useAlternate;
		return true;
	}
	if (_room.sprites._pose == kRightWall || _room.sprites._pose == kLeftWall)
		return moveOnWall();
	_room.motion.update(kUpsideDownRoom);
	return true;
}

bool UpsideDown::paint(byte target, bool erase) {
	if (!target || target >= ARRAYSIZE(kFigures) || (target > 2) != _alternate)
		return true;
	for (byte page = 0; page < 2; ++page) {
		uint cursor = kFigures[target];
		uint address = 0;
		while (cursor < _data.size() && !_data[cursor])
			++cursor;
		while (cursor < _data.size() && _data[cursor]) {
			const byte pair = _data[cursor++];
			if (pair == kDarkPair) {
				if (cursor + 2 > _data.size())
					return false;
				address += _data.getUint16LEAt(cursor);
				cursor += 2;
			} else {
				if (address >= kPageSize)
					return false;
				byte &pixel = _room.pages.page(page)[address++];
				if (erase)
					pixel = 0;
				else if ((pair >> 4) == 1)
					pixel = (pixel & 0xf0) | (pair & 15);
				else if ((pair & 15) == 1)
					pixel = (pixel & 15) | (pair & 0xf0);
				else
					pixel = pair;
			}
		}
		if (cursor == _data.size())
			return false;
	}
	_visible = !erase;
	return true;
}

bool UpsideDown::refreshTarget() {
	const Motion &actor = _room.motion;
	const byte index = ((actor.tick + actor.x + actor.y) >> 3) & 7;
	assert(!_alternate || _state.target == _state.lastTarget);
	if (_state.target != index) {
		_visible = false;
		if (!paint(_state.target, true))
			return false;
		_state.target = index;
	}
	if (_state.lastTarget == index)
		return true;
	_visible = false;
	_state.lastTarget = index;
	return paint(index, false);
}

bool UpsideDown::checkHit() {
	if (!_flying || !_visible)
		return false;
	const byte *rect = _data.data() + kBallBounds + _state.target * 4;
	_hit = _ballX >= rect[0] && _ballY >= rect[1] && _ballX <= rect[2] && _ballY <= rect[3];
	return _hit;
}

bool UpsideDown::updateBall() {
	if (!_flying) {
		if (!_throw || direction(false) == 255)
			return true;
		_throw = false;
		_ballX = _room.motion.x;
		_ballY = _room.motion.y;
		for (int i = 0; i < 4; ++i)
			_aim[i] = _room.input._controls.held[i];
		_flying = true;
	}
	if (checkHit())
		return true;
	if (_ballX < 16 || _ballX >= 240 || _ballY < 32 || _ballY >= 160) {
		_flying = _throw = _aim[kDown] = false;
		_ballY = kHiddenY;
	}
	if (_aim[kLeft])
		_ballX -= kBallStep;
	if (_aim[kRight])
		_ballX += kBallStep;
	if (_aim[kUp])
		_ballY -= kBallStep;
	if (_aim[kDown])
		_ballY += kBallStep;
	_room.sprites._layout = kCompact;
	_room.sprites.place(0, _ballX, _ballY);
	return _room.sprites.uploadFrame(0, 0, _data.subspan(kBallColors), _data.subspan(kBallPatterns));
}

bool UpsideDown::updateRoom() {
	if (_room.game.selector != kUpsideDownRoom)
		return true;
	_room.sprites._down = _room.input._controls.held[kDown];
	checkHit();
	if (!refreshTarget() || !updateBall())
		return false;
	checkLinks();
	return moveActor();
}

bool UpsideDown::enter(const SceneData &data) {
	_room.banks.select(kRoomWindow, kRoomBank);
	_room.banks.select(kUpperWindow, kAssetBank);
	_data = data.room;
	if (_data.size() < kBallColors + Sprites::kFrameSize / 2 || data.assets.size() <= kArtStart)
		return false;
	if (!_room.game.slotReturned) {
		_state.segment = StairState::kFirstSegment;
		_state.switched = _state.alternate = false;
	}
	buildMap(_state.alternate);
	_room.pages.selectPages(0, kPatternPage);
	if (!_room.pages.unpackTiles(data.assets.subspan(kArtStart), 0))
		return false;
	for (const auto &tile : kLegend) {
		byte sourceY = tile[1] == 128 ? 200 : 0;
		_room.pages.copyStripTile(tile[0], tile[1], sourceY);
	}
	_room.wheels.reset();
	_choosing = _finished = _hit = _throw = _flying = _visible = false;
	_alternate = _state.alternate;
	_switched = _state.switched;
	_useAlternate = _useInitial = false;
	if (_room.music.available())
		_room.music.playTrack(kStairTrack);
	else if (!_room.music.playTheme(_room.game.clock, kStairTheme))
		return false;
	Motion &actor = _room.motion;
	actor.init(kUpsideDownRoom);
	loadSegment(_state.segment);
	_useAlternate = _useInitial = false;
	_ballY = kHiddenY;
	_aim[kDown] = false;
	draw();
	_room.pages.fade(_room.input, _data.subspan(actor.odor ? kOdorPalette : kPalette, kPaletteSize));
	actor.blockLeft = actor.blockRight = true;
	draw();
	return true;
}

void UpsideDown::leave() {
	_room.game.finale.alternation = _visible ? 255 : 0;
	_room.game.selector = kFinalConfrontation;
	_room.music.silence(_room.sound);
	_room.pages.fade(_room.input);
	_room.pages.clearRoom(0);
	_finished = true;
}

bool UpsideDown::step(byte second, const ControlSample &input) {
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
	if (!_choosing) {
		if (!updateRoom())
			return false;
		if (!actor.descending && !actor.ascending)
			_room.banks.select(kUpperWindow, kTextBank);
	}
	_choosing = _room.wheels.update(controls, kUpsideDownRoom, game.clock.digits[Countdown::kSecondUnits],
								   actor.descending, actor.ascending);
	if (_choosing)
		return true;
	runCommand();
	if (game.slotRequest) {
		_room.music.silence(_room.sound);
		_room.pages.fade(_room.input);
		_room.pages.clearRoom(0);
		_finished = true;
		return true;
	}
	_room.sprites.publish();
	if (_hit) {
		leave();
	} else if (_useAlternate || _useInitial) {
		const bool alternate = _useAlternate;
		if (_useAlternate)
			_useAlternate = false;
		else
			_useInitial = false;
		buildMap(alternate);
		actor.blockLeft = actor.blockRight = true;
		draw();
	}
	return true;
}

} // namespace MSX2

} // namespace Labyrinth
