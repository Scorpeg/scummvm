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

#include "labyrinth/gate.h"

#include "common/endian.h"
#include "common/util.h"

#include "labyrinth/score.h"
#include "labyrinth/startup.h"
#include "labyrinth/timing.h"

namespace Labyrinth {

namespace {

enum GateData {
	kGateEntryDepth = 0xc0,
	kRisePauseHeight = 0xe0,
	kRisePauseTicks = 12,
	kFacePulse = 0x8eb3,
	kOpeningCue = 0x8eb4,
	kCueCountdown = 0x8eb5,
	kFaceCountdown = 0x8eb7,
	kFacePose = 0x8eb8,
	kGateCloseStep = 0x8ed3,
	kRiseMode = 0x8e07,
	kRiseStep = 0x8e08,
	kFaceCounters = 0x8ee2,
	kCuePoses = 0x8eb9,
	kGreetingName = 0x8f22,
	kGreetingNameLimit = 28,
	kGateSong = 0x9200,
	kCueDelays = 0x8ec5,
	kSpeechPointersLow = 0x8ed4,
	kSpeechPointersHigh = 0x8edb
};

} // namespace

bool LabyrinthEntrance::load(const Common::Archive &media, byte scene) {
	if (scene > kGuardScene || _resident.bank.size() < kRelocatedSize ||
		_resident.program.size() < kRelocatedSource - kResidentBase || !_video.loadSceneAvatar(media, _avatar))
		return false;
	_media = &media;
	_video.loadSceneItems(_player);
	startScene(scene);
	return true;
}

bool LabyrinthEntrance::readEntranceMap() {
	bool changed = false;
	if (!_video.loadSceneMembers(*_media, _room, _program.image, changed))
		return false;
	if (_scene == kGuardScene) {
		_hallway.bindOverlay(_program.image);
		return _map[kRoomProgramName + 1] == '4' && _program.image.size() >= kPrgHeaderSize + Hallway::kGuardEnd - kRoomLoadBase;
	}
	if (_scene == kGoblinScene) {
		_hallway.bindOverlay(_program.image);
		return _map[kRoomProgramName + 1] == '3' && _program.image.size() >= kPrgHeaderSize + Hallway::kGoblinEnd - kRoomLoadBase;
	}
	if (_scene == kHallwayScene)
		return _map[kRoomProgramName + 1] == '2' && _program.image.size() >= kPrgHeaderSize + Hallway::kImageEnd - kRoomLoadBase;
	return !changed || (_map[kRoomProgramName + 1] == '1' && _program.image.size() >= kPrgHeaderSize + kGateSong - kRoomLoadBase);
}

void LabyrinthEntrance::saveClock() {
	_video.saveSceneItems(_player);
}

void LabyrinthEntrance::startScene(byte scene) {
	_scene = scene;
	_player.set(kRequestedScene, scene);
	_video.clearWheelColors();
	_player.set(kCurrentScene, scene);
	_video.beginSceneEntry();
	if (!scene)
		_player.set(kEntryMode, 1);
	_video.publishPendingActors();
	_video.beginSceneBlank();
	_membersLoaded = false;
	_entryPhase = kBlankScene;
	_hallway.reset();
	switch (scene) {
	case kMovieScene:
		_cardFrames = cyclesToFrames(kMovieCardCycles);
		break;
	case kHallwayScene:
		_cardFrames = cyclesToFrames(kHallwayCardCycles);
		break;
	case kGuardScene:
		_cardFrames = cyclesToFrames(kGuardCardCycles);
		break;
	case kGoblinScene:
		_cardFrames = cyclesToFrames(kGoblinCardCycles);
		break;
	default:
		_cardFrames = cyclesToFrames(kGateCardCycles);
		break;
	}
}

void EntranceProgram::animateJarethFace() {
	const byte cue = field(kOpeningCue);
	byte &pose = field(kFacePose);
	byte &pulse = field(kFacePulse);
	if (--field(kFaceCountdown))
		return;
	field(kFaceCountdown) = 1;
	if (!cue)
		return;
	if (cue < 8) {
		if (pulse & 0x80) {
			pulse = 0;
			if (pose == 4)
				pose = 1;
		} else {
			if (!(_player.stepSeed() & 7))
				pose = _player.stepSeed() & 3;
			else
				pose = (--field(kFaceCounters + cue) & 0x80) ? 1 : 4;
			pulse = 0xff;
		}
	} else if (cue < 11) {
		pose = field(kCuePoses + cue);
	}
	_video.workRam[ResidentVideo::kNpcIdleAction] = pose;
}

void EntranceProgram::raisePlayer() {
	if (_video.workRam[ResidentVideo::kRiseLock] & 0x80)
		return;
	byte &rise = _video.workRam[ResidentVideo::kRiseLow];
	if (rise < kRisePauseHeight) {
		_video.workRam[ResidentVideo::kActorAction] = 5;
		rise += 4;
	} else if (field(kRiseStep) < kRisePauseTicks) {
		_video.workRam[ResidentVideo::kIdlePoses + 6] = 3;
		_video.workRam[ResidentVideo::kActorAction] = field(kRiseStep) ? 0 : 1;
		++field(kRiseStep);
	} else {
		_video.workRam[ResidentVideo::kIdlePoses + 6] = 0;
		_video.workRam[ResidentVideo::kActorAction] = 4;
		rise += 2;
	}
	if (!(rise & 0x80)) {
		rise = _video.workRam[ResidentVideo::kRiseHigh] = 0;
		field(kRiseMode) = 0xff;
		_video.workRam[ResidentVideo::kRiseLock] = 0xff;
		_video.workRam[ResidentVideo::kHours] = 13;
		_video.workRam[ResidentVideo::kMinutes] = _video.workRam[ResidentVideo::kSeconds] = _video.workRam[ResidentVideo::kSecondTimer] = 0;
	}
}

byte EntranceProgram::cue() const {
	return image.empty() ? 0 : image[kPrgHeaderSize + kOpeningCue - kRoomLoadBase];
}

bool EntranceProgram::closing() const {
	return !image.empty() && !(image[kPrgHeaderSize + kGateCloseStep - kRoomLoadBase] & 0x80);
}

void EntranceProgram::finishExit() {
	_video.workRam[ResidentVideo::kQueuedScene] = 2;
	_video.workRam[ResidentVideo::kPoseRamp] = 0xff;
	++field(kGateCloseStep);
	awaitingExit = false;
}

bool EntranceProgram::runTerrainHook(byte vector) {
	return vector <= 2;
}

void EntranceProgram::editGateTile(uint table) {
	Common::Functor1Mem<byte, bool, EntranceProgram> hook(this, &EntranceProgram::runTerrainHook);
	ResidentVideo::ActorTile tile;
	if (_video.readActorTile(hook, tile))
		_video.changeSceneTile(tile.cell, _video.sceneMap[table + tile.tile]);
}

bool EntranceProgram::update() {
	if (!(field(kGateCloseStep) & 0x80)) {
		if (field(kGateCloseStep) < 2) {
			editGateTile(kClosingTiles);
			if (_audio)
				_audio->playEffect(3);
			_video.workRam[ResidentVideo::kPoseRamp] = 0;
			_player.set(kPlayerDepth, kGateEntryDepth);
			_video.workRam[ResidentVideo::kActorModes] = 0xff;
		} else {
			if (_audio)
				_audio->playEffect(5);
			_video.startSecondDelay(4);
			awaitingExit = true;
			return true;
		}
		++field(kGateCloseStep);
		return true;
	}
	if (_audio && _video.workRam[ResidentVideo::kPoseSteps + 1] == 3)
		_audio->playEffect(24);
	animateJarethFace();
	if (field(kRiseMode) && !(field(kRiseMode) & 0x80))
		raisePlayer();
	if (!advanceCue())
		return false;
	const byte depth = _player.get(kPlayerDepth);
	if (depth >= 50 && depth < 128) {
		field(kGateCloseStep) = 0;
		_video.sceneMap[kTerrainTypes] = _video.sceneMap[kTerrainTypes + 2] = 14;
	}
	return true;
}

bool EntranceProgram::advanceCue() {
	byte &cue = field(kOpeningCue);
	byte &delay = field(kCueCountdown);
	if (cue >= 14)
		return true;
	if (cue < 7 && (_video.workRam[kFireLatch] & 0x80)) {
		cue = 7;
		delay = 1;
		if (_audio)
			_audio->stopSong();
	} else if (!--delay) {
		if (!cue && !_player.get(kCurrentScene)) {
			if (_audio && !_audio->startSong(image, kRoomLoadBase, kGateSong))
				return false;
			uint i = 0;
			while (i < kGreetingNameLimit && _player.nameByte(i)) {
				field(kGreetingName + i) = _player.nameByte(i);
				++i;
			}
			field(kGreetingName + i) = '.';
			field(kGreetingName + i + 1) = 0;
		} else if (!cue)
			cue = 7;
		delay = field(kCueDelays + cue);
		if (cue < 7) {
			const uint16 speechAddress = field(kSpeechPointersLow + cue) | (field(kSpeechPointersHigh + cue) << 8);
			if (!_video.showEntranceSpeech(image, speechAddress))
				return false;
		}
		++cue;
		return true;
	}
	if (delay == 1) {
		if (cue == 7) {
			_player.requestScene(1, kGateScene);
			field(kFacePulse) = 1;
		} else if (cue == 11 || cue == 12) {
			editGateTile(kOpeningTiles);
			if (_audio)
				_audio->playEffect(3);
		} else if (cue >= 13 && !(field(kRiseMode) & 0x80)) {
			field(kRiseMode) = 1;
		}
	}
	return true;
}

bool LabyrinthEntrance::runGateMotionHook(byte vector) {
	if (vector == 4 && _scene == kGuardScene)
		_hallway.selectGuard();
	return vector == 4 || (vector <= 2 && (_scene != kGoblinScene || _hallway.terrainHook(vector)));
}

bool LabyrinthEntrance::frame() {
	if (slotAction() != Hallway::kNoSlot)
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
			if (!readEntranceMap())
				return false;
			_membersLoaded = true;
		}
		if (--_cardFrames)
			return true;
		_video.setSceneGeometry(_scene);
		_video.setSceneActorModes();
		if (!_video.loadSceneNpc(*_media, _jareth))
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
		return _video.redrawScene(_avatar, _jareth);
	}
	if (_hallway.waitingForTunnel()) {
		if (!_video.secondDelayDone())
			return true;
		if (!_hallway.advanceTunnel())
			return false;
		return _hallway.waitingForTunnel() || _hallway.cardVisible() || finishHallwayTick();
	}
	if (_hallway.waitingForRescue()) {
		if (!_video.secondDelayDone())
			return true;
		_hallway.finishRescue();
		return finishHallwayTick();
	}
	if (_scene >= kHallwayScene && _hallway.cardVisible()) {
		if (!_hallway.advanceCard())
			return false;
		if (_hallway.cardVisible())
			return true;
		if (_resumeHallway && (_player.get(kGameOutcome) & 0x80) && !_hallway.finishUpdate())
			return false;
		return _hallway.waitingForTunnel() || finishHallwayTick();
	}
	if (_scene < kHallwayScene && _program.awaitingExit) {
		if (!_video.secondDelayDone())
			return true;
		_program.finishExit();
		return finishGateTick();
	}
	if (!_video.takeMovementTick())
		return true;
	Common::Functor1Mem<byte, bool, LabyrinthEntrance> hook(this, &LabyrinthEntrance::runGateMotionHook);
	if (!_video.moveSceneActors(hook, _avatar, _jareth))
		return false;
	_video.updateSpeech();
	if (!(_player.get(kGameOutcome) & 0x80)) {
		_hasOutcome = true;
		_video.enabledSprites = 0;
		return true;
	}
	if (_scene >= kHallwayScene) {
		if (!_hallway.update(_program.image))
			return false;
		_resumeHallway = true;
		return _hallway.waitingForTunnel() || _hallway.cardVisible() || finishHallwayTick();
	}
	const bool ok = _program.update();
	if (!ok || _program.awaitingExit)
		return ok;
	return finishGateTick();
}

