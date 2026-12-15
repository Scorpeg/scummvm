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

#include "labyrinth/startup.h"
#include "labyrinth/timing.h"

namespace Labyrinth {

bool SceneController::load(const Common::Archive &media, byte scene) {
	if (!supportsScene(scene) || _resident.bank.size() < kRelocatedSize ||
		_resident.program.size() < kRelocatedSource - kResidentBase || !_video.loadSceneAvatar(media, _avatar))
		return false;
	_media = &media;
	_video.loadSceneItems(_player);
	startScene(scene);
	return true;
}

bool SceneController::loadRoomData() {
	bool changed = false;
	if (!_video.loadSceneMembers(*_media, _room, _overlay, changed))
		return false;
	if (isGarden(_scene)) {
		_script.bindOverlay(_overlay);
		return _map[kRoomProgramName + 1] == '9' && _overlay.size() >= kPrgHeaderSize + RoomScript::kGardenEnd - kRoomLoadBase;
	}
	if (_scene == kHedgeMazeSideB) {
		_script.bindOverlay(_overlay);
		return _map[kRoomProgramName + 1] == 'A' && _overlay.size() >= kPrgHeaderSize + RoomScript::kOuterHedgeEnd - kRoomLoadBase;
	}
	if (isKnockerRoom(_scene)) {
		_script.bindOverlay(_overlay);
		return _map[kRoomProgramName + 1] == 'B' && _overlay.size() >= kPrgHeaderSize + RoomScript::kKnockerEnd - kRoomLoadBase;
	}
	if (_scene == kStoneFaces) {
		_script.bindOverlay(_overlay);
		return _map[kRoomProgramName + 1] == 'F' && _overlay.size() >= kPrgHeaderSize + RoomScript::kStoneFacesEnd - kRoomLoadBase;
	}
	if (isForest(_scene)) {
		_script.bindOverlay(_overlay);
		return _map[kRoomProgramName + 1] == 'C' && _overlay.size() >= kPrgHeaderSize + RoomScript::kForestEnd - kRoomLoadBase;
	}
	if (_scene == kPersecutionOfLudo) {
		_script.bindOverlay(_overlay);
		return _map[kRoomProgramName + 1] == '8' && _overlay.size() >= kPrgHeaderSize + RoomScript::kRescueEnd - kRoomLoadBase;
	}
	if (_scene == kHedgeMazeSideA) {
		_script.bindOverlay(_overlay);
		return _map[kRoomProgramName + 1] == '7' && _overlay.size() >= kPrgHeaderSize + RoomScript::kHedgeMazeEnd - kRoomLoadBase;
	}
	if (_scene == kStoneCorridor) {
		_script.bindOverlay(_overlay);
		return _map[kRoomProgramName + 1] == '6' && _overlay.size() >= kPrgHeaderSize + RoomScript::kCorridorEnd - kRoomLoadBase;
	}
	if (_scene == kWallOfHands) {
		_script.bindOverlay(_overlay);
		return _map[kRoomProgramName + 1] == '5' && _overlay.size() >= kPrgHeaderSize + RoomScript::kWallOfHandsEnd - kRoomLoadBase;
	}
	if (_scene == kAlphAndRalph) {
		_script.bindOverlay(_overlay);
		return _map[kRoomProgramName + 1] == '4' && _overlay.size() >= kPrgHeaderSize + RoomScript::kAlphAndRalphEnd - kRoomLoadBase;
	}
	if (_scene == kBrickHallway) {
		_script.bindOverlay(_overlay);
		return _map[kRoomProgramName + 1] == '3' && _overlay.size() >= kPrgHeaderSize + RoomScript::kBrickHallwayEnd - kRoomLoadBase;
	}
	if (_scene == kLabyrinthScene)
		return _map[kRoomProgramName + 1] == '2' && _overlay.size() >= kPrgHeaderSize + RoomScript::kLabyrinthEnd - kRoomLoadBase;
	return !changed || (_map[kRoomProgramName + 1] == '1' && _overlay.size() >= kPrgHeaderSize + EntranceProgram::kGateSong - kRoomLoadBase);
}

void SceneController::saveClock() {
	_video.saveSceneItems(_player);
}

void SceneController::startScene(byte scene) {
	_scene = scene;
	_player.set(kRequestedScene, scene);
	_video.clearWheelColors();
	_player.set(kCurrentScene, scene);
	_video.beginSceneEntry();
	if (scene == kMovieBeginsScene)
		_player.set(kEntryMode, 1);
	_video.publishPendingActors();
	_video.beginSceneBlank();
	_membersLoaded = false;
	_entryPhase = kBlankScene;
	_script.reset();
	_cardFrames = cyclesToFrames(kSceneCardCycles) - 1;
}

bool SceneController::runRoomMotionHook(byte vector) {
	if (vector == 4 && isKnockerRoom(_scene))
		_script.placeKnocker();
	if (vector == 4 && _scene == kStoneFaces)
		_script.placeStoneFace();
	if (vector == 4 && _scene == kWallOfHands)
		_script.moveHands();
	if (vector == 4 && _scene == kAlphAndRalph)
		_script.selectGuard();
	return vector == 4 || (vector <= 2 && _script.terrainHook(vector));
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
		_video.setSceneGeometry(_scene);
		_video.setSceneActorModes();
		if (!_video.loadSceneNpc(*_media, _npc))
			return false;
		_entryPhase = kClearCard;
		return true;
	}
	if (_entryPhase == kClearCard) {
		_video.clearPlayfieldRows();
		_video.workRam[ResidentVideo::kPlayfieldHidden] = 0;
		if (!_video.placeSceneActors())
			return false;
		_video.finishSceneEntry();
		_entryPhase = kPlayScene;
		return _video.redrawScene(_avatar, _npc);
	}
	if (_script.waitingForTunnel()) {
		if (!_video.secondDelayDone())
			return true;
		if (!_script.advanceTunnel())
			return false;
		return _script.waitingForTunnel() || _script.cardVisible() || finishRoomTick();
	}
	if (_script.waitingForRescue()) {
		if (!_video.secondDelayDone())
			return true;
		_script.finishRescue();
		return finishRoomTick();
	}
	if (_scene >= kLabyrinthScene && _script.cardVisible()) {
		if (!_script.advanceCard())
			return false;
		if (_script.cardVisible())
			return true;
		if (_resumeRoom && (_player.get(kGameOutcome) & 0x80) && !_script.finishUpdate())
			return false;
		return _script.waitingForTunnel() || finishRoomTick();
	}
	if (_scene < kLabyrinthScene && _opening.awaitingExit) {
		if (!_video.secondDelayDone())
			return true;
		_opening.finishExit();
		return finishGateTick();
	}
	if (!_video.takeMovementTick())
		return true;
	Common::Functor1Mem<byte, bool, SceneController> hook(this, &SceneController::runRoomMotionHook);
	if (!_video.moveSceneActors(hook, _avatar, _npc))
		return false;
	_video.updateSpeech();
	if (!(_player.get(kGameOutcome) & 0x80)) {
		_hasOutcome = true;
		_video.enabledSprites = 0;
		return true;
	}
	if (_scene >= kLabyrinthScene) {
		if (!_script.update(_overlay))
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
	if (_video.workRam[kKeyQueueLength] && readQueuedKey(_video.workRam, key) && key == kKeyRestart) {
		_script.slotAction = RoomScript::kRestartSlot;
		return true;
	}
	Common::Functor1Mem<byte, bool, SceneController> hook(this, &SceneController::runRoomMotionHook);
	if (!_video.updateRoomBackdrop(_overlay, hook))
		return false;
	_player.stepSeed();
	return refreshScene();
}

bool SceneController::finishRoomTick() {
	if (_resumeRoom) {
		_resumeRoom = false;
		byte key;
		const bool haveKey = _video.workRam[kKeyQueueLength] && readQueuedKey(_video.workRam, key);
		if (haveKey && !_script.readKey(key))
			return false;
		if (!haveKey || (byte(key - ' ') & 0x80 && key < kKeyWheelSwitch && key != kKeyRestart)) {
			Common::Functor1Mem<byte, bool, SceneController> hook(this, &SceneController::runRoomMotionHook);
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
		_player.set(kRestorePosition, 0xff);
	_video.workRam[ResidentVideo::kSceneIrqMode] = 0;
	_player.set(kRequestedScene, _player.get(kCurrentScene));
	_video.clearPlayfieldRows();
	_video.restoreWheelColors();
	return finishRoomTick();
}

bool SceneController::refreshScene() {
	_video.takeQueuedScene();
	const byte requested = _player.get(kRequestedScene);
	if (requested & 0x80)
		return _video.drawSceneActors(_avatar, _npc);
	if (requested ? requested != _scene : !_scene) {
		if (!supportsScene(requested))
			return false;
		startScene(requested);
		return true;
	}
	bool needsClear;
	if (!_video.beginTileRedraw(needsClear))
		return false;
	if (needsClear)
		_video.clearTileField();
	return _video.redrawScene(_avatar, _npc);
}

bool SceneController::render(Bytes &pixels) const {
	if (atCard() || (_scene >= kLabyrinthScene && _script.cardVisible()))
		return _video.renderCardField(pixels);
	if (!(_video.workRam[ResidentVideo::kSceneSetup] & 0x80) &&
		(_video.workRam[ResidentVideo::kPlayfieldHidden] & 0x80)) {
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
