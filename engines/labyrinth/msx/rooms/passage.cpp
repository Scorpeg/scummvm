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

#include "labyrinth/msx/rooms/passage.h"

namespace Labyrinth {

namespace MSX2 {

namespace {

enum {
	kRoomBank = 1,
	kGuardBank = 25,
	kHandsBank = 20,
	kGuardPalette = 0xf91,
	kHandsPalette = 0x170b,
	kGuardTheme = 2,
	kHandsTheme = 3,
	kGuardTrack = 7,
	kHandsTrack = 4,
	kTopExit = 8,
	kBottomExit = 144
};

} // namespace

void PassageRoom::draw() {
	_room.pages.drawTileColumns(tiles(), 4, kRows, 0);
}

void PassageRoom::say(uint16 message) {
	_room.messages.clear(_scene);
	_room.messages.show(_scene, message);
}

void PassageRoom::handleCommand() {
	_room.banks.select(kUpperWindow, kTextBank);
	const bool local = _scene == kHelpingHands ? handsCommand() : guardCommand();
	if (local)
		_room.game.command.clearFlags();
	if (!local || _scene == kHelpingHands) {
		Commands commands(_room.game, _room.motion, _room.pages, _room.messages, _room.input);
		commands.runShared(_room.banks);
	}
	_room.pages.resetMode();
}

bool PassageRoom::enter(const SceneData &data) {
	_scene = Scene(_room.game.selector);
	if (_scene != kAlphAndRalph && _scene != kHelpingHands)
		return false;
	const bool hands = _scene == kHelpingHands;
	_finished = _choosing = false;
	_room.banks.select(kRoomWindow, kRoomBank);
	_room.banks.select(kUpperWindow, hands ? kHandsBank : kGuardBank);
	if (!(hands ? enterHands(data.assets) : enterGuards(data.assets)))
		return false;
	_room.wheels.reset();
	if (!hands)
		draw();
	for (byte i = 0; i < 2; ++i) {
		const byte page = hands ? i ^ 1 : i;
		_room.pages.selectPages(page, page ^ 1);
		_room.sprites.reset();
		draw();
	}
	_room.motion.init(_scene);
	if (hands)
		_room.motion.passage = true;
	if (_room.music.available())
		_room.music.playTrack(hands ? kHandsTrack : kGuardTrack);
	else if (!_room.music.playTheme(_room.game.clock, hands ? kHandsTheme : kGuardTheme))
		return false;
	if (hands)
		_room.pages.resetMode();
	else
		visitGuards();
	_room.pages.fade(_room.input, data.room.subspan(hands ? kHandsPalette : kGuardPalette, kPaletteSize));
	return true;
}

void PassageRoom::leave() {
	_room.music.silence(_room.sound);
	_room.pages.fade(_room.input);
	_room.pages.clearRoom(0);
	if (_scene == kHelpingHands)
		_room.motion.passage = false;
	_finished = true;
}

bool PassageRoom::step(byte second, const ControlSample &input) {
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
	_choosing = _room.wheels.update(controls, _scene, game.clock.digits[Countdown::kSecondUnits],
								   actor.descending, actor.ascending);
	if (_choosing)
		return true;
	handleCommand();
	if (game.slotRequest) {
		leave();
		return true;
	}
	actor.update(_scene);
	_room.sprites.publish();
	if (_scene == kHelpingHands) {
		if (actor.ascending || actor.descending)
			animateHands();
		if (actor.y >= kTopExit && actor.y < kBottomExit)
			return true;
		game.selector = actor.y < kTopExit ? kStoneCorridor : kAlphAndRalph;
	} else {
		turnGuard(kLeftGuard);
		turnGuard(kRightGuard);
		if (!guardExit())
			return true;
	}
	leave();
	return true;
}

} // namespace MSX2

} // namespace Labyrinth
