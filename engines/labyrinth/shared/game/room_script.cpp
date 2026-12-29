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

#include "labyrinth/shared/game/room_script.h"

#include "common/endian.h"

#include "labyrinth/shared/sound.h"

namespace Labyrinth {

namespace {

enum {
	kMarkerX = 0x2f3,
	kMarkerPage = 0x2f7,
	kDistanceLimit = 32,
	kItemSelection = 0x666f,
	kItemLimit = 0x667b
};

enum {
	kNothingToTake = 0x913f,
	kGuardNothingToTake = 0x94d3,
	kInventoryFull = 0x0e6c,
	kNoItemSelected = 0x0e91
};

enum {
	kPlayerDirection = 0x33d
};

enum {
	kExitTile = 0x345,
	kExitScene = 0x346,
	kThrowLock = 0x3a6
};

enum {
	kMessageCard = 0x6994
};

enum {
	kFirstScent = 0x0dbb,
	kScentRestored = 0x0e02,
	kAlreadyScented = 0x0e43
};

enum {
	kTimeText = 0x0b67,
	kHourPlural = 0x0b7a,
	kMinutePlural = 0x0b86
};

enum { kScreenX = 0x34 };

} // namespace

void RoomScript::reset() {
	_rescuing = false;
	_waitingForFall = false;
	_waitingForClock = false;
	_tunnel = kNoTunnel;
	_overlay = nullptr;
	_handlers = nullptr;
	_entryWords = false;
	if (!_resident.appleRules || _player.currentScene < kLabyrinthScene)
		_record.clear();
	_bogCard = 0;
	_message = 0;
	_slotAction = kNoSlot;
}

byte &RoomScript::field(uint address) {
	return (*_overlay)[kPrgHeaderSize + address - kRoomLoadBase];
}

void RoomScript::effect(byte sound) {
	if (_audio)
		_audio->playEffect(sound);
}

bool RoomScript::say(uint16 address, byte margin) {
	return _video.showEntranceSpeech(*_overlay, address, margin);
}

byte RoomScript::npcDistance() const {
	if (_player.actors[kPlayerActor].depth >= 30)
		return 0xff;
	if (_resident.appleRules) {
		const byte *ram = _sceneState.workRam;
		const uint16 player = ram[kMarkerX] | (ram[kMarkerPage] << 8);
		const uint16 other = ram[kMarkerX + kNpcActor] | (ram[kMarkerPage + kNpcActor] << 8);
		const uint16 delta = player - other;
		const uint16 gap = delta & 0x8000 ? uint16(~delta) : delta;
		return gap < kDistanceLimit ? gap - ((gap + 4) >> 3) : 0xff;
	}
	const byte dirty = _sceneState.workRam[SceneState::kShapeDirty + 2];
	if (dirty & 0x80)
		return dirty;
	const byte distance = _sceneState.workRam[kMarkerX] - _sceneState.workRam[kMarkerX + 2];
	return (distance & 0x80) ? byte(0 - distance) : distance;
}

bool RoomScript::sayOutOfRange(byte range) {
	enum {
		kCannotHear = 0x0d8f,
		kTooFar = 0x0da1
	};
	return say(range == kHearingRange ? kCannotHear : kTooFar);
}

bool RoomScript::withinRange(byte range) const {
	if (!(_sceneState.workRam[SceneState::kSceneSetup] & 0x80))
		return false;
	if ((range & 0x80) && !_sceneState.workRam[kPlayerDirection])
		return false;
	return npcDistance() < range;
}

const RoomScript::RoomHandlers *RoomScript::findRoom(byte suffix) {
	static const RoomHandlers rooms[] = {
		{'2', kLabyrinthEnd, &RoomScript::updateLabyrinth, &RoomScript::finishLabyrinthTick,
		 &RoomScript::labyrinthCommand, nullptr, nullptr},
		{'3', kBrickHallwayEnd, &RoomScript::updateGoblins, &RoomScript::finishGoblinTick,
		 &RoomScript::goblinCommand, &RoomScript::updatePitTerrain, nullptr},
		{'4', kAlphAndRalphEnd, &RoomScript::updateGuards, &RoomScript::finishGuardTick,
		 &RoomScript::guardCommand, nullptr, &RoomScript::selectGuard},
		{'5', kWallOfHandsEnd, &RoomScript::updateHands, &RoomScript::finishHandsTick,
		 &RoomScript::handsCommand, &RoomScript::touchHands, &RoomScript::moveHands},
		{'6', kCorridorEnd, &RoomScript::updateCorridor, &RoomScript::finishCorridorTick,
		 &RoomScript::corridorCommand, &RoomScript::corridorTerrain, nullptr},
		{'7', kHedgeMazeEnd, &RoomScript::updateHedgeMaze, &RoomScript::finishHedgeTick,
		 &RoomScript::hedgeCommand, &RoomScript::hedgeTerrain, nullptr},
		{'8', kRescueEnd, &RoomScript::updateRescue, &RoomScript::finishRescueTick,
		 &RoomScript::rescueCommand, &RoomScript::rescueTerrain, nullptr},
		{'9', kGardenEnd, &RoomScript::updateGarden, &RoomScript::finishGardenTick,
		 &RoomScript::gardenCommand, nullptr, nullptr},
		{'A', kOuterHedgeEnd, &RoomScript::updateOuterHedge, &RoomScript::finishOuterHedgeTick,
		 &RoomScript::outerHedgeCommand, nullptr, nullptr},
		{'B', kKnockerEnd, &RoomScript::updateKnocker, &RoomScript::finishKnockerTick,
		 &RoomScript::knockerCommand, nullptr, &RoomScript::placeKnocker},
		{'C', kForestEnd, &RoomScript::updateForest, &RoomScript::finishForestTick,
		 &RoomScript::forestCommand, nullptr, nullptr},
		{'F', kStoneFacesEnd, &RoomScript::updateStoneFaces, &RoomScript::finishFaceTick,
		 &RoomScript::stoneFaceCommand, nullptr, &RoomScript::placeStoneFace},
		{'G', kBogEnd, &RoomScript::updateBog, &RoomScript::finishBogTick,
		 &RoomScript::bogCommand, nullptr, &RoomScript::placeBogPlayer},
		{'I', kVillageEnd, &RoomScript::updateVillage, &RoomScript::finishVillageTick,
		 &RoomScript::villageCommand, &RoomScript::villageTerrain, nullptr},
		{'K', kUndergroundEnd, &RoomScript::updateUnderground, &RoomScript::finishUnderground,
		 &RoomScript::undergroundCommand, &RoomScript::undergroundTerrain, nullptr},
		{'L', kCastleEnd, &RoomScript::updateCastle, &RoomScript::finishCastleTick,
		 &RoomScript::castleCommand, &RoomScript::castleTerrain, nullptr},
		{'O', kSecretEnd, &RoomScript::updateSecret, &RoomScript::finishSecretTick,
		 &RoomScript::secretCommand, nullptr, nullptr},
		{'P', kUpsideEnd, &RoomScript::updateUpside, &RoomScript::finishUpsideTick,
		 &RoomScript::upsideCommand, nullptr, &RoomScript::movePathActors},
		{'Q', kFinalEnd, &RoomScript::updateFinal, &RoomScript::finishFinalTick,
		 &RoomScript::finalCommand, nullptr, nullptr}
	};

	for (const RoomHandlers &room : rooms) {
		if (room.suffix == suffix)
			return &room;
	}
	return nullptr;
}

bool RoomScript::supportsOverlay(byte suffix) {
	return findRoom(suffix) != nullptr;
}

bool RoomScript::bindOverlay(byte suffix, Bytes &overlay) {
	const RoomHandlers *room = findRoom(suffix);
	if (!room || overlay.size() < uint(kPrgHeaderSize + room->end - kRoomLoadBase))
		return false;

	_handlers = room;
	_overlay = &overlay;
	_entryWords = _resident.appleRules;
	return !_entryWords || _wheel.drawEntry(_record, _resident);
}

bool RoomScript::update() {
	_entryWords = false;
	return _handlers && (this->*_handlers->update)();
}

bool RoomScript::finishUpdate() {
	return _handlers && (this->*_handlers->finish)();
}

bool RoomScript::runRoomMotionHook(byte vector) {
	if (vector != 4)
		return terrainHook(vector);
	if (_handlers && _handlers->place)
		(this->*_handlers->place)();
	return true;
}

bool RoomScript::terrainHook(byte vector) {
	return vector <= 2 && (!_handlers || !_handlers->terrain || (this->*_handlers->terrain)(vector));
}

bool RoomScript::showCard(byte message) {
	_message = message;
	return _video.beginRoomCard(message, message & 0x80);
}

bool RoomScript::advanceCard() {
	if (_message == kFinalCard || _message == kFallCard || _message == kWaitForScore)
		return advanceFinalCard();
	if (!_video.roomCardDone())
		return true;
	const byte message = _message;
	_message = 0;
	if (message == kCrystalCard) {
		_sceneState.workRam[SceneState::kQueuedScene] = kFinalConfrontation;
		return true;
	}
	if (message == kDidymusCard || message == kLanceCard) {
		_bogCard = message;
		return true;
	}
	if (message == kLudoCard) {
		_player.requestScene(1, kHedgeMazeSideB);
		return true;
	}
	if (message == kRockCard && _player.currentScene == kGoblinKingCastle && !_resident.appleRules)
		_video.clearPlayfieldRows();
	if (message == kTunnelCard || message == kPenaltyCard || message == kRockCard)
		return true;
	if (message == kPeachCard)
		return showCard(_sceneState.workRam[SceneState::kSceneSetup] & 0x80 ? kHourLostCard : kHourLostExitCard);
	if (message == kHourLostCard || message == kHourLostExitCard) {
		if (--_sceneState.workRam[SceneState::kHours] & 0x80)
			_player.gameOutcome = 0;
		if (message == kHourLostCard && _player.currentScene == kWallOfHands)
			return true;
		if (message == kHourLostExitCard)
			return showCard(kSceneExitCard);
		_sceneState.workRam[kThrowLock] = 0;
	} else if (message == kSceneExitCard) {
		_player.requestScene(_sceneState.workRam[kExitTile], _sceneState.workRam[kExitScene]);
		_sceneState.workRam[kThrowLock] = 0;
	} else {
		if (!_wheel.drawInventoryItem())
			return false;
		_resident.program[kWheelBase - kResidentBase] = 1;
	}
	return true;
}

bool RoomScript::showItemCard(byte item) {
	_message = 0x80 | item;
	return _video.beginRoomCard(_message, false);
}

bool RoomScript::takeItem() {
	Common::Functor1Mem<byte, bool, RoomScript> terrain(this, &RoomScript::terrainHook);
	SceneState::ActorTile tile;
	if (!_sceneState.readActorTile(terrain, tile))
		return false;
	if (!(tile.terrain & 0x80))
		return say(_player.currentScene == kAlphAndRalph ? kGuardNothingToTake : kNothingToTake);
	return collectItem(0);
}

bool RoomScript::collectItem(byte replacement) {
	Common::Functor1Mem<byte, bool, RoomScript> terrain(this, &RoomScript::terrainHook);
	SceneState::ActorTile tile;
	if (!_sceneState.readActorTile(terrain, tile))
		return false;
	_sceneState.changeSceneTile(tile.cell, replacement);
	return grantItem(byte(0 - tile.terrain));
}

bool RoomScript::grantItem(byte item) {
	if (!item || kInventoryOffset + uint(item) >= _record.size())
		return false;
	byte &limit = _record[kItemLimit - kWheelBase];
	if (limit < item)
		limit = item;
	_resident.program[kItemLimit - kResidentBase] = limit;
	_resident.program[kMessageCard - kResidentBase] = item | 0x80;
	byte &count = _record[kInventoryOffset + item];
	const byte next = count + 1;
	if (!(next & 0x80) && next > kMaxItemCount)
		return say(kInventoryFull, 1);
	count = next & 0x80 ? 0 : next;
	_resident.program[kWheelBase + kInventoryOffset + item - kResidentBase] = count;
	_wheel.selectItem(item);
	_resident.program[kItemSelection - kResidentBase] = item;
	return showItemCard(item);
}

bool RoomScript::readKey(byte code) {
	if (!ready())
		return true;
	byte verb;
	byte object;
	switch (code) {
	case kKeyRestart:
		if (_resident.appleRules && _player.currentScene == kFinalConfrontation && !restoreCastleWheel())
			return false;
		_slotAction = kRestartSlot;
		return true;
	case kKeyReturn:
		_sceneState.input.directionActivity = 0;
		return _wheel.accept(verb, object) && command(verb, object);
	case kKeyWheelUp:
	case kKeyWheelDown:
		if (_resident.appleRules)
			_sceneState.workRam[kKeyQueueLength] = 0;
		return _wheel.move(code == kKeyWheelUp ? -1 : 1);
	case ' ':
	case kKeyWheelSwitch:
		return _wheel.switchWheel();
	case kKeyDelete:
		_wheel.clearPrefix();
		return true;
	default:
		return code < ' ' || code >= kTextKeyLimit || _wheel.typeLetter(code, &_video.border);
	}
}

bool RoomScript::command(byte verb, byte noun) {
	if (!_handlers)
		return false;
	Common::Functor1Mem<uint16, bool, RoomScript> handler(this, _handlers->command);
	return _video.dispatchRoomWord(*_overlay, verb, noun, handler);
}

bool RoomScript::removeItem() {
	return removeItemAt(_wheel.inventorySlot());
}

bool RoomScript::removeItemAt(byte item) {
	if (!item || item == _record[kItemLimit - kWheelBase])
		return say(kNoItemSelected, 1);
	if (!_wheel.removeItemAt(item))
		return false;
	_resident.program[kWheelBase + kInventoryOffset + item - kResidentBase] = _record[kInventoryOffset + item];
	_resident.program[kItemSelection - kResidentBase] = _wheel.inventorySlot();
	return true;
}

bool RoomScript::applyPerfume() {
	byte *ram = _sceneState.workRam;
	const byte old = _player.avatarInkOverride;
	const bool restore = old & 0x80;
	if (!old || restore)
		_player.avatarInkOverride = old + 1;
	ram[SceneState::kActorInks] = restore ? _player.playerColor : 11;
	++ram[SceneState::kSpriteRequest];
	return say(!old ? kFirstScent : (restore ? kScentRestored : kAlreadyScented));
}

bool RoomScript::speakPassword(uint16 refusal, uint16 later, uint16 release) {
	byte *ram = _sceneState.workRam;
	const bool map = ram[SceneState::kSceneSetup] & 0x80;
	if (!(_player.cupStatus & 0x80)) {
		if (!map)
			return say(refusal);
		effect(13);
		effect(14);
		ram[SceneState::kDepthMotion] = 0;
		return true;
	}
	if (map)
		return say(later);
	const byte hours = ram[SceneState::kHours] - 1;
	if (hours & 0x80)
		return say(refusal);
	ram[SceneState::kHours] = hours;
	if (!say(release))
		return false;
	_sceneState.startRoomDelay(8);
	_rescuing = true;
	return true;
}

void RoomScript::finishRescue() {
	_rescuing = false;
	if (_resident.appleRules)
		_player.requestedScene = 0xff;
	switch (_player.currentScene) {
	case kGoblinKingCastle:
		_sceneState.workRam[kExitScene] = kGoblinVillage;
		_sceneState.workRam[kExitTile] = 8;
		break;
	case kGoblinVillage:
		_sceneState.workRam[kExitScene] = kWiseMansGardenReturn;
		_sceneState.workRam[kExitTile] = 3;
		break;
	case kPersecutionOfLudo:
		_sceneState.workRam[kExitScene] = kForest;
		_sceneState.workRam[kExitTile] = 1;
		break;
	case kStoneCorridor:
		_sceneState.workRam[kExitScene] = kHedgeMazeSideA;
		_sceneState.workRam[kExitTile] = 10;
		break;
	case kHedgeMazeSideA:
	case kWallOfHands:
		_sceneState.workRam[kExitScene] = kAlphAndRalph;
		_sceneState.workRam[kExitTile] = 2;
		break;
	default: {
		const bool underground = _handlers && _handlers->suffix == 'K';
		_sceneState.workRam[kExitScene] = underground ? kGoblinVillage : kLabyrinthScene;
		_sceneState.workRam[kExitTile] = underground ? 3 : 20;
		break;
	}
	}
	_sceneState.workRam[SceneState::kDepthMotion] = 0;
	effect(28);
}

bool RoomScript::tellTime() {
	byte *ram = _sceneState.workRam;
	const byte hours = ram[SceneState::kHours];
	const byte minutes = ram[SceneState::kMinutes];
	byte *text = &_resident.program[kTimeText - kResidentBase];
	auto writeNumber = [&](uint offset, byte number) {
		const byte tens = (number % 100) / 10;
		text[offset] = tens ? '0' + tens : '@';
		text[offset + 1] = '0' + number % 10;
	};
	writeNumber(12, hours);
	writeNumber(22, minutes);
	text[kHourPlural - kTimeText] = hours == 1 ? '@' : 's';
	text[kMinutePlural - kTimeText] = minutes == 1 ? '@' : 's';
	return say(kTimeText, 2);
}

byte RoomScript::frontActorX() const {
	return _sceneState.workRam[byte(kScreenX + _sceneState.workRam[SceneState::kActorOrder])];
}

} // namespace Labyrinth
