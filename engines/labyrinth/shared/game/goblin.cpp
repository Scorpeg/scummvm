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

enum {
	kHedgeGoblin = 0x99f6,
	kHallwayGoblin = 0x99dd,
	kCorridorGoblin = 0x989c,
	kPause = 0,
	kRetreat = 1,
	kStun = 2,
	kStagger = 3,
	kGoblinKind = 4,
	kRetreatTable = 5,
	kStaggerTable = 14,
	kChosenDirection = 22,
	kStunPhase = 23,
	kGoblinHead = 0x266,
	kGoblinSpeed = 0x337,
	kGoblinHeading = 0x33b,
	kBearing = 0x33f,
	kRequestedKind = 0x354,
	kHelmetGoblin = 3,
	kHoldPosition = 0xff
};

static const byte kGoblinHeads[] = {1, 255, 255, 0};

static const byte kGoblinInks[] = {7, 5, 7, 9};

} // namespace

byte &RoomScript::goblinField(uint offset) {
	if (_player.currentScene == kHedgeMazeSideA)
		return field(kHedgeGoblin + offset);
	return field((_player.currentScene == kStoneCorridor ? kCorridorGoblin : kHallwayGoblin) + offset);
}

void RoomScript::randomizeGoblin() {
	_sceneState.workRam[kGoblinHeading] = 1;
	goblinField(kPause) = 0;
	byte kind;
	do {
		kind = _player.stepSeed() & 7;
	} while (kind >= 4);
	selectGoblin(kind);
}

void RoomScript::selectGoblin(byte kind) {
	byte *ram = _sceneState.workRam;
	goblinField(kGoblinKind) = kind;
	const byte index = (byte(kind - 1) & 0x80) ? 0 : kind;
	if (index < 4) {
		ram[kGoblinHead] = kGoblinHeads[index];
		ram[SceneState::kActorInks + 2] = kGoblinInks[index];
		ram[kGoblinSpeed] = index < 2 ? 24 : 12;
	}
	if (_player.avatarInkOverride)
		ram[kGoblinSpeed] += 10;
}

void RoomScript::steerGoblin() {
	byte *ram = _sceneState.workRam;
	const byte kind = goblinField(kGoblinKind);
	const byte bearing = ram[kBearing];
	if (!(byte(kind - 1) & 0x80) && kind != 2) {
		if (kind != 1 && kind != kHelmetGoblin)
			return;
		if (bearing && bearing != 4 && bearing != 8 && (_player.stepSeed() & 3))
			return;
	}
	byte direction = bearing;
	if (!bearing && !_goblinCapture) {
		ram[kGoblinHeading] = 0;
		return;
	}
	if (!bearing) {
		if (_player.actorUpdateGate & 0x80) {
			direction = ram[SceneState::kRiseLow] | ram[SceneState::kRiseHigh];
			if (!direction) {
				goblinField(kPause) = kHoldPosition;
				direction = ram[SceneState::kActorModes + 2];
				if (!(direction & 0x80)) {
					ram[SceneState::kDepthMotion] = 0;
					return;
				}
			}
		} else {
			ram[kGoblinHeading] = 0;
		}
	}
	const byte score = _player.donationScore;
	if ((_player.stepSeed() & 15) && !(score & 0x80)) {
		if (score >= 20) {
			direction = bearing;
			if (bearing == 2 || bearing == 3)
				--direction;
			if (bearing == 5 || bearing == 6)
				++direction;
		} else if (score >= 10) {
			direction = bearing;
			if (bearing == 1 || bearing == 3)
				direction = 2;
			if (bearing == 5 || bearing == 7)
				direction = 6;
		}
	}
	goblinField(kChosenDirection) = ram[kGoblinHeading] = direction;
}

void RoomScript::moveGoblin() {
	byte *ram = _sceneState.workRam;
	byte &heading = ram[kGoblinHeading];
	if (ram[kRequestedKind] != goblinField(kGoblinKind)) {
		heading = 0;
		selectGoblin(ram[kRequestedKind]);
		return;
	}
	if (!(ram[SceneState::kSceneSetup] & 0x80))
		return;
	byte &pose = ram[SceneState::kPoseRamp + 2];
	byte &stun = goblinField(kStun);
	if (stun) {
		byte &phase = goblinField(kStunPhase);
		if (!(stun & 0x80) && !--stun) {
			phase = pose = 0xff;
		} else if (phase & 0x80) {
			pose = phase = heading = 0;
			if (_audio)
				_audio->playDirectEffect(43);
		} else if (!phase && pose == 7) {
			++phase;
			if (_audio)
				_audio->playDirectEffect(9);
			_video.clearSpeechRows();
		}
	} else if (!(goblinField(kRetreat) & 0x80)) {
		pose = 0xff;
		heading = goblinField(kRetreatTable + ram[kBearing]);
		--goblinField(kRetreat);
	} else if (!(goblinField(kStagger) & 0x80)) {
		heading = goblinField(kStaggerTable + goblinField(kStagger));
		--goblinField(kStagger);
	} else if (!goblinField(kPause)) {
		steerGoblin();
	} else if (goblinField(kPause) != kHoldPosition) {
		--goblinField(kPause);
		heading = 0;
	}
}

} // namespace Labyrinth