bool LabyrinthEntrance::finishGateTick() {
	byte key;
	if (_video.workRam[kKeyQueueLength] && readQueuedKey(_video.workRam, key) && key == kKeyRestart) {
		_hallway.slotAction = Hallway::kRestartSlot;
		return true;
	}
	Common::Functor1Mem<byte, bool, LabyrinthEntrance> hook(this, &LabyrinthEntrance::runGateMotionHook);
	if (!_video.updateRoomBackdrop(_program.image, hook))
		return false;
	_player.stepSeed();
	return refreshScene();
}

bool LabyrinthEntrance::finishHallwayTick() {
	if (_resumeHallway) {
		_resumeHallway = false;
		byte key;
		const bool haveKey = _video.workRam[kKeyQueueLength] && readQueuedKey(_video.workRam, key);
		if (haveKey && !_hallway.readKey(key))
			return false;
		if (!haveKey || (byte(key - ' ') & 0x80 && key < kKeyWheelSwitch && key != kKeyRestart)) {
			Common::Functor1Mem<byte, bool, LabyrinthEntrance> hook(this, &LabyrinthEntrance::runGateMotionHook);
			if (!_video.updateRoomBackdrop(_program.image, hook))
				return false;
		}
		if (_hallway.waitingForRescue() || _hallway.cardVisible() || slotAction() != Hallway::kNoSlot)
			return true;
	}
	_player.stepSeed();
	return refreshScene();
}

