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

#include "labyrinth/scene_controller.h"

#include "common/util.h"

#include "labyrinth/loader.h"
#include "labyrinth/timing.h"

namespace Labyrinth {

bool SceneController::prepareRoom(const SceneLoader &loader, const ResidentImage &resident, byte scene, Room &room) {
	return room.loadSceneMap(loader, resident, scene) &&
		(room.usesEntrance() || RoomScript::supportsOverlay(room.overlaySuffix()));
}

bool SceneController::load(byte scene) {
	if (_resident.bank.size() < kRelocatedSize ||
		_resident.program.size() < kRelocatedSource - kResidentBase ||
		!_loader.loadSceneAvatar(_resident, _player.avatarMember[1], _avatar))
		return false;
	_sceneState.loadSceneItems(_player);
	return startScene(scene);
}

bool SceneController::loadSceneMembers() {
	const byte mapSuffix = _room.mapSuffix();
	if (_resident.at(kMapSuffix) == mapSuffix && !_overlay.empty())
		return true;
	_resident.at(kMapSuffix) = '-';
	if (!_room.loadGraphics(_loader))
		return false;
	_sceneState.sceneMap = _room.map();
	_player.restoreSceneTiles(_sceneState.sceneMap);

	const byte suffix = _room.graphicsSuffix();
	if (_resident.at(kBlockSuffix) != suffix) {
		_resident.at(kBlockSuffix) = suffix;
		_sceneState.installBlocks(_room.blocks());
	}

	Bytes nextProgram;
	const byte code = _room.overlaySuffix();
	if (_overlay.empty() || _resident.at(kRoomSuffix) != code) {
		const char name[] = {char(_resident.at(kRoomSuffix - 1)), char(code), 0};
		if (!_loader.loadOverlay(name, nextProgram))
			return false;
	}

	if (_resident.at(kGlyphSuffix) != suffix) {
		_resident.at(kGlyphSuffix) = suffix;
		_video.installGlyphs(_room.characters());
	}

	const byte objects = _sceneState.sceneMap[kObjectName + 1];
	if (objects != '-' && objects != _resident.at(kObjectSuffix)) {
		const char name[] = {char(_resident.at(kObjectSuffix - 1)), char(objects), 0};
		Bytes member;
		if (!_loader.loadObjects(name, member))
			return false;
		_video.installObjects(member);
		_resident.at(kObjectSuffix) = objects;
	}

	if (!nextProgram.empty()) {
		_overlay.swap(nextProgram);
		_resident.at(kRoomSuffix) = code;
	}
	_resident.at(kMapSuffix) = mapSuffix;
	return true;
}

bool SceneController::loadRoomData() {
	if (!loadSceneMembers())
		return false;
	if (_room.usesEntrance())
		return _overlay.size() >= kPrgHeaderSize + EntranceProgram::kGateSong - kRoomLoadBase;
	return _script.bindOverlay(_room.overlaySuffix(), _overlay);
}

void SceneController::saveClock() {
	_sceneState.saveSceneItems(_player);
}

bool SceneController::jumpToScene(byte scene, byte entry) {
	Room room;
	if (!prepareRoom(_loader, _resident, scene, room) ||
		entry == kNoEntryTile || room.map()[kMapShift] >= kRowMasks - kColumnMasks ||
		entry > _resident.program[kColumnMasks - kResidentBase + room.map()[kMapShift]])
		return false;
	_room = Common::move(room);
	_overlay.clear();
	_resident.clearSceneMembers();
	_sceneState.workRam[SceneState::kQueuedScene] = 0xff;
	_sceneState.workRam[kKeyQueueLength] = 0;
	_sceneState.input.portPins = 0xff;
	_opening.awaitingExit = false;
	_resumeRoom = false;
	_player.restorePosition = 0;
	_player.entryMode = entry;
	enterScene(scene, true);
	return true;
}

bool SceneController::startScene(byte scene) {
	if (!prepareRoom(_loader, _resident, scene, _room))
		return false;
	enterScene(scene, false);
	return true;
}

void SceneController::enterScene(byte scene, bool debug) {
	_debugEntry = debug;
	_scene = scene;
	_player.requestedScene = scene;
	_video.clearWheelColors();
	_player.currentScene = scene;
	_video.beginSceneEntry();
	if (scene == kMovieBeginsScene)
		_player.entryMode = 1;
	_video.publishPendingActors();
	_video.beginSceneBlank();
	_membersLoaded = false;
	_entryPhase = kBlankScene;
	_script.reset();
	_cardFrames = cyclesToFrames(kSceneCardCycles) - 1;
}

bool SceneController::frame() {
	if (slotAction() != RoomScript::kNoSlot)
		return true;
	if (_entryPhase == kBlankScene) {
		if (!_video.openSceneCard(kBlankSceneCard))
			return false;
		saveClock();
		if (!_video.openSceneCard(_scene))
			return false;
		_entryPhase = kShowCard;
		return true;
	}
	if (_entryPhase == kShowCard) {
		if (!_membersLoaded) {
			if (!loadRoomData())
				return false;
			_membersLoaded = true;
		}
		if (--_cardFrames)
			return true;
		_sceneState.setSceneGeometry(_scene);
		_video.setSceneActorModes();
		if (!_loader.loadSceneNpc(_resident, _sceneState.sceneNpc(), _npc))
			return false;
		_entryPhase = kClearCard;
		return true;
	}
	if (_entryPhase == kClearCard) {
		_video.clearPlayfieldRows();
		_sceneState.workRam[SceneState::kPlayfieldHidden] = 0;
		if (!_video.placeSceneActors())
			return false;
		_video.finishSceneEntry();
		_entryPhase = kPlayScene;
		return _video.redrawScene(_avatar, _npc);
	}
	if (_script.waitingForTunnel()) {
		if (!_sceneState.secondDelayDone())
			return true;
		if (!_script.advanceTunnel())
			return false;
		return _script.waitingForTunnel() || _script.cardVisible() || finishRoomTick();
	}
	if (_script.waitingForRescue()) {
		if (!_sceneState.secondDelayDone())
			return true;
		_script.finishRescue();
		return finishRoomTick();
	}
	if (_script.cardVisible()) {
		if (!_script.advanceCard())
			return false;
		if (_script.cardVisible())
			return true;
		if (_resumeRoom && (_player.gameOutcome & 0x80) && !_script.finishUpdate())
			return false;
		return _script.waitingForTunnel() || finishRoomTick();
	}
	if (_room.usesEntrance() && _opening.awaitingExit) {
		if (!_sceneState.secondDelayDone())
			return true;
		_opening.finishExit();
		return finishGateTick();
	}
	if (!_sceneState.takeMovementTick())
		return true;
	Common::Functor1Mem<byte, bool, RoomScript> hook(&_script, &RoomScript::runRoomMotionHook);
	if (!_sceneState.moveSceneActors(hook) || !_video.animateSceneActors(_avatar, _npc))
		return false;
	_video.updateSpeech();
	if (!(_player.gameOutcome & 0x80)) {
		_hasOutcome = true;
		_video.enabledSprites = 0;
		return true;
	}
	if (!_room.usesEntrance()) {
		if (!_script.update())
			return false;
		_resumeRoom = true;
		return _script.waitingForTunnel() || _script.cardVisible() || finishRoomTick();
	}
	const bool ok = _opening.update();
	if (!ok || _opening.awaitingExit)
		return ok;
	return finishGateTick();
}

bool SceneController::finishGateTick() {
	byte key;
	if (_sceneState.workRam[kKeyQueueLength] && readQueuedKey(_sceneState.workRam, key) && key == kKeyRestart) {
		_script.slotAction = RoomScript::kRestartSlot;
		return true;
	}
	Common::Functor1Mem<byte, bool, RoomScript> hook(&_script, &RoomScript::runRoomMotionHook);
	if (!_video.updateRoomBackdrop(_overlay, hook))
		return false;
	_player.stepSeed();
	return refreshScene();
}

bool SceneController::finishRoomTick() {
	if (_resumeRoom) {
		_resumeRoom = false;
		byte key;
		const bool haveKey = _sceneState.workRam[kKeyQueueLength] && readQueuedKey(_sceneState.workRam, key);
		if (haveKey && !_script.readKey(key))
			return false;
		if (!haveKey || (byte(key - ' ') & 0x80 && key < kKeyWheelSwitch && key != kKeyRestart)) {
			Common::Functor1Mem<byte, bool, RoomScript> hook(&_script, &RoomScript::runRoomMotionHook);
			if (!_video.updateRoomBackdrop(_overlay, hook))
				return false;
		}
		if (_script.waitingForRescue() || _script.cardVisible() || slotAction() != RoomScript::kNoSlot)
			return true;
	}
	_player.stepSeed();
	return refreshScene();
}

bool SceneController::resumeSlotMenu(bool saved) {
	_script.slotAction = RoomScript::kNoSlot;
	if (saved)
		_player.restorePosition = 0xff;
	_sceneState.workRam[SceneState::kSceneIrqMode] = 0;
	_player.requestedScene = _player.currentScene;
	_video.clearPlayfieldRows();
	_video.restoreWheelColors();
	return finishRoomTick();
}

bool SceneController::refreshScene() {
	_sceneState.takeQueuedScene();
	const byte requested = _player.requestedScene;
	if (requested & 0x80)
		return _video.drawSceneActors(_avatar, _npc);
	if (requested ? requested != _scene : !_scene)
		return startScene(requested);
	bool needsClear;
	if (!_video.beginTileRedraw(needsClear))
		return false;
	if (needsClear)
		_video.clearTileField();
	return _video.redrawScene(_avatar, _npc);
}

bool SceneController::render(Bytes &pixels) const {
	if (atCard() || _script.cardVisible())
		return _video.renderCardField(pixels);
	if (!(_sceneState.workRam[SceneState::kSceneSetup] & 0x80) &&
		(_sceneState.workRam[SceneState::kPlayfieldHidden] & 0x80)) {
		if (!_video.renderCardField(pixels))
			return false;
		_video.drawPublishedActors(pixels);
		if (usesRoomWheel())
			_script.drawWheel(pixels);
		return true;
	}
	pixels.resize(kScreenWidth * kScreenHeight);
	memset(pixels.data(), 0, pixels.size());
	const uint fine = _video.playfieldInset();
	for (uint y = 0; y < 128; ++y) {
		for (uint x = 7; x < 311; ++x) {
			const uint dot = x - fine;
			const uint cell = (kPlayfieldTop / kGlyphHeight + y / kGlyphHeight) * kScreenColumns + dot / 8;
			const uint glyph = _video.screen[cell] * kGlyphHeight + y % kGlyphHeight;
			if (glyph >= ResidentVideo::kGlyphBytes)
				return false;
			const byte bits = _video.videoRam[glyph];
			const byte color = _video.cellColors[cell];
			byte ink;
			if (color & 8) {
				const byte inks[] = {_video.playfieldInk(), _video.textColors[0], _video.textColors[1], byte(color & 7)};
				ink = inks[(bits >> (6 - (dot & 6))) & 3];
			} else {
				ink = (bits & (0x80 >> (dot & 7))) ? color : _video.playfieldInk();
			}
			pixels[(kPlayfieldTop + y) * kScreenWidth + x] = ink;
		}
	}
	for (uint y = 0; y < kPlayfieldTop; ++y) {
		for (uint x = 0; x < 304; ++x) {
			const uint cell = (y / kGlyphHeight) * kScreenColumns + x / 8;
			const byte bits = _resident.bank[_video.screen[cell] * kGlyphHeight + y % kGlyphHeight];
			if (bits & (0x80 >> (x & 7)))
				pixels[y * kScreenWidth + 7 + x] = _video.cellColors[cell];
		}
	}
	_video.drawPublishedActors(pixels);
	if (usesRoomWheel())
		_script.drawWheel(pixels);
	return true;
}

} // namespace Labyrinth
