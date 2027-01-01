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

#include "labyrinth/msx/rooms/first_hedge.h"

namespace Labyrinth {

namespace MSX2 {

namespace {

enum {
	kRoomBank = 2,
	kTextBank = 12,
	kAssetBank = 20,
	kPathPalette = 0x1930,
	kHedgeTheme = 4,
	kHedgeTrack = 6,
	kLastSection = MapPosition::kHallSections - 1,
	kPickupStart = 0x260,
	kPickupEnd = 0x290,
	kPickupTile = 0x28e,
	kPickupY = 120,
	kPathFloor = 0xb0,
	kCrystalTile = 0x4d,
	kBraceletTile = 12,
	kThrough = 0xaf,
	kTallHedge = 0,
	kBlockedHedge = 8,
	kShortHedge = 14,
	kSquare = 0x70,
	kDarkSquare = 0x6e,
	kCutStart = 0x97,
	kDoorRow = 11,
	kThicket = 0xa9,
	kNearY = 104,
	kApproach = 112,
	kCap = 0xb3,
	kTrack = 0x53,
	kCutMarker = 6,
	kBlockedMark = 0x73,
	kOpenMark = 0x93,
	kLeftStart = 0x5620,
	kRightStart = 0x5660,
	kEnemyStart = 0x5640,
	kItemMark = 0x5639,
	kPlayerColor = 0x33,
	kBraceletColor = 0x66,
	kBright = 0xff,
	kTop = 0x5580,
	kBottom = 0x5680,
	kSplit = 0x90,
	kLeftLimit = 0x12,
	kRightLimit = 0x6f,
	kFoundBracelet = 0xb309,
	kFoundCrystal = 0xa65f,
	kScissorsReply = 0xb40d,
	kNoAction = 0xa16d,
	kNoSubjectPtr = 0x1abf,
	kCameraReply = 0xb398
};

} // namespace

void FirstHedge::buildPath() {
	buildBase(3);
	const bool bracelet = _state.braceletPath;
	static const uint squares[] = {0x3b, 0x14b, 0x24b, 0x42b, 0x4cb, 0x53b};
	for (uint offset : squares)
		stamp(offset, 2, 2, kSquare);
	stamp(0xdb, 2, 2, bracelet ? kSquare : kDarkSquare);
	stamp(0x2cb, 2, 2, bracelet ? kDarkSquare : kSquare);
	stamp(0x18a, 4, 3, kShortHedge);
	if (bracelet) {
		stamp(0x86, 4, 6, kBlockedHedge);
		if (_state.cut)
			openPassage(kCutStart);
		stamp(0x27b, 2, 2, kSquare);
		stamp(0x35b, 2, 2, kSquare);
		stamp(0x376, 4, 6, kTallHedge);
		stamp(0x476, 4, 6, kTallHedge);
		stamp(0x57a, 4, 3, kShortHedge);
		if (!_state.bracelet)
			stamp(kPickupTile, 2, 1, kBraceletTile);
	} else {
		static const uint openings[] = {0x84, 0x574};
		for (uint start : openings)
			stampOpening(start);
		stamp(0x27a, 4, 3, kShortHedge);
		stamp(0x386, 4, 6, kTallHedge);
		stamp(0x33b, 2, 2, kSquare);
		stamp(0x47a, 4, 3, kShortHedge);
		if (!_state.crystal)
			_tiles[kPickupTile] = kCrystalTile;
	}
	memset(_strip, kCap, sizeof(_strip));
	memset(_strip + 4, kTrack, kColumns - 8);
	_strip[kCutMarker] = bracelet ? kBlockedMark : kOpenMark;
	_strip[18] = _strip[bracelet ? 22 : 26] = kOpenMark;
}

void FirstHedge::startPath() {
	_rebuild = false;
	_pursuer = kEnemyStart;
	if (!_room.game.slotReturned) {
		_section = _state.fromRight ? kLastSection : 0;
		_marker = _state.fromRight ? kRightStart : kLeftStart;
	}
	_room.motion.blockRight = _state.fromRight;
	_room.motion.blockLeft = !_state.fromRight;
	_room.pages.selectPages(0, 1);
	_room.sprites.reset();
	drawStrip();
	_room.pages.selectPages(1, 0);
	_room.sprites.reset();
	drawPages(_section);
	drawStrip();
	_room.motion.init(kFirstHedge);
	_enemy.spawn();
	_room.pages.resetMode();
}

void FirstHedge::drawMarkers() {
	mark(_marker, kPlayerColor);
	if (_state.braceletPath ? !_state.bracelet : !_state.crystal)
		mark(kItemMark, _state.braceletPath ? kBraceletColor : kBright);
	if (!_state.braceletPath) {
		mark(_pursuer, kDarkPair);
	} else if (ABS(int(_enemy.x) - _state.lastPursuer) >= 8) {
		mark(_pursuer, kDarkPair);
		_pursuer += _enemy.x < _state.lastPursuer ? -1 : 1;
		_state.lastPursuer = _enemy.x;
		mark(_pursuer, kBright);
	}
}

void FirstHedge::moveAcross(bool right) {
	Motion &actor = _room.motion;
	const int delta = right ? 1 : -1;
	if (right ? actor.wrappedRight && _section < kLastSection : actor.wrappedLeft && _section) {
		_section += delta;
		_redraw = true;
		actor.blockRight = _section == kLastSection;
		actor.blockLeft = _section == 0;
		shift(delta);
	}
	if (actor.descending)
		return;
	const byte x = byte(_marker);
	const byte row = x < kSplit ? 0 : kRowBytes;
	if (right ? actor.blockRight && x >= kRightLimit + row : actor.blockLeft && x < kLeftLimit + row)
		return;
	shift(delta);
}

bool FirstHedge::passable() const {
	const byte tile = _tiles[column() | kDoorRow];
	if (tile == kThicket)
		return _room.motion.y == kNearY;
	static const byte passages[] = {0xa1, 0xa2, 0xa5, 0xa6, kThrough};
	for (byte entry : passages)
		if (entry == tile)
			return true;
	return false;
}

void FirstHedge::followPath() {
	const uint half = column() / (kSectionSize / 2);
	if (_state.braceletPath) {
		if (!half) {
			if (!_state.cut) {
				_rebuild = false;
				return;
			}
			_exit = 1;
		} else if (half != 3 && half != 4) {
			return;
		}
		_state.braceletPath = false;
		_state.fromRight = true;
	} else {
		if (half != 0 && half != 3 && half != 5)
			return;
		_state.fromRight = half != 5;
		_state.braceletPath = half != 3;
	}
	_rebuild = true;
}

void FirstHedge::steer() {
	const byte *held = _room.input._controls.held;
	if (held[kUp]) {
		if (_marker >= kTop)
			shift(-kRowBytes);
	} else if (held[kDown] && _marker < kBottom) {
		shift(kRowBytes);
	}
	if (held[kRight] || held[kLeft])
		moveAcross(held[kRight]);
	else if (held[kUp] && _room.motion.y < kApproach && passable())
		followPath();
}

void FirstHedge::take() {
	if (column() < kPickupStart || column() >= kPickupEnd || _room.motion.y != kPickupY)
		return;
	_tiles[kPickupTile] = _tiles[kPickupTile + kRows] = kPathFloor;
	drawPages(_section);
	(_state.braceletPath ? _state.bracelet : _state.crystal) = 1;
	mark(kItemMark, kDarkPair);
	_room.music._psg.playEffect(kPickupSound);
}

void FirstHedge::cut() {
	if (!passable())
		return;
	openPassage(column());
	drawPages(_section == 1 ? 1 : 0);
	_strip[kCutMarker] = kOpenMark;
	drawStrip();
	drawStrip();
	_room.music._psg.playEffect(kCutPassage);
	_state.cut = true;
}

void FirstHedge::runCommand() {
	_room.banks.select(kUpperWindow, kTextBank);
	CommandState &command = _room.game.command;
	const byte *flags = command.flags;
	uint16 message = 0;
	bool handled = false;
	if (flags[kTake]) {
		take();
		if (_state.bracelet == 1) {
			_state.bracelet = 2;
			++command.stock(kBracelet);
			message = kFoundBracelet;
		} else if (_state.crystal == 1) {
			_state.crystal = 2;
			++command.stock(kCrystalBall);
			message = kFoundCrystal;
		} else {
			handled = flags[kGive];
		}
	}
	if (!message && !handled && flags[kUse]) {
		if (flags[kScissors]) {
			if (!command.stock(kScissors)) {
				message = kNoAction;
			} else {
				cut();
				if (!_state.skipCutMessage)
					message = kScissorsReply;
				handled = true;
			}
		} else if (flags[kCamera]) {
			if (command.stock(kCamera) && _state.subject) {
				_state.photo = ~_state.subject;
				message = kCameraReply;
			} else {
				message = command.stock(kCamera) ? _data.getUint16LEAt(kNoSubjectPtr) : uint16(kNoAction);
			}
		}
	}
	if (message) {
		_room.messages.clear(kFirstHedge);
		_room.messages.show(kFirstHedge, message);
	}
	if (message || handled) {
		command.clearFlags();
	} else {
		Commands commands(_room.game, _room.motion, _room.pages, _room.messages, _room.input);
		commands.runShared(_room.banks);
	}
	_room.pages.resetMode();
}

bool FirstHedge::enter(const SceneData &data) {
	_data = data.room;
	_room.banks.select(kRoomWindow, kRoomBank);
	_room.banks.select(kUpperWindow, kAssetBank);
	buildPath();
	if (!loadArt(data.assets))
		return false;
	_room.wheels.reset();
	_exit = 0;
	_choosing = _finished = _fallSound = _redraw = false;
	_enemy.upward = _state.upward;
	_enemy.playerDepth = _state.playerDepth;
	startPath();
	if (_room.music.available())
		_room.music.playTrack(kHedgeTrack);
	else if (!_room.music.playTheme(_room.game.clock, kHedgeTheme))
		return false;
	_room.pages.fade(_room.input, _data.subspan(kPathPalette, kPaletteSize));
	return true;
}

void FirstHedge::leave() {
	_room.game.secret.fromRight = _state.fromRight;
	_room.music.silence(_room.sound);
	_room.pages.fade(_room.input);
	_room.pages.clearRoom(0);
	_finished = true;
}

bool FirstHedge::step(byte second, const ControlSample &input) {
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
	_choosing = _room.wheels.update(controls, kFirstHedge, game.clock.digits[Countdown::kSecondUnits],
								   actor.descending, actor.ascending);
	if (_choosing)
		return true;
	runCommand();
	if (game.slotRequest) {
		leave();
		return true;
	}
	actor.update(kFirstHedge);
	if (!_enemy.update(_room, _section, _state.braceletPath, _data, _source))
		return false;
	_state.upward = _enemy.upward;
	_state.playerDepth = _enemy.playerDepth;
	_room.sprites.publish();
	steer();
	drawMarkers();
	if (actor.arrived) {
		game.selector = kCapture;
		game.captureScene = game.captureReturn = kFirstHedge;
		leave();
	} else if (actor.descending) {
		if (!_fallSound) {
			_fallSound = true;
			_room.music._psg.playEffect(kCorridorSound);
		}
	} else if (_exit) {
		game.garden.seedLow = _pursuer >> 8;
		game.garden.seedHigh = game.stone.fromRight;
		game.selector = _exit == 2 ? kStoneCorridor : kWiseMansGarden;
		leave();
	} else if (_rebuild) {
		buildPath();
		startPath();
	} else if (_redraw) {
		drawPages(_section);
		drawStrip();
		drawStrip();
		_redraw = false;
	}
	return true;
}

} // namespace MSX2

} // namespace Labyrinth
