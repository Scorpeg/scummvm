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

#include "labyrinth/rooms/movie_begins.h"

#include "common/endian.h"
#include "common/util.h"

#include "labyrinth/score.h"
#include "labyrinth/startup.h"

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
	kCueDelays = 0x8ec5,
	kSpeechPointersLow = 0x8ed4,
	kSpeechPointersHigh = 0x8edb
};

} // namespace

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
	return _overlay.empty() ? 0 : _overlay[kPrgHeaderSize + kOpeningCue - kRoomLoadBase];
}

bool EntranceProgram::closing() const {
	return !_overlay.empty() && !(_overlay[kPrgHeaderSize + kGateCloseStep - kRoomLoadBase] & 0x80);
}

void EntranceProgram::finishExit() {
	_video.workRam[ResidentVideo::kQueuedScene] = kLabyrinthScene;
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
		if (!cue && _player.get(kCurrentScene) == kMovieBeginsScene) {
			if (_audio && !_audio->startSong(_overlay, kRoomLoadBase, kGateSong))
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
			if (!_video.showEntranceSpeech(_overlay, speechAddress))
				return false;
		}
		++cue;
		return true;
	}
	if (delay == 1) {
		if (cue == 7) {
			_player.requestScene(1, kEntranceGate);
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

} // namespace Labyrinth