bool LabyrinthEntrance::resumeSlotMenu(bool saved) {
	_hallway.slotAction = Hallway::kNoSlot;
	if (saved)
		_player.set(kRestorePosition, 0xff);
	_video.workRam[ResidentVideo::kSceneIrqMode] = 0;
	_player.set(kRequestedScene, _player.get(kCurrentScene));
	_video.clearPlayfieldRows();
	_video.restoreWheelColors();
	return finishHallwayTick();
}

bool LabyrinthEntrance::refreshScene() {
	_video.takeQueuedScene();
	const byte requested = _player.get(kRequestedScene);
	if (requested & 0x80)
		return _video.drawSceneActors(_avatar, _jareth);
	if (requested ? requested != _scene : !_scene) {
		if (requested > kGuardScene)
			return false;
		startScene(requested);
		return true;
	}
	bool needsClear;
	if (!_video.beginTileRedraw(needsClear))
		return false;
	if (needsClear)
		_video.clearTileField();
	return _video.redrawScene(_avatar, _jareth);
}

bool LabyrinthEntrance::render(Bytes &pixels) const {
	if (atCard() || (_scene >= kHallwayScene && _hallway.cardVisible()))
		return _video.renderCardField(pixels);
	if (!(_video.workRam[ResidentVideo::kSceneSetup] & 0x80) &&
		(_video.workRam[ResidentVideo::kPlayfieldHidden] & 0x80)) {
		if (!_video.renderCardField(pixels))
			return false;
		_video.drawPublishedActors(pixels);
		if (usesRoomWheel())
			_hallway.drawWheel(pixels);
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
		_hallway.drawWheel(pixels);
	return true;
}

} // namespace Labyrinth
