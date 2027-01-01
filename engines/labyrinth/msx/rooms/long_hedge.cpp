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

#include "labyrinth/msx/rooms/long_hedge.h"

namespace Labyrinth {

namespace MSX2 {

namespace {

enum {
	kRoomBank = 3,
	kTextBank = 12,
	kAssetBank = 20,
	kPathPalette = 0x192f,
	kOdorPalette = 0x194f,
	kHedgeTheme = 11,
	kHedgeTrack = 6,
	kMiddleSection = 3,
	kFirstGate = 1,
	kSecondGate = 3,
	kFirstCutMark = 18,
	kSecondCutMark = 2,
	kTallHedge = 0,
	kSideHedge = 4,
	kBlockedHedge = 8,
	kShortHedge = 14,
	kSquare = 0x70,
	kDarkSquare = 0x6e,
	kFirstCut = 0x287,
	kSecondCut = 0x697,
	kDoorRow = 11,
	kThicket = 0xa9,
	kNearY = 104,
	kApproach = 112,
	kCap = 0xbf,
	kTrack = 0x53,
	kBlockedMark = 0x73,
	kOpenMark = 0x93,
	kPlayerColor = 0x33,
	kMarkerStart = 0x5600,
	kMarkerEnd = 0x567f,
	kTop = 0x5580,
	kBottom = 0x5680,
	kSplit = 0x90,
	kLeftLimit = 0x22,
	kRightLimit = 0x5f,
	kRockSlot = 8,
	kRockStart = 240,
	kRockY = 144,
	kRockStop = 192,
	kRockHidden = 239,
	kRockPatterns = 0x1e28,
	kRockColors = 0x1f60,
	kRockLimit = 9,
	kHidden = 0xff,
	kRolling = 0,
	kStopped = 1,
	kCallLudo = 0xb34e,
	kTooFar = 0xa19f,
	kPraiseLudo = 0xb3bf,
	kHitLudo = 0xb3fd,
	kCallRocks = 0xb360,
	kFoundRocks = 0xb3cb,
	kEnoughRocks = 0xb3e3,
	kScissorsReply = 0xb40d,
	kNoAction = 0xa16d,
	kCameraReply = 0xb398,
	kSilent = 1
};

const byte kSections[] = {0, 0, 1, 2, 3, 5};
const uint16 kMarkers[] = {0x5630, 0x5630, 0x5650, 0x5670, 0x5610, 0x5650};

} // namespace

void LongHedge::buildMaze() {
	static const uint gates[][2] = {
		{0x86, kTallHedge}, {0x186, kTallHedge}, {0x276, kBlockedHedge},
		{0x386, kSideHedge}, {0x686, kBlockedHedge}, {0x786, kTallHedge}
	};
	static const uint low[] = {0x47a, 0x97a, 0xa7a, 0xb7a};
	static const uint squares[] = {
		0x3b, 0x14b, 0x24b, 0x2cb, 0x33b, 0x42b, 0x4cb, 0x53b,
		0x63b, 0x6db, 0x74b, 0x84b, 0x95b, 0xa2b, 0xacb, 0xb3b
	};
	buildBase(kMaxSections);
	for (const auto &gate : gates)
		stamp(gate[0], 4, 6, gate[1]);
	for (uint start : low)
		stamp(start, 4, 3, kShortHedge);
	for (uint start : squares)
		stamp(start, 2, 2, kSquare);
	stamp(0xdb, 2, 2, kDarkSquare);
	stamp(0x8cb, 2, 2, kDarkSquare);
	stampOpening(0x574);
	stampOpening(0x874);
	if (_state.firstCut)
		openPassage(kFirstCut);
	if (_state.secondCut)
		openPassage(kSecondCut);
}

void LongHedge::buildStrip() {
	memset(_strip, kTrack, sizeof(_strip));
	if (_section < kMiddleSection) {
		memset(_strip, kCap, 8);
		_strip[10] = _strip[14] = _strip[22] = _strip[30] = kOpenMark;
		_strip[kFirstCutMark] = _state.firstCut ? kOpenMark : kBlockedMark;
	} else {
		memset(_strip + 24, kCap, 8);
		_strip[6] = _strip[10] = kOpenMark;
		_strip[kSecondCutMark] = _state.secondCut ? kOpenMark : kBlockedMark;
	}
}

bool LongHedge::startPath() {
	_rebuild = _active = _saved = false;
	_x = _call = _phase = 0;
	_mode = kFollow;
	const uint entry = _state.entry < ARRAYSIZE(kSections) ? _state.entry : 0;
	if (!_room.game.slotReturned) {
		_section = kSections[entry];
		_marker = kMarkers[entry];
	}
	_room.motion.blockLeft = _section == 0;
	_room.motion.blockRight = _section == kMaxSections - 1;
	buildStrip();
	for (byte page = 0; page < 2; ++page) {
		_room.pages.selectPages(page, 1 - page);
		_room.sprites.reset();
		_room.pages.drawTileColumns(tiles().subspan(_section * kSectionSize, kSectionSize), 4, kRows, 0);
		drawStrip();
	}
	_useStripPhase = true;
	if (!hideRocks())
		return false;
	_room.motion.init(kLongHedge);
	_room.pages.resetMode();
	return true;
}

bool LongHedge::refresh() {
	if (!hideRocks())
		return false;
	drawPages(_section);
	drawStrip();
	drawStrip();
	_useStripPhase = true;
	_redraw = _active = false;
	_x = 0;
	_mode = kFollow;
	return true;
}

void LongHedge::moveAcross(bool right) {
	Motion &actor = _room.motion;
	const int delta = right ? 1 : -1;
	if (right ? actor.wrappedRight && _section < kMaxSections - 1 : actor.wrappedLeft && _section) {
		_section += delta;
		_redraw = true;
		actor.blockRight = _section == kMaxSections - 1;
		actor.blockLeft = _section == 0;
		if (_section == (right ? kMiddleSection : kMiddleSection - 1)) {
			mark(_marker, kDarkPair);
			_marker = right ? kMarkerStart : kMarkerEnd;
			buildStrip();
		} else {
			shift(delta);
		}
	}
	const byte x = byte(_marker);
	const byte row = x < kSplit ? 0 : kRowBytes;
	if (right ? actor.blockRight && x >= kRightLimit + row : actor.blockLeft && x < kLeftLimit + row)
		return;
	shift(delta);
}

bool LongHedge::passable() const {
	static const byte passages[] = {0xa1, 0xa5, 0xaf};
	const byte tile = _tiles[column() | kDoorRow];
	if (tile == kThicket)
		return _room.motion.y == kNearY;
	for (byte entry : passages)
		if (entry == tile)
			return true;
	return false;
}

void LongHedge::followPath() {
	static const byte entries[] = {5, 4, 1, 4, 0, 2, 1, 1, 3};
	const uint half = column() / (kSectionSize / 2);
	if (half >= ARRAYSIZE(entries) || !entries[half])
		return;
	if (half == 2 || half == 6) {
		if (half == 2 ? !_state.firstCut : !_state.secondCut) {
			_rebuild = false;
			return;
		}
		_exit = half == 2 ? kDoorKnockers : kForest;
	}
	_state.entry = entries[half];
	_rebuild = true;
}

void LongHedge::steer() {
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

void LongHedge::cut() {
	if (!passable())
		return;
	openPassage(column());
	if (_section != kFirstGate && _section != kSecondGate)
		return;
	drawPages(_section);
	_strip[_section == kFirstGate ? kFirstCutMark : kSecondCutMark] = kOpenMark;
	_room.music._psg.playEffect(kCutPassage);
	drawStrip();
	drawStrip();
	_useStripPhase = true;
	(_section == kFirstGate ? _state.firstCut : _state.secondCut) = true;
}

void LongHedge::eraseLudo() {
	if (!_active)
		return;
	if (_mode == kMakeSpace || _direction == kWalkLeft)
		restore(_x);
	else if (_direction != kStand)
		restore(_x - 8);
}

void LongHedge::animateCall() {
	if (advanceCall(false)) {
		_state.rocks = kRolling;
		restore(_x);
	}
}

void LongHedge::updateLudo() {
	if (!_active)
		return;
	if (!_saved) {
		saveBackdrop();
		_saved = true;
	}
	if (_mode != kMakeSpace) {
		if (_call)
			return;
		if (_mode == kFollow) {
			++_phase;
			_useStripPhase = false;
			chooseStep();
		} else {
			_direction = kStand;
		}
	}
	drawStep((_useStripPhase ? _strip[0] : _phase) & 1);
}

bool LongHedge::drawRocks(byte x, byte y) {
	_room.sprites._layout = kCompact;
	_room.sprites.place(kRockSlot, x, y);
	return _room.sprites.uploadFrame(kRockSlot, 0, _data.subspan(kRockColors), _data.subspan(kRockPatterns));
}

bool LongHedge::hideRocks() {
	if (_state.rocks == kHidden)
		return true;
	if (!drawRocks(kRockHidden, kRockHidden))
		return false;
	_state.rocks = kHidden;
	return true;
}

bool LongHedge::moveRocks() {
	if (_state.rocks != kRolling)
		return true;
	if (!_rockX) {
		if (_mode != kSummon || _call)
			return true;
		_rockX = kRockStart;
		_room.music._psg.playEffect(kMovingStones);
	}
	if (!drawRocks(_rockX, kRockY))
		return false;
	_rockX -= 2;
	if (_rockX < kRockStop) {
		_rockX = 0;
		_state.rocks = kStopped;
	}
	return true;
}

uint16 LongHedge::reply() {
	CommandState &command = _room.game.command;
	const byte *flags = command.flags;
	HedgeState &hedge = _room.game.hedge;
	if (_room.game.rescuedLudo && !_room.motion.odor) {
		if (flags[kLudo]) {
			if (flags[kCall]) {
				_active = true;
				hedge.subject = 0xff;
				return kCallLudo;
			}
			if (flags[kPraise])
				return hedge.subject ? kPraiseLudo : kTooFar;
			if (flags[kHit]) {
				chooseStep();
				return _direction == kStand ? kHitLudo : kTooFar;
			}
		}
		if (flags[kCall] && flags[kRock]) {
			if (!hedge.subject)
				return kNoAction;
			_call = 1;
			return kCallRocks;
		}
		if (flags[kTake] && _state.rocks) {
			byte &stock = command.stock(kStone);
			if (stock == kRockLimit)
				return kEnoughRocks;
			stock += 3;
			if (stock >= kRockLimit)
				stock = kRockLimit;
			return kFoundRocks;
		}
		if (flags[kGive] && !hedge.subject)
			return kSilent;
	}
	if (flags[kUse] && flags[kScissors]) {
		if (!command.stock(kScissors))
			return kNoAction;
		cut();
		return hedge.skipCutMessage ? kSilent : kScissorsReply;
	}
	if (flags[kUse] && flags[kCamera]) {
		if (!command.stock(kCamera) || !hedge.subject)
			return kNoAction;
		hedge.photo = 0xff;
		return kCameraReply;
	}
	return 0;
}

bool LongHedge::runCommand() {
	_room.banks.select(kUpperWindow, kTextBank);
	const uint16 message = reply();
	if (message) {
		if (message == kFoundRocks && !hideRocks())
			return false;
		if (message != kSilent) {
			_room.messages.clear(kLongHedge);
			_room.messages.show(kLongHedge, message);
		}
		_room.game.command.clearFlags();
	} else {
		Commands commands(_room.game, _room.motion, _room.pages, _room.messages, _room.input);
		commands.runShared(_room.banks);
	}
	_room.pages.resetMode();
	return true;
}

bool LongHedge::enter(const SceneData &data) {
	_data = data.room;
	_room.banks.select(kRoomWindow, kRoomBank);
	_room.banks.select(kUpperWindow, kAssetBank);
	buildMaze();
	if (!loadArt(data.assets) || !runCommand())
		return false;
	_room.wheels.reset();
	_exit = kOpening;
	_choosing = _finished = _redraw = false;
	_rockX = 0;
	_state.rocks = kHidden;
	if (!_room.game.slotReturned)
		_state.entry = 0;
	if (!startPath())
		return false;
	if (_room.music.available())
		_room.music.playTrack(kHedgeTrack);
	else if (!_room.music.playTheme(_room.game.clock, kHedgeTheme))
		return false;
	_room.pages.fade(_room.input, _data.subspan(_room.motion.odor ? kOdorPalette : kPathPalette, kPaletteSize));
	return true;
}

void LongHedge::leave() {
	_room.game.rescueEdges.remember(tiles());
	_room.game.garden.previous = _x;
	_room.music.silence(_room.sound);
	_room.pages.fade(_room.input);
	_room.pages.clearRoom(0);
	_finished = true;
}

bool LongHedge::step(byte second, const ControlSample &input) {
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
	_choosing = _room.wheels.update(controls, kLongHedge, game.clock.digits[Countdown::kSecondUnits],
								   actor.descending, actor.ascending);
	if (_choosing)
		return true;
	if (!runCommand())
		return false;
	if (game.slotRequest) {
		leave();
		return true;
	}
	eraseLudo();
	animateCall();
	updateLudo();
	if (!moveRocks())
		return false;
	actor.update(kLongHedge);
	_room.sprites.publish();
	steer();
	mark(_marker, kPlayerColor);
	if (_exit != kOpening) {
		game.selector = _exit;
		leave();
	} else if (_rebuild) {
		buildMaze();
		return startPath();
	} else if (_redraw) {
		return refresh();
	}
	return true;
}

} // namespace MSX2

} // namespace Labyrinth
