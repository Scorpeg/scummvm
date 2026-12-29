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

#include "labyrinth/msx/rooms/goblin_castle.h"

namespace Labyrinth {

namespace MSX2 {

namespace {

enum {
	kRoomBank = 9,
	kAssetBank = 31,
	kTextBank = 12,
	kGuardBank = 16,
	kCastleTheme = 10,
	kCastleTrack = 7,
	kArtStart = 0xad2,
	kPalette = 0x3c5,
	kOdorPalette = 0x3e5,
	kGuardPoses = 0xe50,
	kGuardPatterns = 0xa240,
	kGuardColors = 0xa9e0,
	kShotPatterns = 0xe60,
	kShotColors = 0x11c0,
	kStonePatterns = 0x1bf8,
	kStoneColors = 0x1d30,
	kGuardSlot = 24,
	kStoneSlot = 8,
	kShotSlot = 0,
	kGuardY = 71,
	kHiddenY = 239,
	kGuardPause = 8,
	kGuardStep = 4,
	kGuardMin = 8,
	kGuardMax = 232,
	kGuardStart = 120,
	kGuardHits = 5,
	kWindowSize = 16,
	kWindowEnd = 30,
	kWindowChance = 8,
	kWindowColor = 0x11,
	kShotExpiry = 72,
	kShotHidden = 232,
	kRisingStone = 12,
	kHighStone = 15,
	kLevelStone = 18,
	kFallingStone = 21,
	kHelmetFrame = 24,
	kStoneDelay = 8,
	kStoneStart = 240,
	kStoneLimit = 192,
	kStoneY = 152,
	kMaxStones = 9,
	kStoneBundle = 3,
	kCastleTop = 120,
	kCastleBottom = 136,
	kDoorLeft = 120,
	kDoorRight = 136,
	kHandLeft = 160,
	kHandRight = 192,
	kThresholdY = 116,
	kVillageExit = 1,
	kUndergroundExit = 2,
	kTrap = 4,
	kCastleCell = 5,
	kNearHand = 1,
	kAtHand = 2,
	kThroughGate = 3,
	kNoAction = 0xa16d,
	kTooFar = 0xa19f,
	kSmell = 0xb9d1,
	kCallLudo = 0xb9e5,
	kPraiseLudo = 0xb3bf,
	kHitLudo = 0xb3fd,
	kCallRocks = 0xb360,
	kTakeRocks = 0xb3cb,
	kFull = 0xb3e3,
	kFirstThrow = 0xa958,
	kHandReply = 0xa4d7,
	kSilent = 1
};

const byte kWindows[][2] = {{16, 64}, {120, 64}, {224, 64}, {40, 112}, {200, 112}};
const byte kLegend[][2] = {
	{152, 8}, {56, 16}, {32, 24}, {16, 40}, {0, 48}, {144, 56}, {152, 64}, {88, 72},
	{32, 80}, {112, 96}, {40, 104}, {152, 120}, {56, 128}, {32, 136}, {48, 152}, {112, 160},
	{8, 168}, {88, 176}, {64, 184}, {104, 192}, {80, 208}, {64, 216}, {104, 224}, {48, 232}
};
const byte kWallRows[] = {145, 145, 145, 145, 112, 113, 114, 114, 147, 115, 177, 209, 84, 116, 86, 118, 144, 176, 208, 62};
const uint16 kDetails[][4] = {
	{69, 6, 8, 0}, {469, 6, 8, 0}, {250, 8, 6, 70},
	{41, 2, 2, 10}, {43, 2, 1, 110}, {302, 2, 2, 10}, {561, 2, 2, 10}, {563, 2, 1, 110},
	{102, 2, 2, 6}, {142, 2, 2, 8}, {462, 2, 2, 6}, {502, 2, 2, 8},
	{45, 2, 3, 66}, {305, 2, 3, 66}, {565, 2, 3, 66}, {186, 2, 2, 12}, {426, 2, 2, 12},
	{221, 3, 3, 14}, {361, 3, 3, 17}, {300, 2, 2, 142}, {409, 1, 2, 207},
	{414, 1, 2, 88}, {429, 1, 2, 89}, {196, 1, 1, 146}, {596, 1, 1, 146}, {282, 1, 2, 206}, {342, 1, 2, 206}
};

} // namespace

void GoblinCastle::stamp(uint start, byte width, byte height, byte tile) {
	for (uint x = 0; x < width; ++x)
		for (uint y = 0; y < height; ++y)
			_tiles[start + x * kRows + y] = tile + x + y * kColumns;
}

void GoblinCastle::buildMap() {
	for (uint x = 0; x < kColumns; ++x) {
		for (uint y = 0; y < kRows; ++y)
			_tiles[x * kRows + y] = kWallRows[y] + (y >= 10 && y < 16 ? x & 1 : 0);
	}
	for (const auto &part : kDetails)
		stamp(part[0], part[1], part[2], part[3]);
}

void GoblinCastle::draw() {
	_room.pages.drawTileColumns(tiles(), 2, kRows, 0);
}

byte GoblinCastle::roll() {
	const byte next = _state.seedLow + _state.seedHigh + _source.readRefresh();
	_state.seedLow = _state.seedHigh;
	_state.seedHigh = next;
	return next;
}

void GoblinCastle::resetGuards() {
	_state.guard = CastleGuard();
	_state.guard.x = kGuardStart;
	for (uint i = 0; i < ARRAYSIZE(_state.windows); ++i) {
		if (i == 3)
			_state.guard.left = roll() < 128;
		CastleWindow &window = _state.windows[i];
		window = CastleWindow();
		window.left = roll() < 128;
	}
}

void GoblinCastle::clearWindow(uint index) {
	const byte *pos = kWindows[index];
	_room.pages.fillBackRect(pos[0], pos[1], kWindowSize, kWindowSize, kWindowColor);
}

void GoblinCastle::updateWindow(uint index) {
	CastleWindow &window = _state.windows[index];
	if (window.defeated)
		return;
	if (!window.active) {
		if (roll() >= kWindowChance)
			return;
		window.left = !window.left;
		window.stage = 2;
		window.active = true;
	}
	window.delay = !window.delay;
	if (window.delay)
		return;
	const int progress = window.stage - kWindowSize;
	const byte reveal = MAX(0, -progress);
	const byte retreat = MAX(0, progress);
	const byte width = kWindowSize - ABS(progress);
	const byte source = window.left ? 192 + reveal : 176 + retreat;
	const byte dest = kWindows[index][0] + (window.left ? retreat : reveal);
	for (int page = 0; page < 2; ++page) {
		clearWindow(index);
		_room.pages.copyRectAndFlip(source, 0, dest, kWindows[index][1], width, kWindowSize);
	}
	if (window.stage == kWindowEnd) {
		clearWindow(index);
		_room.pages.flip();
		clearWindow(index);
		window.active = false;
		window.stage = 0;
	} else {
		window.stage += 2;
	}
}

bool GoblinCastle::updateGuard() {
	_room.banks.select(kUpperWindow, kGuardBank);
	CastleGuard &guard = _state.guard;
	if (roll() < 2) {
		guard.left = !guard.left;
		guard.pause = kGuardPause;
	}
	if (!guard.pause) {
		const byte next = guard.x + (guard.left ? -kGuardStep : kGuardStep);
		if (next > kGuardMin && next < kGuardMax) {
			guard.x = next;
		} else {
			guard.left = !guard.left;
			guard.pause = kGuardPause;
		}
	}
	const uint walk = guard.left ? 1 : 2;
	const uint action = guard.pause ? 0 : walk;
	if (guard.pause)
		--guard.pause;
	const byte frame = _data[kGuardPoses + action * 4 + (_room.motion.tick & 3)];
	_room.sprites.place(kGuardSlot, guard.x, guard.defeated ? kHiddenY : kGuardY);
	return _room.sprites.uploadFrame(kGuardSlot, frame, _room.banks.view(kGuardColors), _room.banks.view(kGuardPatterns));
}

void GoblinCastle::launch() {
	CastleShot &shot = _state.shot;
	if (shot.throwStone) {
		shot.throwStone = false;
		shot.helmet = false;
	} else if (shot.throwHelmet) {
		shot.throwHelmet = false;
		shot.helmet = true;
	} else {
		return;
	}
	if (shot.active)
		return;
	_room.music._psg.playEffect(kCastleShot);
	shot.active = true;
	shot.descending = false;
	shot.x = _room.motion.x;
	shot.y = _room.motion.y;
	shot.speed = shot.y < kCastleBottom ? -10 : -14;
	shot.cutoff = shot.y < kCastleBottom ? 6 : 5;
}

void GoblinCastle::checkHits() {
	CastleShot &shot = _state.shot;
	if (!shot.descending)
		return;
	auto hit = [&](byte x, byte y, byte radius) {
		return shot.x >= byte(x - radius) && shot.x <= byte(x + radius) &&
			   shot.y >= byte(y - 2) && shot.y <= byte(y + 2);
	};
	for (uint i = 0; i < ARRAYSIZE(kWindows); ++i) {
		CastleWindow &window = _state.windows[i];
		if (window.defeated || !window.active || window.stage <= 8 || window.stage >= 23 ||
				!hit(kWindows[i][0], kWindows[i][1], 4))
			continue;
		shot.active = false;
		window.defeated = true;
		_room.music._psg.playEffect(kWindowHit);
		clearWindow(i);
		_room.pages.flip();
		clearWindow(i);
	}
	CastleGuard &guard = _state.guard;
	if (guard.defeated || !hit(guard.x, kGuardY, 8))
		return;
	_room.music._psg.playEffect(kWindowHit);
	if (!shot.helmet) {
		shot.speed = shot.cutoff;
		if (++guard.hits != kGuardHits)
			return;
	}
	shot.active = false;
	guard.defeated = true;
}

void GoblinCastle::advanceShot() {
	CastleShot &shot = _state.shot;
	if (!++shot.speed)
		shot.descending = true;
	shot.y += shot.speed ? shot.speed : 255;
	if (shot.speed > shot.cutoff && shot.descending && shot.y >= kShotExpiry)
		shot.active = false;
	checkHits();
}

byte GoblinCastle::shotFrame() const {
	const CastleShot &shot = _state.shot;
	if (shot.helmet)
		return kHelmetFrame;
	if (shot.speed > 240 && shot.speed < 248)
		return kRisingStone;
	if (shot.speed >= 248 && shot.speed <= 252)
		return kHighStone;
	if (shot.speed >= 3 && shot.speed <= 15)
		return kFallingStone;
	return kLevelStone;
}

bool GoblinCastle::updateFight() {
	for (uint i = 0; i < ARRAYSIZE(kWindows); ++i)
		updateWindow(i);
	_room.sprites._layout = kCompact;
	if (!updateGuard())
		return false;
	launch();
	const CastleShot &shot = _state.shot;
	const byte x = shot.active ? shot.x : kGuardColors >> 8;
	if (shot.active)
		advanceShot();
	_room.sprites.place(kShotSlot, x, shot.active ? shot.y : byte(kShotHidden));
	return _room.sprites.uploadFrame(kShotSlot, shotFrame(), _data.subspan(kShotColors), _data.subspan(kShotPatterns));
}

bool GoblinCastle::placeStones(byte x, byte y) {
	_room.motion.walkFrame = 0;
	_room.sprites._layout = kCompact;
	_room.sprites.place(kStoneSlot, x, y);
	return _room.sprites.uploadFrame(kStoneSlot, 0, _data.subspan(kStoneColors), _data.subspan(kStonePatterns));
}

bool GoblinCastle::moveStones() {
	if (!_stoneTick)
		return true;
	if (_stoneTick < kStoneDelay) {
		if (++_stoneTick == 2) {
			_room.music._psg.playEffect(kRockCall);
			_available = true;
			_stoneX = kStoneStart;
		}
	} else if (_available) {
		_room.music._psg.playEffect(kMovingStones);
		if (!placeStones(_stoneX, kStoneY))
			return false;
		_stoneX -= 2;
		if (_stoneX < kStoneLimit)
			_stoneTick = _stoneX = 0;
	}
	return true;
}

void GoblinCastle::openPassage() {
	_room.motion.walkFrame = 0;
	bool clear = _state.guard.defeated;
	for (const CastleWindow &window : _state.windows)
		clear &= window.defeated;
	_route = clear ? kUndergroundExit : (roll() >> 7);
	stamp(291, 4, 5, 26);
	draw();
	draw();
	_open = true;
}

uint16 GoblinCastle::reply() {
	Adventure &game = _room.game;
	CommandState &command = game.command;
	const byte *flags = command.flags;
	if (flags[kOpen] && flags[kDoor]) {
		_route = kTrap;
		return kSilent;
	}
	if (game.rescuedLudo) {
		if (flags[kLudo]) {
			if (flags[kCall]) {
				if (_room.motion.odor)
					return kSmell;
				game.hedge.subject = 0xff;
				game.faces.seedHigh = 1;
				return kCallLudo;
			}
			if (flags[kPraise])
				return game.hedge.subject ? kPraiseLudo : kTooFar;
			if (flags[kHit])
				return game.hedge.subject ? kHitLudo : kTooFar;
		}
		if (flags[kCall] && flags[kRock]) {
			if (!game.hedge.subject)
				return kNoAction;
			_stoneTick = 1;
			return kCallRocks;
		}
		if (flags[kTake] && _available) {
			byte &count = command.stock(kStone);
			if (count == kMaxStones)
				return kFull;
			count += kStoneBundle;
			if (count > kMaxStones)
				count = kMaxStones;
			_available = false;
			placeStones(kHiddenY, kHiddenY);
			return kTakeRocks;
		}
	}
	if (flags[kThrow] && (flags[kStone] || flags[kHelmet])) {
		const bool stone = flags[kStone];
		byte &count = command.stock(stone ? kStone : kHelmet);
		if (!count)
			return kNoAction;
		--count;
		_room.motion.requestSequence = true;
		if (stone) {
			_state.shot.throwStone = true;
			if (!_state.thrown) {
				_state.thrown = true;
				return kFirstThrow;
			}
		} else {
			_state.shot.throwHelmet = true;
		}
		return kSilent;
	}
	if (flags[kUse] && flags[kHand]) {
		openPassage();
		return _interaction == kNearHand ? kHandReply : kSilent;
	}
	return 0;
}

void GoblinCastle::runCommand() {
	_room.banks.select(kUpperWindow, kTextBank);
	const uint16 message = reply();
	if (message) {
		if (message != kSilent) {
			_room.motion.walkFrame = 0;
			_room.messages.clear(kGoblinCastle);
			_room.messages.show(kGoblinCastle, message);
		}
		_room.game.command.clearFlags();
	} else {
		Commands commands(_room.game, _room.motion, _room.pages, _room.messages, _room.input);
		commands.runShared(_room.banks);
	}
	_room.pages.resetMode();
}

void GoblinCastle::checkExit() {
	Adventure &game = _room.game;
	const Motion &actor = _room.motion;
	_interaction = 0;
	if (_room.input._controls.held[kUp]) {
		if (actor.x >= kDoorLeft && actor.x < kDoorRight && actor.y < kThresholdY && _open)
			_interaction = kThroughGate;
		else if (actor.x >= kHandLeft && actor.x < kHandRight)
			_interaction = actor.y < kThresholdY ? kAtHand : kNearHand;
	}
	if (_interaction == kThroughGate) {
		if (_route == kUndergroundExit)
			game.selector = kUnderground;
		else
			game.selector = _route == kVillageExit ? kGoblinVillage : kWiseMansGarden;
		leave();
	} else if (_route == kTrap) {
		game.selector = kCapture;
		game.captureScene = kGoblinCastle;
		game.captureReturn = kCastleCell;
		leave();
	}
}

bool GoblinCastle::enter(const SceneData &data) {
	_room.banks.select(kRoomWindow, kRoomBank);
	_room.banks.select(kUpperWindow, kAssetBank);
	_data = data.room;
	if (_data.size() < kStoneColors + Sprites::kFrameSize / 2 || data.assets.size() <= kArtStart)
		return false;
	_interaction = _route = _stoneTick = _room.game.hedge.subject = 0;
	_room.game.faces.seedLow = _room.game.faces.seedHigh = 0;
	_room.game.village.seedLow = _room.game.village.seedHigh = 0;
	_open = _available = false;
	Motion &actor = _room.motion;
	actor.blockLeft = actor.blockRight = true;
	if (!_room.game.slotReturned)
		resetGuards();
	buildMap();
	_room.pages.selectPages(0, kPatternPage);
	if (!_room.pages.unpackTiles(data.assets.subspan(kArtStart), 0))
		return false;
	byte sourceY = 0;
	for (const auto &tile : kLegend)
		_room.pages.copyStripTile(tile[0], tile[1], sourceY);
	runCommand();
	_room.wheels.reset();
	_choosing = _finished = false;
	if (_room.music.available())
		_room.music.playTrack(kCastleTrack);
	else if (!_room.music.playTheme(_room.game.clock, kCastleTheme))
		return false;
	for (byte page = 0; page < 2; ++page) {
		_room.pages.selectPages(page, 1 - page);
		_room.sprites.reset();
		draw();
	}
	actor.init(kGoblinCastle);
	actor.top = kCastleTop;
	actor.bottom = kCastleBottom;
	_room.pages.fade(_room.input, data.room.subspan(_room.motion.odor ? kOdorPalette : kPalette, kPaletteSize));
	return true;
}

void GoblinCastle::leave() {
	_room.music.silence(_room.sound);
	_room.pages.fade(_room.input);
	_room.pages.clearRoom(0);
	_finished = true;
}

bool GoblinCastle::step(byte second, const ControlSample &input) {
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
	_choosing = _room.wheels.update(controls, kGoblinCastle, game.clock.digits[Countdown::kSecondUnits],
								   actor.descending, actor.ascending);
	if (_choosing)
		return true;
	runCommand();
	if (game.slotRequest) {
		leave();
		return true;
	}
	if (!moveStones())
		return false;
	actor.update(kGoblinCastle);
	if (!updateFight())
		return false;
	_room.sprites.publish();
	checkExit();
	return true;
}

} // namespace MSX2

} // namespace Labyrinth
