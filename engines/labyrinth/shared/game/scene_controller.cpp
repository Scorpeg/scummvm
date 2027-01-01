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

#include "labyrinth/shared/game/scene_controller.h"

#include "common/util.h"

#include "labyrinth/apple2/graphics/timing.h"
#include "labyrinth/shared/loader.h"
#include "labyrinth/shared/renderer.h"
#include "labyrinth/shared/sound.h"

namespace Labyrinth {

SceneController::SceneController(GameState &player, ResidentImage &resident, ResidentVideo &video, const SceneLoader &loader, ScoreOutput *audio)
	: _player(player), _resident(resident), _video(video), _sceneState(video.sceneState), _loader(loader), _audio(audio),
	  _opening(player, video, audio, _overlay), _script(player, resident, video, audio) {
	video.sceneState.bindGame(resident, player);
	if (resident.appleRules && audio)
		_sceneState.sound = audio;
}

bool SceneController::prepareRoom(const SceneLoader &loader, const ResidentImage &resident, byte scene, Room &room) {
	return room.loadSceneMap(loader, resident, scene) &&
		(room.usesEntrance() || (RoomScript::supportsOverlay(room.overlaySuffix()) && loader.supportsRoom(room.overlaySuffix())));
}

bool SceneController::canWalk() const {
	return _entryPhase == kPlayScene &&
		(!_room.usesEntrance() || (_scene == kEntranceGate &&
			(_sceneState.workRam[SceneState::kRiseLock] & 0x80) && !_opening.closing()));
}

bool SceneController::load(byte scene, byte entry) {
	if (_resident.bank.size() < kRelocatedSize ||
		_resident.program.size() < kRelocatedSource - kResidentBase ||
		!_loader.loadSceneAvatar(_resident, _player.avatarMember[1], _avatar))
		return false;
	_sceneState.loadSceneItems(_player);
	return entry == kNoEntryTile ? startScene(scene) : jumpToScene(scene, entry);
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
		if (!_loader.loadOverlay(name, nextProgram, &_resident.roomText))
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

bool SceneController::prepareJump(const SceneLoader &loader, const ResidentImage &resident, byte scene, byte entry, Room &room) {
	return entry != kNoEntryTile && prepareRoom(loader, resident, scene, room) &&
		room.map()[kMapShift] < kRowMasks - kColumnMasks &&
		entry <= resident.program[kColumnMasks - kResidentBase + room.map()[kMapShift]];
}

bool SceneController::jumpToScene(byte scene, byte entry) {
	Room room;
	if (!prepareJump(_loader, _resident, scene, entry, room))
		return false;
	_room = Common::move(room);
	_overlay.clear();
	_resident.clearSceneMembers();
	_sceneState.workRam[SceneState::kQueuedScene] = 0xff;
	_sceneState.workRam[kKeyQueueLength] = 0;
	_sceneState.input.portPins = 0xff;
	_opening._awaitingExit = false;
	_resumeRoom = false;
	_player.resuming = false;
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
	if (_resident.appleRules) {
		_sceneState.input.clearAppleStick(_sceneState.workRam);
		if (_audio)
			_audio->clearPending();
	}
	_video.beginSceneEntry();
	if (scene == kMovieBeginsScene)
		_player.entryMode = 1;
	const ActorPosition position = _player.actors[kPlayerActor];
	_video.publishPendingActors();
	if (_player.resuming)
		_player.actors[kPlayerActor] = position;
	_video.beginSceneBlank();
	_membersLoaded = false;
	_entryPhase = kBlankScene;
	_script.reset();
	_cardFrames = _video.sceneCardFrames() - 1;
	if (_resident.appleRules && scene == kEntranceGate && _room.map().size() > kNpcType) {
		const byte npc = _room.map()[kNpcType];
		const uint name = kActorNames + npc * kMemberNameSize;
		const bool cached = npc && npc < kActorCount && !_npc.payload().empty() &&
			_resident.at(name) == _resident.at(kNpcFileSuffix - 1) &&
			_resident.at(name + 1) == _resident.at(kNpcFileSuffix);
		_cardFrames = appleGateFrames(cached) - 1;
	}
}

bool SceneController::updateActors() {
	Common::Functor1Mem<byte, bool, RoomScript> hook(&_script, &RoomScript::runRoomMotionHook);
	return _sceneState.moveSceneActors(hook) && _video.animateSceneActors(_avatar, _npc);
}

bool SceneController::frame() {
	if (slotAction() != RoomScript::kNoSlot)
		return true;
	if (_entryPhase == kBlankScene) {
		if (!_video.openSceneCard(kBlankSceneCard))
			return false;
		saveClock();
		if (!_resident.separateCards && !_video.openSceneCard(_scene))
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
		Common::Functor1Mem<byte, void, RoomScript> place(&_script, &RoomScript::placePathActors);
		if (!_video.placeSceneActors(&place))
			return false;
		_video.finishSceneEntry();
		if (_resident.appleRules && !updateActors())
			return false;
		_entryPhase = kPlayScene;
		_appleSecondPage = _resident.appleRules;
		_appleWheelCleared = false;
		return _video.redrawScene(_avatar, _npc);
	}
	if (_script.waitingForFall()) {
		if (!_sceneState.roomDelayDone())
			return true;
		_appleWheelCleared = _appleSecondPage;
		return _script.finishUpdate();
	}
	if (_script.waitingForClock()) {
		if (!(_resident.appleRules ? _sceneState.roomDelayDone() : _sceneState.curtainWaitDone()))
			return true;
		if (!_script.finishUpdate())
			return false;
		return _script.cardVisible() || finishRoomTick();
	}
	if (_script.waitingForTunnel()) {
		if (!_sceneState.roomDelayDone())
			return true;
		if (!_script.advanceTunnel())
			return false;
		return _script.waitingForTunnel() || _script.cardVisible() || finishRoomTick();
	}
	if (_script.waitingForRescue()) {
		if (!_sceneState.roomDelayDone())
			return true;
		_script.finishRescue();
		return finishRoomTick();
	}
	if (_script.cardVisible()) {
		const bool resumePeach = _resident.appleRules && _script.endingPeachCard();
		if (!_script.advanceCard())
			return false;
		if (_script.cardVisible())
			return true;
		if (_resident.appleRules)
			_appleSecondPage = false;
		if (_resumeRoom && (resumePeach || (_player.gameOutcome & 0x80)) && !_script.finishUpdate())
			return false;
		return _script.waitingForTunnel() || finishRoomTick();
	}
	if (_room.usesEntrance() && _opening._awaitingExit) {
		if (!_sceneState.roomDelayDone())
			return true;
		_opening.finishExit();
		return finishGateTick();
	}
	if (!_sceneState.takeMovementTick())
		return true;
	if (_resident.appleRules) {
		_video.advanceAppleView();
		if (!(_sceneState.workRam[SceneState::kSceneIrqMode] & 0x80))
			_sceneState.tickSceneClock();
		_sceneState.pollAppleKey();
		_sceneState.input.sampleAppleStick(_sceneState.workRam);
	}
	if (!updateActors())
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
		return _script.waitingForFall() || _script.waitingForClock() || _script.waitingForTunnel() || _script.cardVisible() || finishRoomTick();
	}
	const bool ok = _opening.update();
	if (!ok || _opening._awaitingExit)
		return ok;
	return finishGateTick();
}

bool SceneController::finishGateTick() {
	byte key;
	if (_sceneState.workRam[kKeyQueueLength] && readQueuedKey(_sceneState.workRam, key) && key == kKeyRestart) {
		_script._slotAction = RoomScript::kRestartSlot;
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
	_script._slotAction = RoomScript::kNoSlot;
	if (saved)
		_player.restorePosition = 0xff;
	_sceneState.workRam[SceneState::kSceneIrqMode] = 0;
	_player.requestedScene = _player.currentScene;
	_video.clearPlayfieldRows();
	_video.restoreWheelColors();
	return finishRoomTick();
}

bool SceneController::refreshScene() {
	if (_resident.appleRules)
		_appleSecondPage = !_appleSecondPage;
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

bool SceneController::render(const Renderer &renderer, Bytes &pixels) const {
	if (atCard() || _script.cardVisible())
		return renderer.renderCard(pixels);
	return renderer.renderRoom(usesRoomWheel() ? &_script.wheel() : nullptr, pixels);
}

} // namespace Labyrinth
