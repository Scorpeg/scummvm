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

#include "labyrinth/room_script.h"

#include "common/endian.h"

#include "labyrinth/score.h"

namespace Labyrinth {

namespace {

enum {
	kMarkerX = 0x2f3,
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
	if (_player.get(kPlayerDepth) >= 30)
		return 0xff;
	const byte dirty = _video.workRam[ResidentVideo::kShapeDirty + 2];
	if (dirty & 0x80)
		return dirty;
	const byte distance = _video.workRam[kMarkerX] - _video.workRam[kMarkerX + 2];
	return (distance & 0x80) ? byte(0 - distance) : distance;
}

bool RoomScript::withinRange(byte range) const {
	if (!(_video.workRam[ResidentVideo::kSceneSetup] & 0x80))
		return false;
	if ((range & 0x80) && !_video.workRam[kPlayerDirection])
		return false;
	return npcDistance() < range;
}

void RoomScript::drawWheel(Bytes &pixels) const {
	renderWheelRows(_resident.bank, _wheel.cells(), _wheel.colors(), pixels);
}

bool RoomScript::update(Bytes &overlay) {
	if (overlay.size() < kPrgHeaderSize + kLabyrinthEnd - kRoomLoadBase)
		return false;
	_overlay = &overlay;
	if (isGarden(_player.get(kCurrentScene)))
		return overlay.size() >= kPrgHeaderSize + kGardenEnd - kRoomLoadBase && updateGarden();
	if (_player.get(kCurrentScene) == kHedgeMazeSideB)
		return overlay.size() >= kPrgHeaderSize + kOuterHedgeEnd - kRoomLoadBase && updateOuterHedge();
	if (isKnockerRoom(_player.get(kCurrentScene)))
		return overlay.size() >= kPrgHeaderSize + kKnockerEnd - kRoomLoadBase && updateKnocker();
	if (isForest(_player.get(kCurrentScene)))
		return overlay.size() >= kPrgHeaderSize + kForestEnd - kRoomLoadBase && updateForest();
	if (_player.get(kCurrentScene) == kStoneFaces)
		return overlay.size() >= kPrgHeaderSize + kStoneFacesEnd - kRoomLoadBase && updateStoneFaces();
	if (_player.get(kCurrentScene) == kPersecutionOfLudo)
		return overlay.size() >= kPrgHeaderSize + kRescueEnd - kRoomLoadBase && updateRescue();
	if (_player.get(kCurrentScene) == kHedgeMazeSideA)
		return overlay.size() >= kPrgHeaderSize + kHedgeMazeEnd - kRoomLoadBase && updateHedgeMaze();
	if (_player.get(kCurrentScene) == kStoneCorridor)
		return overlay.size() >= kPrgHeaderSize + kCorridorEnd - kRoomLoadBase && updateCorridor();
	if (_player.get(kCurrentScene) == kWallOfHands)
		return overlay.size() >= kPrgHeaderSize + kWallOfHandsEnd - kRoomLoadBase && updateHands();
	if (_player.get(kCurrentScene) == kAlphAndRalph)
		return overlay.size() >= kPrgHeaderSize + kAlphAndRalphEnd - kRoomLoadBase && updateGuards();
	if (_player.get(kCurrentScene) == kBrickHallway)
		return overlay.size() >= kPrgHeaderSize + kBrickHallwayEnd - kRoomLoadBase && updateGoblins();
	return updateLabyrinth();
}

bool RoomScript::finishUpdate() {
	if (isGarden(_player.get(kCurrentScene)))
		return finishGardenTick();
	if (_player.get(kCurrentScene) == kHedgeMazeSideB)
		return finishOuterHedgeTick();
	if (isKnockerRoom(_player.get(kCurrentScene)))
		return finishKnockerTick();
	if (isForest(_player.get(kCurrentScene)))
		return finishForestTick();
	if (_player.get(kCurrentScene) == kStoneFaces)
		return finishFaceTick();
	if (_player.get(kCurrentScene) == kPersecutionOfLudo)
		return finishRescueTick();
	if (_player.get(kCurrentScene) == kHedgeMazeSideA)
		return finishHedgeTick();
	if (_player.get(kCurrentScene) == kStoneCorridor)
		return finishCorridorTick();
	if (_player.get(kCurrentScene) == kWallOfHands)
		return finishHandsTick();
	if (_player.get(kCurrentScene) == kAlphAndRalph)
		return finishGuardTick();
	if (_player.get(kCurrentScene) == kBrickHallway)
		return finishGoblinTick();
	return finishLabyrinthTick();
}

bool RoomScript::runCommand(uint16 entry) {
	if (isGarden(_player.get(kCurrentScene)))
		return gardenCommand(entry);
	if (_player.get(kCurrentScene) == kHedgeMazeSideB)
		return outerHedgeCommand(entry);
	if (isKnockerRoom(_player.get(kCurrentScene)))
		return knockerCommand(entry);
	if (isForest(_player.get(kCurrentScene)))
		return forestCommand(entry);
	if (_player.get(kCurrentScene) == kStoneFaces)
		return stoneFaceCommand(entry);
	if (_player.get(kCurrentScene) == kPersecutionOfLudo)
		return rescueCommand(entry);
	if (_player.get(kCurrentScene) == kHedgeMazeSideA)
		return hedgeCommand(entry);
	if (_player.get(kCurrentScene) == kStoneCorridor)
		return corridorCommand(entry);
	if (_player.get(kCurrentScene) == kWallOfHands)
		return handsCommand(entry);
	if (_player.get(kCurrentScene) == kAlphAndRalph)
		return guardCommand(entry);
	if (_player.get(kCurrentScene) == kBrickHallway)
		return goblinCommand(entry);
	return labyrinthCommand(entry);
}

bool RoomScript::showCard(byte message) {
	_message = message;
	return _video.beginRoomCard(message, message & 0x80);
}

bool RoomScript::advanceCard() {
	if (!_video.roomCardDone())
		return true;
	const byte message = _message;
	_message = 0;
	if (message == kLudoCard) {
		_player.requestScene(1, kHedgeMazeSideB);
		return true;
	}
	if (message == kTunnelCard || message == kPenaltyCard || message == kRockCard)
		return true;
	if (message == kPeachCard)
		return showCard(_video.workRam[ResidentVideo::kSceneSetup] & 0x80 ? kHourLostCard : kHourLostExitCard);
	if (message == kHourLostCard || message == kHourLostExitCard) {
		if (--_video.workRam[ResidentVideo::kHours] & 0x80)
			_player.set(kGameOutcome, 0);
		if (message == kHourLostCard && _player.get(kCurrentScene) == kWallOfHands)
			return true;
		if (message == kHourLostExitCard)
			return showCard(kSceneExitCard);
		_video.workRam[kThrowLock] = 0;
	} else if (message == kSceneExitCard) {
		_player.requestScene(_video.workRam[kExitTile], _video.workRam[kExitScene]);
		_video.workRam[kThrowLock] = 0;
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
	ResidentVideo::ActorTile tile;
	if (!_video.readActorTile(terrain, tile))
		return false;
	if (!(tile.terrain & 0x80))
		return say(_player.get(kCurrentScene) == kAlphAndRalph ? kGuardNothingToTake : kNothingToTake);
	return collectItem(0);
}

bool RoomScript::collectItem(byte replacement) {
	Common::Functor1Mem<byte, bool, RoomScript> terrain(this, &RoomScript::terrainHook);
	ResidentVideo::ActorTile tile;
	if (!_video.readActorTile(terrain, tile))
		return false;
	_video.changeSceneTile(tile.cell, replacement);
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
	byte verb, object;
	switch (code) {
	case kKeyRestart:
		slotAction = kRestartSlot;
		return true;
	case kKeyReturn:
		_video.input.directionActivity = 0;
		return _wheel.accept(verb, object) && command(verb, object);
	case kKeyWheelUp:
		return _wheel.move(-1);
	case kKeyWheelDown:
		return _wheel.move(1);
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
	Common::Functor1Mem<uint16, bool, RoomScript> handler(this, &RoomScript::runCommand);
	return _overlay && _video.dispatchRoomWord(*_overlay, verb, noun, handler);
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
	byte *ram = _video.workRam;
	const byte old = _player.get(kAvatarInkOverride);
	const bool restore = old & 0x80;
	if (!old || restore)
		_player.set(kAvatarInkOverride, old + 1);
	ram[ResidentVideo::kActorInks] = restore ? _player.get(kPlayerColor) : 11;
	++ram[ResidentVideo::kSpriteRequest];
	return say(!old ? kFirstScent : (restore ? kScentRestored : kAlreadyScented));
}

bool RoomScript::speakPassword(uint16 refusal, uint16 later, uint16 release) {
	byte *ram = _video.workRam;
	const bool map = ram[ResidentVideo::kSceneSetup] & 0x80;
	if (!(_player.get(kCupStatus) & 0x80)) {
		if (!map)
			return say(refusal);
		effect(13);
		effect(14);
		ram[ResidentVideo::kDepthMotion] = 0;
		return true;
	}
	if (map)
		return say(later);
	const byte hours = ram[ResidentVideo::kHours] - 1;
	if (hours & 0x80)
		return say(refusal);
	ram[ResidentVideo::kHours] = hours;
	if (!say(release))
		return false;
	_video.startSecondDelay(8);
	_rescuing = true;
	return true;
}

void RoomScript::finishRescue() {
	_rescuing = false;
	switch (_player.get(kCurrentScene)) {
	case kPersecutionOfLudo:
		_video.workRam[kExitScene] = kForest;
		_video.workRam[kExitTile] = 1;
		break;
	case kStoneCorridor:
		_video.workRam[kExitScene] = kHedgeMazeSideA;
		_video.workRam[kExitTile] = 10;
		break;
	case kHedgeMazeSideA:
	case kWallOfHands:
		_video.workRam[kExitScene] = kAlphAndRalph;
		_video.workRam[kExitTile] = 2;
		break;
	default:
		_video.workRam[kExitScene] = kLabyrinthScene;
		_video.workRam[kExitTile] = 20;
		break;
	}
	_video.workRam[ResidentVideo::kDepthMotion] = 0;
	effect(28);
}

bool RoomScript::tellTime() {
	byte *ram = _video.workRam;
	const byte hours = ram[ResidentVideo::kHours], minutes = ram[ResidentVideo::kMinutes];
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
	return _video.workRam[byte(kScreenX + _video.workRam[ResidentVideo::kActorOrder])];
}

bool RoomScript::terrainHook(byte vector) {
	if (vector > 2)
		return false;
	if (_player.get(kCurrentScene) == kPersecutionOfLudo)
		return _overlay && rescueTerrain();
	if (_player.get(kCurrentScene) == kHedgeMazeSideA)
		return hedgeTerrain();
	if (_player.get(kCurrentScene) == kStoneCorridor)
		return corridorTerrain(vector);
	if (_player.get(kCurrentScene) == kWallOfHands)
		return _overlay && touchHands();
	if (_player.get(kCurrentScene) != kBrickHallway)
		return true;
	if (!_overlay)
		return false;
	return updatePitTerrain();
}

} // namespace Labyrinth
