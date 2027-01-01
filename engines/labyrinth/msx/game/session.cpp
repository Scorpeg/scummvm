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

#include "labyrinth/msx/game/session.h"

#include "labyrinth/msx/rooms/bog.h"
#include "labyrinth/msx/rooms/capture.h"
#include "labyrinth/msx/rooms/corridors.h"
#include "labyrinth/msx/rooms/door_knockers.h"
#include "labyrinth/msx/rooms/finale.h"
#include "labyrinth/msx/rooms/first_hedge.h"
#include "labyrinth/msx/rooms/forest.h"
#include "labyrinth/msx/rooms/goblin_castle.h"
#include "labyrinth/msx/rooms/long_hedge.h"
#include "labyrinth/msx/rooms/outer_wall.h"
#include "labyrinth/msx/rooms/passage.h"
#include "labyrinth/msx/rooms/rescue.h"
#include "labyrinth/msx/rooms/secret_corridor.h"
#include "labyrinth/msx/rooms/stone_corridor.h"
#include "labyrinth/msx/rooms/stone_faces.h"
#include "labyrinth/msx/rooms/underground.h"
#include "labyrinth/msx/rooms/upside_down.h"
#include "labyrinth/msx/rooms/village.h"
#include "labyrinth/msx/rooms/wise_garden.h"

namespace Labyrinth {

namespace MSX2 {

namespace {

enum {
	kOuterWallBank = 1,
	kOpeningBank = 17,
	kOpeningBanks = 3,
	kSaveRequest = 1
};

} // namespace

Session::Session(const Cartridge &cart, RoomServices &room, SessionHost &host, OpeningEvents &events) :
	_cart(cart), _room(room), _host(host), _opening(room.pages, cart.banks(kOpeningBank, kOpeningBanks), events) {
}

void Session::start(bool hasFm) {
	_stopped = false;
	_valid = true;
	_room.game.startGame(_room.pages, _room.music, hasFm);
	resetServices();
}

void Session::jumpToScene(Scene scene) {
	Adventure &game = _room.game;
	game.enterOuterWall(_cart.banks(kOuterWallBank));
	game.selector = scene;
	game.slotRequest = 0;
	game.clock.overrideCode = 0;
	_stopped = false;
	_valid = true;
	resetServices();
}

void Session::resetServices() {
	_room.banks.clearShadows();
	_room.music.resetState();
	_room.messages.resetTimer();
	_room.sprites.resetState();
	_room.input._controls = Controls();
	static_cast<MotionState &>(_room.motion) = MotionState();
}

bool Session::advance(bool restored) {
	if (!_stopped && _valid)
		dispatchScene(_cart, _room.game, *this, restored);
	_stopped = _stopped || _room.input.stopped();
	return _valid;
}

bool Session::poll(byte &second, ControlSample &input) {
	if (!_host.nextFrame(second)) {
		_stopped = true;
		return false;
	}
	_room.input.readControls(input);
	_stopped = _room.input.stopped();
	return !_stopped;
}

template<class Room>
bool Session::play(Room &&room, const SceneData &data) {
	if (!_room.game.slotReturned)
		_room.game.map = MapPosition();
	const MotionState motion = _room.motion;
	const byte pose = _room.sprites._pose;
	if (!room.enter(data))
		return false;
	if (_room.game.slotReturned) {
		static_cast<MotionState &>(_room.motion) = motion;
		_room.sprites._pose = pose;
		_room.game.slotReturned = 0;
	}
	while (!room.finished()) {
		byte second;
		ControlSample input;
		if (!poll(second, input))
			return true;
		if (!room.step(second, input))
			return false;
	}
	return true;
}

void Session::runScene(Scene scene, const SceneData &data) {
	if (!_stopped)
		_valid = playScene(scene, data);
}

bool Session::playScene(Scene scene, const SceneData &data) {
	switch (scene) {
	case kOpening:
		_room.banks.select(kRoomWindow, kOpeningBank);
		return _opening.runOpening(_room.game, _room.music, _room.sound);
	case kOuterWall:
		return play(OuterWall(_room), data);
	case kBrickHallway:
		return play(Corridors(_room, _host), data);
	case kAlphAndRalph:
	case kHelpingHands:
		return play(PassageRoom(_room, _host), data);
	case kStoneCorridor:
		return play(StoneCorridor(_room), data);
	case kFirstHedge:
		return play(FirstHedge(_room, _host), data);
	case kWiseMansGarden:
		return play(WiseGarden(_room, _host), data);
	case kLongHedge:
		return play(LongHedge(_room), data);
	case kForest:
		return play(Forest(_room), data);
	case kBogOfEternalStench:
		return play(Bog(_room, _host), data);
	case kDoorKnockers:
		return play(DoorKnockers(_room), data);
	case kPersecutionOfLudo:
		return play(Rescue(_room, _host), data);
	case kGoblinVillage:
		return play(Village(_room, _host), data);
	case kStoneFaces:
		return play(StoneFaces(_room, _host), data);
	case kGoblinCastle:
		return play(GoblinCastle(_room, _host), data);
	case kUnderground:
		return play(Underground(_room), data);
	case kSecretCorridor:
		return play(SecretCorridor(_room), data);
	case kUpsideDownRoom:
		return play(UpsideDown(_room), data);
	case kFinalConfrontation:
		return play(Finale(_room, _opening), data);
	case kCapture:
		return play(Capture(_room), data);
	}
	return false;
}

void Session::runDefeat(Bytes opening, bool timedOut) {
	if (!_stopped) {
		_room.banks.select(kRoomWindow, kOpeningBank);
		_valid = _opening.runDefeat(_room.game, _room.music, _room.sound, _room.messages, timedOut);
	}
}

void Session::runSlotMenu(byte request) {
	_host.chooseSlot(request == kSaveRequest);
	_stopped = _room.input.stopped();
}

} // namespace MSX2

} // namespace Labyrinth
