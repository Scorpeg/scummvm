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
#include "labyrinth/shared/sound.h"

namespace Labyrinth {

namespace {

enum FinalData {
	kInitPending = 0x8d95, kChallengePending = 0x8d96, kCycleInk = 0x8d97,
	kSinglePose = 0x8d98, kReactionSound = 0x8d99, kReactionTicks = 0x8d9a,
	kElephantTicks = 0x8d9b, kPairedPose = 0x8d9c, kChallengeTicks = 0x8d9d,
	kReactionInk = 0x8d9e, kRepeatFlag = 0x8d9f, kFallTicks = 0x8da0,
	kLeftEdge = 0x8eca, kRightEdge = 0x8ed2, kCastleWheel = 0x8f2b,
	kChallengeText = 0x902e, kEndingText = 0x907f, kSexToken = 0x90e8,
	kFallText = 0x90fd, kHiddenWords = 0x914d, kFinalSong = 0x92d1,
	kLeftPose = 0x36d, kRightPose = 0x36e, kMiddlePose = 0x36f,
	kReactionColor = SceneState::kActorInks + 2, kLastPose = SceneState::kIdlePoses + 6
};

enum FinalCommand {
	kDenyPower = 0x8dc2, kAskElephants = 0x8dd2, kAskPower = 0x8ddd, kAskTowels = 0x8ded,
	kThrowElephants = 0x8e00, kThrowPower = 0x8e10, kThrowTowels = 0x8e1e,
	kDenyElephants = 0x8e2e, kDenyTowels = 0x8e3e
};

enum FinalCue {
	kReplySound = 28, kThrowSound = 43, kDenySound = 1, kFootstep = 24,
	kDropSound = 13, kLandSound = 14, kFallSound = 18, kFemaleToken = 0x10,
	kFallOutcome = 1, kWinOutcome = 2
};

} // namespace

bool RoomScript::initFinal() {
	if (!(field(kInitPending) & 0x80))
		return true;
	field(kInitPending) = 0;
	if (!_wheel.openRoom(_record, _resident, _player.currentScene, _player.beggarHint,
						 &field(kHiddenWords), kFinalEnd - kHiddenWords))
		return false;
	if (_player.playerSex)
		field(kSexToken) = kFemaleToken;
	_video.enabledSprites = 0xff;
	return true;
}

bool RoomScript::restoreCastleWheel() {
	Bytes wheel;
	if (!copyWheelTemplate(*_overlay, kPrgHeaderSize + kCastleWheel - kRoomLoadBase, wheel) ||
		kWheelBase - kResidentBase + wheel.size() > _resident.program.size())
		return false;
	memcpy(_resident.program.data() + kWheelBase - kResidentBase, wheel.data(), wheel.size());
	return true;
}

void RoomScript::playFinalStep() {
	const byte *ram = _sceneState.workRam;
	if ((ram[SceneState::kDepthMotion] & 0x80) && ram[SceneState::kPoseSteps + 1] == 3)
		effect(kFootstep);
}

void RoomScript::checkLedge() {
	const auto &player = _player.actors[0];
	const byte row = player.depth >> 2;
	if (player.xLow < field(kLeftEdge + row) || player.xLow >= field(kRightEdge + row)) {
		field(kFallTicks) = 9;
		_sceneState.workRam[SceneState::kDepthMotion] = 0;
	}
}

void RoomScript::updateElephants() {
	byte *ram = _sceneState.workRam;
	const byte ticks = field(kElephantTicks)--;
	if (!ticks) {
		memset(ram + SceneState::kIdlePoses + 1, 0, 6);
		ram[kLastPose] = 2;
		effect(kLandSound);
	} else if (ticks == 8) {
		ram[kLastPose - 2] = ram[kLastPose - 1] = ram[kLastPose] = 3;
		effect(kDropSound);
	}
}

bool RoomScript::updateFinal() {
	if (!initFinal())
		return false;
	playFinalStep();
	if (field(kFallTicks) & 0x80) {
		checkLedge();
	} else {
		if (field(kFallTicks) == 8)
			effect(kDropSound);
		byte &x = _player.actors[0].xLow;
		x += x & 0x80 ? 1 : -1;
		if (--field(kFallTicks) & 0x80) {
			effect(kFallSound);
			_sceneState.startRoomDelay(_resident.appleRules ? 2 : 6);
			_waitingForFall = true;
			return true;
		}
	}
	byte *ram = _sceneState.workRam;
	byte &action = ram[SceneState::kNpcIdleAction];
	if (field(kChallengePending) & 0x80) {
		++field(kChallengePending);
		field(kChallengeTicks) = 38;
		if (!say(kChallengeText))
			return false;
	}
	if (!(field(kChallengeTicks) & 0x80))
		action = (--field(kChallengeTicks) & 0x80) ? 0 : 1;
	if (!(field(kElephantTicks) & 0x80))
		updateElephants();

	const byte ticks = field(kReactionTicks);
	if (ticks & 0x80)
		return true;
	if (!--field(kReactionTicks)) {
		if (!_resident.appleRules && _audio && !_audio->startSong(*_overlay, kRoomLoadBase, kFinalSong))
			return false;
		const bool victory = !(field(kRepeatFlag) & 0x80);
		if (!_video.beginCustomCard(*_overlay, kEndingText, victory))
			return false;
		if (_resident.appleRules && victory) {
			_message = kWaitForScore;
			return !_audio || _audio->startSong(*_overlay, kRoomLoadBase, kFinalSong);
		}
		_message = kFinalCard;
		return true;
	}
	if (ticks == 19) {
		ram[kReactionColor] = field(kReactionInk);
		++ram[SceneState::kSpriteRequest];
		effect(field(kReactionSound));
		return true;
	}
	if (ticks < 19) {
		if (!(field(kCycleInk) & 0x80)) {
			++ram[kReactionColor];
			++ram[SceneState::kSpriteRequest];
		}
		if (!(field(kSinglePose) & 0x80)) {
			field(kSinglePose) ^= 1;
			ram[kMiddlePose] = field(kSinglePose) ? field(kSinglePose) : 3;
			action = 0;
		}
		if (!(field(kPairedPose) & 0x80)) {
			field(kPairedPose) ^= 1;
			ram[kLeftPose] = ram[kRightPose] = field(kPairedPose) ? 4 : 0;
			if (field(kPairedPose))
				ram[kMiddlePose] = 2;
			action = 0;
		}
	}
	if (ticks == 17)
		ram[kLastPose] = 3;
	if (ticks < 11 && action >= 5 && action < 8)
		action = (_player.stepSeed() & 3) ? 7 : 5;
	if (ticks == 10)
		ram[kLastPose] = 2;
	return true;
}

bool RoomScript::finishFinalTick() {
	if (!_waitingForFall)
		return true;
	_waitingForFall = false;
	_player.gameOutcome = kFallOutcome;
	_message = kFallCard;
	return _video.beginCustomCard(*_overlay, kFallText, true);
}

bool RoomScript::advanceFinalCard() {
	if (_message != kWaitForScore) {
		if (!_video.roomCardDone())
			return true;
		if (_message == kFallCard) {
			_message = 0;
			return restoreCastleWheel();
		}
		_message = kWaitForScore;
	}
	const bool replay = field(kRepeatFlag) & 0x80;
	const bool waitForSong = !_resident.appleRules || !replay;
	const SongState song = _audio && waitForSong ? _audio->songState() : kSongFinished;
	if (song != kSongFinished)
		return song == kSongRunning;
	_message = 0;
	if (!replay) {
		if (!restoreCastleWheel())
			return false;
		_player.gameOutcome = kWinOutcome;
	} else {
		byte *ram = _sceneState.workRam;
		ram[SceneState::kQueuedScene] = ram[SceneState::kNpcIdleAction] = ram[kLastPose] = 0;
		ram[SceneState::kActorModes + 2] = ram[SceneState::kActorModes] = 0;
		for (uint address = kChallengePending; address <= kPairedPose; ++address)
			field(address) = 0xff;
	}
	return true;
}

void RoomScript::startReaction(byte sound) {
	field(kReactionSound) = sound;
	field(kReactionTicks) = 21;
	field(kChallengeTicks) = 0xff;
	_video.clearSpeechRows();
}

bool RoomScript::finalCommand(uint16 entry) {
	byte &action = _sceneState.workRam[SceneState::kNpcIdleAction];
	switch (entry) {
	case kDenyPower:
		startReaction(kReplySound);
		action = 5;
		field(kReactionInk) = 1;
		break;
	case kAskElephants:
		startReaction(kReplySound);
		action = 3;
		break;
	case kAskPower:
		startReaction(kReplySound);
		field(kReactionInk) = 5;
		action = 4;
		break;
	case kAskTowels:
		startReaction(kReplySound);
		field(kReactionInk) = field(kPairedPose) = 1;
		action = 3;
		break;
	case kThrowElephants:
		startReaction(kThrowSound);
		field(kReactionInk) = 1;
		action = 6;
		break;
	case kThrowPower:
		startReaction(kReplySound);
		action = field(kCycleInk) = 3;
		break;
	case kThrowTowels:
		startReaction(kReplySound);
		field(kReactionInk) = 1;
		action = 9;
		break;
	case kDenyElephants:
		startReaction(kDenySound);
		_sceneState.workRam[SceneState::kDepthMotion + 2] = 0;
		field(kElephantTicks) = 10;
		break;
	case kDenyTowels:
		startReaction(kReplySound);
		action = 3;
		field(kSinglePose) = 0;
		break;
	default:
		return false;
	}
	return true;
}

} // namespace Labyrinth
