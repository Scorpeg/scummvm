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

#include "labyrinth/msx/rooms/outer_wall.h"

namespace Labyrinth {

namespace MSX2 {

namespace {

enum {
	kRoomBank = 1,
	kStripBank = 11,
	kTextBank = 12,
	kHoggleBank = 15,
	kWallBank = 22,
	kLogTiles = 0x440,
	kWallPalette = 0x7f1,
	kStripSource = 0xa974,
	kKeepCommand = 0xffff,
	kStripStart = 0x2400,
	kStripLength = 0x1800,
	kWallTrack = 6,
	kWallTheme = 1,
	kWalkFrames = 0x18d2,
	kAltFrames = 0x18d6,
	kHogglePatterns = 0x7a88,
	kHoggleColors = 0x7e48,
	kHoggleStep = 4,
	kHoggleReach = 16,
	kFleeTarget = 8,
	kFleeLimit = 13,
	kLastSection = MapPosition::kWallSections - 1,
	kLastPosition = 239,
	kPlayerStart = 0x5640,
	kPlayerTop = 0x5540,
	kPlayerBottom = 0x56c0,
	kLogStart = 0x5676,
	kStoneStart = 0x5604,
	kLastMarker = 126,
	kMarkerGap = 29,
	kMarkerErase = 0xdd,
	kPlayerColor = 0x22,
	kLogColor = 0x33,
	kStoneColor = 0x77,
	kStripTile = 0x76,
	kLogStrip = 12,
	kStoneStrip = 19,
	kTopBrick = 9,
	kEvenBrick = 54,
	kOddBrick = 86,
	kMiddleBrick = 10,
	kBottomBrick = 16,
	kFloorTile = 103,
	kGroundTile = 22,
	kStoneTile = 102,
	kFirstOpening = 0x61,
	kLastOpening = 0x64,
	kDoorRow = 11,
	kDoorApproach = 112,
	kDoorExit = 104,
	kThroughDoor = 2,
	kBlankAttributes = 0x7680,
	kNoHoggle = 0xa19f,
	kGiveHoggle = 0xa349,
	kGreeting = 0xa544,
	kPraiseHoggle = 0xa5c0,
	kFoundLog = 0xa5dd,
	kFoundStone = 0xa604,
	kHitHogglePtr = 0xa50,
	kCallHoggle = 0xa629
};

const uint16 kAnswers[] = {0xa57a, 0xa595, 0xa5aa};
const byte kGates[] = {3, 9, 16, 21, 27};
const byte kLegend[][2] = {
	{152, 72}, {56, 80}, {32, 88}, {88, 104}, {0, 112}, {8, 120},
	{192, 128}, {136, 136}, {64, 144}, {104, 152}, {152, 160}, {56, 168}
};

} // namespace

void Hoggle::move(Adventure &game) {
	uint16 position = (section << 8) | x;
	uint16 goal = target;
	if (!goal) {
		goal = position;
		if (praised)
			praised = game.hitHoggle = false;
		if (game.hitHoggle) {
			if (position < kFleeLimit)
				position = (kLastSection << 8) | kLastPosition;
			goal = kFleeTarget;
		}
	}
	walking = position >= uint16(goal + 2);
	if (walking) {
		position -= kHoggleStep;
		section = (position >> 8) & 7;
		x = byte(position);
	}
}

bool Hoggle::update(RoomServices &room, byte playerSection, Bytes data) {
	if (room.game.selector != kOuterWall)
		return true;
	room.banks.select(kMiddleWindow, kHoggleBank);
	room.banks.select(kUpperWindow, kHoggleBank + 1);
	move(room.game);
	const Motion &actor = room.motion;
	visible = section == playerSection && !actor.wrappedLeft && !actor.wrappedRight;
	if (!visible) {
		room.sprites.clearGroup(actor.otherSlot);
		return true;
	}
	room.sprites._layout = kVertical;
	room.sprites.place(actor.otherSlot, x, y);
	const byte phase = actor.tick & 3;
	byte frame = 0;
	if (walking)
		frame = data[kWalkFrames + phase];
	else if (alternate)
		frame = data[kAltFrames + phase];
	close = ABS(int(x) - actor.x) < kHoggleReach;
	byte patterns[Sprites::kFrameSize];
	byte colors[Sprites::kFrameSize / 2];
	auto copyFrame = [&](byte *dest, uint16 source, uint count) {
		while (count) {
			const Bytes bytes = room.banks.view(source);
			const uint size = MIN<uint>(count, bytes.size());
			memcpy(dest, bytes.data(), size);
			source += size;
			dest += size;
			count -= size;
		}
	};
	copyFrame(colors, kHoggleColors + frame * 32, sizeof(colors));
	copyFrame(patterns, kHogglePatterns + frame * 64, sizeof(patterns));
	return room.sprites.uploadFrame(actor.otherSlot, 0, Bytes(colors, sizeof(colors)), Bytes(patterns, sizeof(patterns)));
}

void OuterWall::makeStrip(uint strip, bool gate, bool log, bool stone) {
	byte *dest = _tiles + strip * kStripSize;
	for (uint x = 0; x < kStripWidth; ++x) {
		for (uint row = 0; row < 3; ++row)
			*dest++ = kTopBrick + row * kColumns;
		*dest++ = x & 1 ? kOddBrick : kEvenBrick;
		for (uint row = 0; row < 4; ++row)
			*dest++ = kMiddleBrick + x + row * kColumns;
		for (uint row = 0; row < 4; ++row)
			*dest++ = (gate ? 0 : kBottomBrick) + x + row * kColumns;
		for (uint row = 0; row < 3; ++row)
			*dest++ = log ? _data[kLogTiles + x * 3 + row] : kFloorTile + row;
		*dest++ = stone && !x ? kStoneTile : kGroundTile;
	}
}

void OuterWall::buildMap() {
	for (uint strip = 0; strip < kStrips; ++strip) {
		bool gate = false;
		for (byte index : kGates)
			gate |= strip == index;
		makeStrip(strip, gate, strip == kLogStrip && !_room.game.logTaken,
				  strip == kStoneStrip && !_room.game.stoneTaken);
	}
}

void OuterWall::drawSection() {
	_room.pages.drawTileColumns(tiles().subspan(_section * kSectionSize, kSectionSize), 4, kRows, 0);
}

void OuterWall::drawStrip() {
	byte strip[kColumns];
	memset(strip, kStripTile, sizeof(strip));
	_room.pages.drawTileColumns(Bytes(strip, sizeof(strip)), 21, 1, 0);
}

void OuterWall::redraw() {
	if (!_redraw)
		return;
	mark(_log.address, kMarkerErase);
	mark(_stone.address, kMarkerErase);
	drawSection();
	drawSection();
	_redraw = false;
	drawStrip();
	drawStrip();
	_room.pages.resetMode();
}

void OuterWall::mark(uint16 address, byte pair) {
	for (uint page = 0; page < 2; ++page)
		_room.pages.page(page)[address] = pair;
	_room.pages.setActive(0);
}

void OuterWall::shift(MapMarker &marker, int delta) {
	mark(marker.address, kMarkerErase);
	if (!marker.offset && byte(marker.address) != (delta < 0 ? 0 : kLastMarker)) {
		marker.address += delta;
		return;
	}
	marker.offset += delta;
	if (ABS(marker.offset) == kMarkerGap) {
		marker.offset = 0;
		marker.address = (marker.address & 0xff00) | (delta < 0 ? kLastMarker : 0);
	}
}

uint OuterWall::column() const {
	return _section * kSectionSize + 2 * _room.motion.x;
}

void OuterWall::updateMarkers() {
	const Motion &actor = _room.motion;
	const byte *held = _room.input._controls.held;
	if (held[kRight] || held[kLeft]) {
		const bool right = held[kRight] != 0;
		if (right ? actor.wrappedRight : actor.wrappedLeft) {
			_section = right ? (_section == kLastSection ? 0 : _section + 1)
							 : (_section ? _section - 1 : kLastSection);
			_redraw = true;
		}
		shift(_log, right ? -1 : 1);
		shift(_stone, right ? -1 : 1);
	} else if (held[kUp]) {
		if (actor.y < kDoorApproach) {
			const byte tile = _tiles[column() | kDoorRow];
			if (tile < kFirstOpening || tile > kLastOpening)
				_opening = 0;
			else
				_opening = actor.y == kDoorExit ? kThroughDoor : 1;
		}
		if (_player != kPlayerTop) {
			mark(_player, kMarkerErase);
			_player -= kRowBytes;
		}
	} else if (held[kDown] && _player != kPlayerBottom) {
		mark(_player, kMarkerErase);
		_player += kRowBytes;
	}
	if (!_room.game.logTaken && !_log.offset)
		mark(_log.address, kLogColor);
	if (!_room.game.stoneTaken && !_stone.offset)
		mark(_stone.address, kStoneColor);
	mark(_player, kPlayerColor);
}

bool OuterWall::take(bool log) {
	Adventure &game = _room.game;
	bool &taken = log ? game.logTaken : game.stoneTaken;
	const uint strip = log ? kLogStrip : kStoneStrip;
	if (taken || column() / 256 != strip * kStripSize / 256)
		return false;
	makeStrip(strip, false, false, false);
	drawSection();
	drawSection();
	taken = true;
	mark(log ? _log.address : _stone.address, kMarkerErase);
	_room.music._psg.playEffect(kPickupSound);
	if (log)
		++game.command.stock(kLog);
	else
		game.command.stock(kStone) = 1;
	return true;
}

uint16 OuterWall::reply() {
	Adventure &game = _room.game;
	const byte *flags = game.command.flags;
	if (flags[kAsk]) {
		if (!flags[kHoggle])
			return 0;
		if (!_hoggle.visible)
			return kNoHoggle;
		const byte answer = ++game.hoggleReply;
		if (answer <= 2)
			return kAnswers[answer == 2 ? 1 : 0];
		game.hoggleReply = 0;
		return kAnswers[2];
	}
	if (flags[kPraise]) {
		if (!flags[kHoggle])
			return 0;
		if (!_hoggle.visible)
			return kNoHoggle;
		if (!game.hitHoggle)
			return kPraiseHoggle;
		game.hitHoggle = false;
		_hoggle.praised = true;
		return kKeepCommand;
	}
	if (flags[kTake]) {
		if (take(true))
			return kFoundLog;
		return take(false) ? kFoundStone : 0;
	}
	if (!flags[kHoggle])
		return 0;
	if (flags[kCall])
		return _hoggle.visible ? kCallHoggle : kNoHoggle;
	if (flags[kHit]) {
		if (!_hoggle.visible || !_hoggle.close)
			return kNoHoggle;
		game.hitHoggle = true;
		return _data.getUint16LEAt(kHitHogglePtr);
	}
	return flags[kGive] && _hoggle.visible && _hoggle.close ? kGiveHoggle : 0;
}

void OuterWall::runCommand() {
	Adventure &game = _room.game;
	_room.banks.select(kUpperWindow, kTextBank);
	if (!game.greetedHoggle && _hoggle.visible) {
		_room.messages.clear(kOuterWall);
		_room.messages.show(kOuterWall, kGreeting);
		game.greetedHoggle = true;
	}
	const uint16 message = reply();
	if (!message) {
		Commands commands(game, _room.motion, _room.pages, _room.messages, _room.input);
		commands.runShared(_room.banks);
	} else if (message != kKeepCommand) {
		_room.messages.clear(kOuterWall);
		_room.messages.show(kOuterWall, message);
		game.command.clearFlags();
	}
	_room.pages.resetMode();
}

bool OuterWall::enter(const SceneData &data) {
	Pages &pages = _room.pages;
	Adventure &game = _room.game;
	_data = data.room;
	_opening = 0;
	_redraw = _finished = _choosing = false;
	_room.motion.blockLeft = _room.motion.blockRight = false;
	_room.banks.select(kRoomWindow, kRoomBank);
	_room.banks.select(kUpperWindow, kWallBank);
	pages.clearRoom(0);
	buildMap();
	pages.setBorder(1);
	pages.selectPages(0, kPatternPage);
	if (!pages.unpackTiles(data.assets, 0))
		return false;
	memset(pages.active() + kPageSize / 4, 0, kPageSize / 4);
	_room.banks.select(kUpperWindow, kStripBank);
	if (!pages.unpackTiles(_room.banks.view(kStripSource), kStripStart, kStripLength))
		return false;
	byte sourceY = 0;
	for (const auto &tile : kLegend)
		pages.copyStripTile(tile[0], tile[1], sourceY);
	if (!_room.game.slotReturned) {
		_player = kPlayerStart;
		_log = {kLogStart, 0};
		_stone = {kStoneStart, 0};
	}
	game.enterOuterWall(_data);
	if (_room.music.available())
		_room.music.playTrack(kWallTrack);
	else if (!_room.music.playTheme(game.clock, kWallTheme))
		return false;
	for (byte page = 0; page < 2; ++page) {
		pages.selectPages(page, page ^ 1);
		_room.sprites.reset();
		drawSection();
		drawStrip();
	}
	mark(_player, kPlayerColor);
	_room.wheels.reset();
	_room.motion.init(kOuterWall);
	_hoggle = Hoggle();
	_room.game.stone.nearGoblin = _hoggle.x != 0;
	_room.game.hedge.fromRight = _hoggle.y != 0;
	_room.sprites.publish();
	pages.resetMode();
	memset(pages.active() + kBlankAttributes, 0, 32);
	pages.fade(_room.input, _data.subspan(kWallPalette, kPaletteSize));
	return true;
}

void OuterWall::leave() {
	_room.music.silence(_room.sound);
	_room.pages.fade(_room.input);
	_room.pages.clearRoom(0);
	_finished = true;
}

bool OuterWall::step(byte second, const ControlSample &input) {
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
	_choosing = _room.wheels.update(controls, kOuterWall, game.clock.digits[Countdown::kSecondUnits],
								   actor.descending, actor.ascending);
	if (_choosing)
		return true;
	runCommand();
	if (game.slotRequest) {
		leave();
		return true;
	}
	actor.update(kOuterWall);
	if (!_hoggle.update(_room, _section, _data))
		return false;
	_room.sprites.publish();
	game.stone.nearGoblin = _hoggle.x != 0;
	_room.game.hedge.fromRight = _hoggle.y != 0;
	updateMarkers();
	game.stone.doorOffset = _player >> 8;
	if (_opening == kThroughDoor) {
		game.selector = kBrickHallway;
		leave();
	} else {
		redraw();
	}
	return true;
}

} // namespace MSX2

} // namespace Labyrinth
