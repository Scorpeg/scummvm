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

#include "labyrinth/msx/rooms/bog.h"

namespace Labyrinth {

namespace MSX2 {

namespace {

enum {
	kRoomBank = 4,
	kAssetBank = 24,
	kTextBank = 12,
	kBogTheme = 8,
	kBogTrack = 5,
	kPalette = 0x109c,
	kOdorPalette = 0x10bc,
	kShallow = 0x30,
	kDeep = 0x50,
	kBridge = 0xe2,
	kBridgeX = 112,
	kCollapseY = 56,
	kBridgeEnd = 128,
	kLandingX = 136,
	kLandingY = 80,
	kDidymusFace = 0xcb,
	kTalking = 0x71,
	kQuiet = 0x12,
	kFirstStone = 0x133,
	kBubbleTop = 32,
	kBubbleSize = 8,
	kLudoTop = 96,
	kLudoLeft = 48,
	kLudoRight = 88,
	kLudoLimit = 160,
	kHitDidymusPtr = 0x7209,
	kFellInBog = 0xb80a,
	kAskDidymus = 0xb779,
	kRescueLudo = 0xb7ce,
	kUseLeg = 0xb865,
	kUseLog = 0xb88c,
	kSmell = 0xb9d1,
	kCallLudo = 0xb34e,
	kCallRocks = 0xb360,
	kTooFar = 0xa19f,
	kHitLudo = 0xb3fd,
	kDropped = 0xa8e9,
	kNoAction = 0xa16d
};

const byte kStones[] = {0x22, 0x82, 0x0b};
const byte kLegend[][2] = {
	{152, 24}, {56, 32}, {32, 40}, {8, 56}, {112, 64}, {48, 72}, {112, 88},
	{40, 96}, {32, 112}, {152, 120}, {32, 128}, {136, 136}, {104, 144}, {0, 152},
	{88, 160}, {144, 176}, {152, 184}, {32, 192}, {104, 200}, {16, 208}, {56, 216}
};

} // namespace

void Bog::stamp(uint start, byte width, byte height, byte tile) {
	for (uint x = 0; x < width; ++x)
		for (uint y = 0; y < height; ++y)
			_tiles[start + x * kRows + y] = tile + x + y * kColumns;
}

void Bog::stampStone(byte index) {
	stamp(kFirstStone + index * 3, 2, 3, kStones[index]);
}

void Bog::eraseBridge() {
	for (uint x = 0; x < 2; ++x) {
		byte *column = _tiles + kBridge + x * kRows;
		column[0] = x;
		memset(column + 1, kShallow, 9);
		column[10] = 0x69 + x;
	}
}

void Bog::buildMap() {
	static const byte rows[] = {
		0x89, 0x25, 0x45, 0x70, kShallow, kShallow, kShallow, kShallow,
		kDeep, kDeep, kDeep, kDeep, 0x2f, 0x86, 0xa6, 0xc6
	};
	static const uint corners[] = {0, 0x10, 0x1e0, 0x1f0};
	static const uint details[][2] = {
		{0x23, kShallow}, {0x1c0, 0x8a}, {0x1c1, 0x8b}, {0x1c2, 0x8c},
		{0x1e1, 0x8d}, {0x1e2, 0x8e}, {0x1dc, 0x6f}, {0xda, 0x27},
		{0xdb, 0x47}, {0xdc, 0x8f}, {0x10a, 0x28}, {0x10b, 0x48}, {0x10c, 0x8b}
	};
	for (uint x = 0; x < kColumns; ++x)
		memcpy(_tiles + x * kRows, rows, kRows);
	for (uint corner : corners)
		memset(_tiles + corner, kShallow, 4);
	stamp(0x20, 2, 3, 4);
	stamp(0x1d0, 1, 3, 6);
	stamp(0x1ec, 2, 4, 0x67);
	for (const auto &detail : details)
		_tiles[detail[0]] = detail[1];
	if (_room.motion.bridge) {
		stamp(kBridge, 2, 7, 0);
		stamp(kBridge + 7, 2, 4, 9);
	} else {
		eraseBridge();
	}
	if (!_room.game.rescuedLudo)
		stamp(kDidymusFace - kRows, 2, 3, kQuiet - 1);
	if (_state.stones >= ARRAYSIZE(kStones)) {
		for (uint i = 0; i < ARRAYSIZE(kStones); ++i)
			stampStone(i);
	}
}

void Bog::draw() {
	_room.pages.drawTileColumns(tiles(), 4, kRows, 0);
	_mapPhase = true;
}

void Bog::redraw() {
	draw();
	draw();
}

void Bog::addStone() {
	if (_state.stones >= ARRAYSIZE(kStones))
		return;
	stampStone(_state.stones++);
	redraw();
	if (_state.stones == ARRAYSIZE(kStones))
		_room.motion.pathReady = true;
}

void Bog::animateDidymus() {
	for (uint i = 0; i < 4; ++i) {
		_tiles[kDidymusFace] = kTalking;
		draw();
		_tiles[kDidymusFace] = kQuiet;
		draw();
	}
	draw();
}

void Bog::updateBubbles() {
	static const byte frames[][2] = {
		{16, 0}, {56, 0}, {104, 0}, {104, 8}, {104, 16}, {104, 24}, {88, 24}, {120, 0}, {128, 8}
	};
	byte &step = _state.bubble;
	byte &x = _state.bubbleX;
	byte &y = _state.bubbleY;
	if (!step) {
		const byte seed = _room.game.mixRoomSeed(_source.readRefresh());
		x = seed & 1 ? 0 : kScreenWidth / 2;
		const uint pos = seed + (seed & 1 ? 0 : sizeof(_tiles) / 2);
		if (pos + kRows >= sizeof(_tiles) || (_tiles[pos] != kShallow && _tiles[pos] != kDeep) ||
				_tiles[pos] != _tiles[pos + kRows])
			return;
		y = kBubbleTop + (seed % kRows) * kBubbleSize;
		x += seed / kRows * kBubbleSize;
		if (_active && y >= kLudoTop) {
			if (_x < x ? _x >= kLudoLimit || _x + kLudoRight >= x : _x < x + kLudoLeft)
				return;
		}
		step = 1;
		return;
	}
	if (step > ARRAYSIZE(frames))
		return;
	const auto &frame = frames[step - 1];
	const bool clear = step == ARRAYSIZE(frames);
	step = clear ? 0 : step + 1;
	const uint16 width = clear ? kBubbleSize : 2 * kBubbleSize;
	for (uint i = 0; i < (clear ? 2u : 1u); ++i) {
		for (byte page = 0; page < 2; ++page)
			_room.pages.copyArea({kPatternPage, page, frame[0], frame[1], x, y, width, kBubbleSize, kPackedCopy});
		if (clear)
			x += kBubbleSize;
	}
}

void Bog::eraseLudo() {
	if (!_active)
		return;
	if (_mode == kMakeSpace || _direction == kWalkLeft) {
		restore(_x);
	} else if (_direction != kStand) {
		restore(_x - 8);
		restore(_x - 8);
	}
}

void Bog::updateLudo() {
	eraseLudo();
	if (!_room.motion.pathReady && advanceCall(true))
		addStone();
	if (!_active)
		return;
	if (_mode != kMakeSpace) {
		if (_call > 1)
			return;
		if (!_call && _mode == kFollow) {
			++_phase;
			_mapPhase = false;
			chooseStep();
		} else {
			drawLudo(kStandPose, false);
			return;
		}
	}
	drawStep((_mapPhase ? _tiles[0] : _phase) & 1);
}

bool Bog::blocksPlayer() const {
	if (!_active || _room.input._controls.held[kUp] != Controls::kHeld)
		return false;
	const byte player = _room.motion.x;
	if (_x < player)
		return byte(_x + 24) >= player;
	return _x < 16 || _x - 8 < player;
}

void Bog::say(uint16 message) {
	_room.messages.clear(kBogOfEternalStench);
	_room.messages.show(kBogOfEternalStench, message);
}

uint16 Bog::reply() {
	Adventure &game = _room.game;
	Motion &actor = _room.motion;
	CommandState &command = game.command;
	const byte *flags = command.flags;
	if (flags[kSirDidymus]) {
		if (flags[kHit]) {
			say(_room.banks.view(kHitDidymusPtr).getUint16LEAt(0));
			_room.input.waitOrSkip();
			actor.odor = true;
			actor.y = kLandingY;
			if (actor.x >= kBridgeX && actor.x < kBridgeEnd)
				actor.x = kLandingX;
			_room.messages.clear(kBogOfEternalStench);
			return kFellInBog;
		}
		if (flags[kAsk] && !game.rescuedLudo) {
			animateDidymus();
			say(kAskDidymus);
			_room.input.waitOrSkip();
			animateDidymus();
			return kRescueLudo;
		}
	}
	if (flags[kUse]) {
		if (flags[kLeg]) {
			actor.extraLeg = true;
			return kUseLeg;
		}
		if (flags[kLog]) {
			if (!command.stock(kLog))
				return kNoAction;
			--command.stock(kLog);
			return kUseLog;
		}
	}
	if (flags[kCall] && flags[kLudo] && game.rescuedLudo) {
		if (actor.odor)
			return kSmell;
		_active = true;
		game.hedge.subject = 0xff;
		return kCallLudo;
	}
	if (flags[kCall] && flags[kRock] && !flags[kLudo]) {
		if (!game.hedge.subject)
			return kNoAction;
		_call = 1;
		return kCallRocks;
	}
	if (flags[kLudo] && flags[kHit]) {
		chooseStep();
		return _direction == kStand ? kHitLudo : kTooFar;
	}
	if (flags[kDrop]) {
		for (uint word = kLeg; word <= kRing; ++word) {
			if (word == kPlank || !flags[word])
				continue;
			byte &stock = command.stock(WheelWord(word));
			if (!stock)
				return kNoAction;
			--stock;
			return kDropped;
		}
	}
	return 0;
}

void Bog::runCommand() {
	_room.banks.select(kUpperWindow, kTextBank);
	const uint16 message = reply();
	if (message) {
		say(message);
		_room.game.command.clearFlags();
	} else {
		Commands commands(_room.game, _room.motion, _room.pages, _room.messages, _room.input);
		commands.runShared(_room.banks);
	}
	_room.pages.resetMode();
}

bool Bog::enter(const SceneData &data) {
	_room.banks.select(kRoomWindow, kRoomBank);
	_room.banks.select(kUpperWindow, kAssetBank);
	_active = _choosing = _finished = false;
	_x = _phase = _call = 0;
	_mode = kFollow;
	_direction = kStand;
	Motion &actor = _room.motion;
	if (!_state.visited) {
		_state.visited = true;
		actor.bridge = true;
	}
	buildMap();
	_room.pages.selectPages(0, kPatternPage);
	if (data.room.size() < kOdorPalette + kPaletteSize || !_room.pages.unpackRuns(data.assets))
		return false;
	byte sourceY = 0;
	for (const auto &tile : kLegend)
		_room.pages.copyStripTile(tile[0], tile[1], sourceY);
	runCommand();
	_room.wheels.reset();
	actor.blockLeft = actor.blockRight = true;
	if (_room.music.available())
		_room.music.playTrack(kBogTrack);
	else if (!_room.music.playTheme(_room.game.clock, kBogTheme))
		return false;
	for (byte page = 0; page < 2; ++page) {
		_room.pages.selectPages(page, 1 - page);
		_room.sprites.reset();
		draw();
	}
	saveBackdrop();
	actor.init(kBogOfEternalStench);
	_room.pages.fade(_room.input, data.room.subspan(actor.odor ? kOdorPalette : kPalette, kPaletteSize));
	return true;
}

void Bog::leave() {
	_room.game.village.seedLow = 0;
	_room.game.village.seedHigh = _x;
	_room.music.silence(_room.sound);
	_room.pages.fade(_room.input);
	_room.pages.clearRoom(0);
	_finished = true;
}

bool Bog::step(byte second, const ControlSample &input) {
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
	if (!_choosing)
		updateBubbles();
	Motion &actor = _room.motion;
	_choosing = _room.wheels.update(controls, kBogOfEternalStench, game.clock.digits[Countdown::kSecondUnits],
								   actor.descending, actor.ascending);
	if (_choosing)
		return true;
	runCommand();
	if (game.slotRequest) {
		leave();
		return true;
	}
	updateLudo();
	if (!blocksPlayer())
		actor.update(kBogOfEternalStench);
	_room.sprites.publish();
	if (actor.bridge && actor.x == kBridgeX && actor.y < kCollapseY) {
		actor.bridge = false;
		eraseBridge();
		redraw();
	}
	if (actor.odor)
		_room.pages.applyOdor();
	if (actor.crossed || !actor.x) {
		if (!game.rescuedLudo)
			game.selector = kPersecutionOfLudo;
		else
			game.selector = actor.crossed ? kGoblinVillage : kForest;
		actor.crossed = false;
		leave();
	}
	return true;
}

} // namespace MSX2

} // namespace Labyrinth
