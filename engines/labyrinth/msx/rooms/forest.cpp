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

#include "labyrinth/msx/rooms/forest.h"

namespace Labyrinth {

namespace MSX2 {

namespace {

enum {
	kRoomBank = 5,
	kAssetBank = 26,
	kTextBank = 12,
	kForestTrack = 7,
	kArtStart = 0x114e,
	kForestPalette = 0x4f7,
	kOdorPalette = 0x517,
	kWallStart = 9,
	kOpeningStart = 1,
	kGround = 15,
	kPassageLeft = 0xa4,
	kPassageRight = 0xa5,
	kDoorRow = 11,
	kApproach = 112,
	kFireyStart = 0x170,
	kFireyY = 104,
	kFireyRange = 0x1010,
	kStopDistance = 16,
	kFireyStride = 8,
	kWorldMask = 0x7ff,
	kPauseTicks = 4,
	kCycleMask = 31,
	kOffsetBit = 32,
	kLeftFrames = 0x7a2,
	kRightFrames = 0x7a6,
	kBodyPatterns = 0xa28,
	kBodyColors = 0x15a8,
	kHeadPatterns = 0x11c8,
	kHeadColors = 0x1968,
	kInitialSpeed = 0xf0,
	kFinalSpeed = 0x10,
	kHiddenY = 0xf0,
	kCallOff = 0xb187,
	kCallOn = 0xacfc,
	kFarCall = 0xb158,
	kFireyReply = 0xb160,
	kCameraPtr = 0x622,
	kRetryCameraPtr = 0x6c8,
	kCallLudo = 0xb2fb,
	kCallJareth = 0xb2d9,
	kHitFirey = 0xb177,
	kOfferPhoto = 0xb19a,
	kTradeReply = 0xb1a8,
	kOtherCamera = 0xb252,
	kNoAction = 0xa16d,
	kFoundHead = 0xb1bf,
	kFoundHand = 0xb1e8,
	kFoundLeg = 0xb208,
	kThrowLimb = 0xb2cc,
	kPartsTaken = 0x80,
	kThrowHead = 1
};

const byte kLegend[][2] = {{40, 104}, {112, 112}, {136, 120}, {32, 128}, {144, 136}, {152, 144}};
const uint16 kHeadReplies[] = {0xb2bc, 0xb281, 0xb296, 0xa02e};

} // namespace

void Forest::buildForest() {
	static const byte blocks[] = {4, 3, 7, 2, 1, 9};
	byte *tile = _tiles;
	for (uint i = 0; i < ARRAYSIZE(blocks); ++i) {
		const uint width = blocks[i] * 6;
		const uint opening = i + 1 == ARRAYSIZE(blocks) ? 0 : 8;
		for (uint x = 0; x < width + opening; ++x) {
			const byte base = x < width ? kWallStart + x % 6 : kOpeningStart + x - width;
			for (uint y = 0; y < 6; ++y)
				*tile++ = y * kColumns;
			for (uint y = 0; y < 6; ++y)
				*tile++ = base + y * kColumns;
			for (uint y = 0; y < 4; ++y)
				*tile++ = kGround + y * kColumns;
		}
	}
}

void Forest::draw() {
	for (uint i = 0; i < 2; ++i)
		_room.pages.drawTileColumns(tiles().subspan(_section * kSectionSize, kSectionSize), 4, kRows, 0);
}

void Forest::startPath() {
	static const byte sections[] = {0, 0, 1, 2, 3, 5};
	_rebuild = false;
	if (!_room.game.slotReturned)
		_section = _state.entry < ARRAYSIZE(sections) ? sections[_state.entry] : 0;
	_room.game.garden.seedLow = 0xc0 + _section * (kSectionSize >> 8);
	for (byte page = 0; page < 2; ++page) {
		_room.pages.selectPages(1 - page, page);
		_room.sprites.reset();
		draw();
	}
	_room.motion.init(kForest);
	_state.firey = kFireyStart;
}

bool Forest::atPassage() const {
	const byte tile = _tiles[_section * kSectionSize + ((2 * _room.motion.x) | kDoorRow)];
	return tile == kPassageLeft || tile == kPassageRight;
}

byte Forest::halfSection() const {
	return 2 * _section + (_room.motion.x >= kScreenWidth / 2);
}

void Forest::inspectExit() {
	static const byte exits[] = {0, 0, 0, 1, 0, 0, 0, 3, 2, 0, 0, 0};
	if (atPassage())
		_room.game.garden.seedHigh = _state.exit = exits[halfSection()];
}

void Forest::steer() {
	static const byte entries[] = {0, 5, 0, 4, 0, 0, 1, 4, 2, 0, 0, 0};
	const Motion &actor = _room.motion;
	const byte *held = _room.input._controls.held;
	if (held[kUp]) {
		if (actor.y < kApproach && atPassage() && entries[halfSection()]) {
			_state.entry = entries[halfSection()];
			_rebuild = true;
		}
	} else if (!held[kDown]) {
		if (held[kRight] ? actor.wrappedRight : held[kLeft] && actor.wrappedLeft) {
			_section = (_section + (held[kRight] ? 1 : kSections - 1)) % kSections;
			_redraw = true;
		}
	}
}

uint16 Forest::fireyTarget(uint16 player) const {
	if (_state.pursuing)
		return player;
	const Motion &actor = _room.motion;
	if ((actor.tick & kCycleMask) < kPauseTicks)
		return _state.firey;
	if (actor.tick & kOffsetBit)
		return player + (actor.y << 8) + actor.x + 16 * (actor.tick & 15);
	return player - kScreenWidth;
}

bool Forest::updateFirey() {
	const Motion &actor = _room.motion;
	const uint16 player = _section * kScreenWidth + actor.x;
	const uint16 target = fireyTarget(player);
	_state.nearby = ABS(int(_state.firey) - player) < kFireyRange;
	const byte previousX = byte(_state.firey);
	const int delta = int(target) - _state.firey;
	if (ABS(delta) < kStopDistance)
		_state.pursuing = false;
	else
		_state.firey = (_state.firey + (delta < 0 ? -kFireyStride : kFireyStride)) & kWorldMask;
	if ((_state.firey >> 8) != _section || actor.wrappedLeft || actor.wrappedRight) {
		_room.sprites.clearGroup(actor.otherSlot);
		return true;
	}
	_room.sprites._layout = kVertical;
	_room.sprites.place(actor.otherSlot, byte(_state.firey), kFireyY);
	byte frame = 0;
	const uint16 posePosition = _section * kScreenWidth + previousX;
	if (ABS(int(target) - posePosition) < kStopDistance)
		_state.pursuing = false;
	else
		frame = _data[(delta < 0 ? kLeftFrames : kRightFrames) + (actor.tick & 3)];
	return _room.sprites.uploadFrame(actor.otherSlot, frame, _data.subspan(kBodyColors), _data.subspan(kBodyPatterns));
}

bool Forest::throwHead() {
	const byte x = _room.motion.x;
	byte y = _room.motion.y;
	byte speed = kInitialSpeed;
	_room.sprites._layout = kCompact;
	do {
		y += ++speed;
		_room.sprites.place(0, x, speed == kFinalSpeed ? byte(kHiddenY) : y);
		if (!_room.sprites.uploadFrame(0, 0, _data.subspan(kHeadColors), _data.subspan(kHeadPatterns)))
			return false;
		_room.sprites.publish();
		_room.input.showFrame();
	} while (speed != kFinalSpeed);
	_room.game.secret.fromRight = speed != 0;
	return true;
}

void Forest::say(uint16 message) {
	_room.messages.clear(kForest);
	_room.messages.show(kForest, message);
}

uint16 Forest::reply() {
	CommandState &command = _room.game.command;
	const byte *flags = command.flags;
	const bool same = _section == (_state.firey >> 8);
	if (flags[kCall]) {
		if (flags[kFirey]) {
			if (same) {
				_state.called = !_state.called;
				return _state.called ? kCallOn : kCallOff;
			}
			_state.pursuing = true;
			say(kFarCall);
			_room.input.waitOrSkip();
			say(kFireyReply);
			_room.input.waitOrSkip();
			return _data.getUint16LEAt(kCameraPtr);
		}
		if (flags[kLudo])
			return kCallLudo;
		if (flags[kJareth])
			return kCallJareth;
	}
	if (flags[kFirey] && same) {
		if (flags[kAsk])
			return kFireyReply;
		if (_state.nearby && flags[kHit])
			return kHitFirey;
	}
	if (flags[kGive]) {
		byte &cameras = command.stock(kCamera);
		if (_room.game.hedge.photo && flags[kCamera]) {
			if (!cameras)
				return kNoAction;
			--cameras;
			_state.trade = ~cameras;
			say(kOfferPhoto);
			_room.input.waitOrSkip();
			return kTradeReply;
		}
		_state.alternate = !_state.alternate;
		if (flags[kCamera]) {
			if (!cameras)
				return kNoAction;
			return _state.alternate ? uint16(kOtherCamera) : _data.getUint16LEAt(kRetryCameraPtr);
		}
	}
	if (flags[kTake] && _state.trade && same && _state.nearby) {
		++_state.parts;
		if (_state.parts < 2) {
			++command.stock(kHead);
			return kFoundHead;
		}
		if (_state.parts == 2) {
			++command.stock(kHand);
			return kFoundHand;
		}
		if (_state.parts == 3) {
			++command.stock(kLeg);
			return kFoundLeg;
		}
		_state.parts = kPartsTaken;
	}
	if (flags[kThrow]) {
		if (flags[kHead])
			return kThrowHead;
		if (flags[kHand] || flags[kLeg])
			return kThrowLimb;
	}
	return 0;
}

bool Forest::runCommand() {
	_room.banks.select(kUpperWindow, kTextBank);
	uint16 message = reply();
	if (message) {
		if (message == kThrowHead) {
			_room.messages.clear(kForest);
			if (!throwHead())
				return false;
			message = kHeadReplies[MIN<uint>(_state.exit, ARRAYSIZE(kHeadReplies) - 1)];
		}
		say(message);
		_room.game.command.clearFlags();
	} else {
		Commands commands(_room.game, _room.motion, _room.pages, _room.messages, _room.input);
		commands.runShared(_room.banks);
	}
	_room.pages.resetMode();
	return true;
}

bool Forest::enter(const SceneData &data) {
	_data = data.room;
	_room.banks.select(kRoomWindow, kRoomBank);
	_room.banks.select(kUpperWindow, kAssetBank);
	buildForest();
	_room.pages.selectPages(0, kPatternPage);
	if (data.assets.size() <= kArtStart || !_room.pages.unpackTiles(data.assets.subspan(kArtStart), 0))
		return false;
	byte sourceY = 0;
	for (const auto &tile : kLegend)
		_room.pages.copyStripTile(tile[0], tile[1], sourceY);
	if (!runCommand())
		return false;
	_room.wheels.reset();
	_choosing = _finished = _redraw = false;
	_room.motion.blockLeft = _room.motion.blockRight = false;
	startPath();
	if (_room.music.available())
		_room.music.playTrack(kForestTrack);
	else if (!_room.music.playTheme(_room.game.clock, kForestTrack))
		return false;
	_room.pages.fade(_room.input, _data.subspan(_room.motion.odor ? kOdorPalette : kForestPalette, kPaletteSize));
	return true;
}

void Forest::leave() {
	_room.game.rescueEdges.remember(tiles());
	_room.music.silence(_room.sound);
	_room.pages.fade(_room.input);
	_room.pages.clearRoom(0);
	_finished = true;
}

bool Forest::step(byte second, const ControlSample &input) {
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
		inspectExit();
	Motion &actor = _room.motion;
	_choosing = _room.wheels.update(controls, kForest, game.clock.digits[Countdown::kSecondUnits],
								   actor.descending, actor.ascending);
	if (_choosing)
		return true;
	if (!runCommand())
		return false;
	if (game.slotRequest) {
		leave();
		return true;
	}
	actor.update(kForest);
	if (!updateFirey())
		return false;
	_room.sprites.publish();
	steer();
	if (_rebuild) {
		if (_state.exit) {
			if (_state.exit == 3)
				game.selector = kLongHedge;
			else
				game.selector = _state.exit == 2 ? kWiseMansGarden : kBogOfEternalStench;
			leave();
		} else {
			buildForest();
			startPath();
		}
	} else if (_redraw) {
		draw();
		_redraw = false;
	}
	return true;
}

} // namespace MSX2

} // namespace Labyrinth
