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

#include "common/endian.h"
#include "labyrinth/msx/game/clock.h"
#include "labyrinth/msx/game/motion.h"

namespace Labyrinth {

namespace MSX2 {

enum {
	kWalkBank = 0x0d,
	kBogBank = 0x0f,
	kStep = 8,
	kSlowStep = 2,
	kStart = 120,
	kHandsStart = 72,
	kActorSlot = 16,
	kOtherSlot = 24,
	kDownFrames = 0x103d,
	kUpFrames = 0x1041,
	kLeftFrames = 0x1046,
	kRightFrames = 0x104b,
	kSequence = 0x106f,
	kBounds = 0x10dd,
	kHighRecord = 0x1598,
	kMiddleRecord = 0x15a4,
	kLowRecord = 0x15b0,
	kWalkPatterns = 0x8000,
	kWalkColors = 0x9a40,
	kStackPatterns = 0x92c0,
	kStackColors = 0xa3a0,
	kClimbPatterns = 0xaee0,
	kClimbColors = 0xba60,
	kPromptPatterns = 0xada0,
	kPromptColors = 0xb160,
	kCastleFront = 120,
	kFirstArch = 8,
	kSecondArch = 168,
	kArchWidth = 64,
	kBridgeX = 112,
	kPathLeft = 148,
	kPathEnd = 164,
	kBogRight = 240,
	kBogExit = 16,
	kCompactLimit = 32,
	kMiddleHeight = 48,
	kLowHeight = 80,
	kUpFrameOffset = 48,
	kWidePose = 2,
	kRowFrame = 9,
	kMessageTimer = 0xdcf0,
	kRowHeight = 16,
	kClimbEnd = 32,
	kPassageEnd = 160,
	kGroupHeight = 32,
	kHiddenY = 0xef
};

void MotionRenderer::mapActor(ActorBanks banks) {
	if (banks == kWalkingBanks) {
		_banks.select(kMiddleWindow, kWalkBank);
		_banks.select(kUpperWindow, kWalkBank + 1);
	} else {
		_banks.select(banks == kPromptBanks ? kUpperWindow : kMiddleWindow, kBogBank);
		_banks.select(kUpperWindow, kBogBank + 1);
	}
}

void MotionRenderer::loadFrame(byte slot, byte frame, uint16 patterns, uint16 colors) {
	if (colors == kClearedRowColors && patterns == kStackPatterns && frame == kRowFrame &&
			(_sprites._layout == kVertical || _sprites._layout == kCompact)) {
		byte rows[Sprites::kFrameSize / 2] = {};
		const uint stride = _sprites._layout == kCompact ? 16 : 32;
		if (_sprites._layout == kCompact)
			rows[kMessageTimer - kClearedRowColors - kRowFrame * 16] = _messages.ticks();
		if (!_sprites.uploadFrame(slot, 0, Bytes(rows, sizeof(rows)), _banks.view(patterns + frame * stride * 2)))
			_valid = false;
		return;
	}
	if (!_sprites.uploadFrame(slot, frame, _banks.view(colors), _banks.view(patterns)))
		_valid = false;
}

bool MotionRenderer::pollDirection() {
	_input.showFrame();
	ControlSample sample;
	_input.readControls(sample);
	_input._controls.poll(sample);
	return !_input.stopped();
}

void MotionState::stepUp() {
	if (y >= top)
		y -= kStep;
}

void MotionState::stepDown() {
	if (y < bottom)
		y += kStep;
}

void MotionState::stepLeft() {
	wrappedLeft = false;
	if (x != left) {
		x -= kStep;
	} else if (!blockLeft) {
		x = right;
		wrappedLeft = true;
	}
}

void MotionState::stepRight() {
	wrappedRight = false;
	if (x != right) {
		x += kStep;
	} else if (!blockRight) {
		x = left;
		wrappedRight = true;
	}
}

void MotionState::resetClimb() {
	canClimb = atPeak = climbing = false;
}

void Motion::init(Scene scene) {
	_events.mapActor(kWalkingBanks);
	_sprites._pose = 0;
	slot = kActorSlot;
	walkFrame = 0;
	otherSlot = kOtherSlot;
	useRowSlot = descending = ascending = arrived = prepared = compact = extraLeg = false;
	x = y = kStart;
	top = _fixed[kBounds];
	left = _fixed[kBounds + 1];
	bottom = _fixed[kBounds + 2];
	right = _fixed[kBounds + 3];
	resetClimb();
	if (scene == kHelpingHands) {
		passageDone = false;
		y = kHandsStart;
	}
}

void Motion::beginStep() {
	_sprites._layout = kVertical;
	++tick;
}

bool Motion::moving() const {
	return _input.held[kUp] || _input.held[kDown] || _input.held[kLeft] || _input.held[kRight];
}

bool Motion::blocked(Scene scene) const {
	if (scene != kGoblinCastle || y > kCastleFront)
		return false;
	if (byte(x - kFirstArch) >= kArchWidth && byte(x - kSecondArch) >= kArchWidth)
		return false;
	return y == kCastleFront ? _input.held[kUp] != 0 : _input.held[kLeft] || _input.held[kRight];
}

void Motion::walk(Scene scene) {
	byte frame = walkFrame;
	if (useRowSlot)
		repeatRows(0);
	if (_sprites._pose == kWidePose)
		_sprites._layout = kWide;
	beginStep();
	if (!moving()) {
		idlePlaced = true;
		frame = 0;
		_sprites.place(slot, x, y);
	}
	if (!blocked(scene)) {
		if (_input.held[kDown]) {
			stepDown();
			frame = _fixed[kDownFrames + (tick & 1)];
			_sprites.place(slot, x, y);
		}
		if (_input.held[kUp]) {
			stepUp();
			frame = _fixed[kUpFrames + (tick & 1)];
			_sprites.place(slot, x, y);
		}
		if (_input.held[kRight]) {
			stepRight();
			frame = _fixed[kRightFrames + (tick & 3)];
			_sprites.place(slot, x, y);
		}
		if (_input.held[kLeft]) {
			stepLeft();
			frame = _fixed[kLeftFrames + (tick & 3)];
			_sprites.place(slot, x, y);
		}
	}
	if (scene != kUpsideDownRoom) {
		if (requestSequence) {
			requestSequence = false;
			tick = 0;
			playing = true;
		} else if (playing) {
			const byte index = tick & 7;
			if (index == 7)
				playing = false;
			else
				frame = _fixed[kSequence + index];
			_sprites.place(slot, x, y);
		}
	}
	walkFrame = frame;
	_events.loadFrame(slot, frame, kWalkPatterns, kWalkColors);
}

void Motion::repeatRows(byte start) {
	const byte first = useRowSlot ? rowSlot : 0;
	_events.loadFrame(first, kRowFrame, kStackPatterns, kClearedRowColors);
	assert(first + 2 * Sprites::kParts <= Sprites::kSlots);
	for (uint i = 0; i < 2 * Sprites::kParts; ++i) {
		const byte row = start + (i / Sprites::kParts) * kRowHeight;
		_sprites._parts[first + i] = {row, 0, byte(first * 4), 0};
	}
}

void Motion::stackGroups() {
	_sprites._layout = kVertical;
	_sprites.place(slot, x, y);
	_events.loadFrame(slot, 0, kStackPatterns, kStackColors);
	if (passage) {
		_sprites._layout = kCompact;
		_sprites.place(slot + Sprites::kParts, x, y + kGroupHeight);
		_events.loadFrame(slot + Sprites::kParts, 6, kStackPatterns, kStackColors);
	}
}

void Motion::approach(int step) {
	y += step;
	if (y == targetY) {
		passageDone = arrived = true;
		descending = ascending = false;
	}
}

bool Motion::moveToTarget() {
	if (arrived || (!(passage && !passageDone) && !descending))
		return false;
	if (!prepared && (descending || ascending)) {
		prepared = true;
		targetY = descending ? (passage ? kPassageEnd : y + kGroupHeight) : 0;
		repeatRows(targetY);
	}
	if (useRowSlot)
		repeatRows(targetY);
	beginStep();
	stackGroups();
	if (descending)
		approach(kSlowStep);
	if (ascending)
		approach(-kSlowStep);
	return true;
}

bool Motion::climb() {
	if (canClimb && _input.held[kUp])
		climbing = true;
	if (_input.held[kDown] && top == y)
		climbing = canClimb = false;
	if (!climbing || atPeak)
		return false;
	beginStep();
	byte frame = 3;
	if (_input.held[kUp]) {
		if (y == kClimbEnd)
			atPeak = true;
		y -= kSlowStep;
	}
	if (_input.held[kDown])
		y += kSlowStep;
	if (_input.held[kUp] || _input.held[kDown])
		frame += 3 * (tick & 1);
	_sprites.place(slot, x, y);
	_events.loadFrame(slot, frame, kClimbPatterns, kClimbColors);
	return true;
}

void Motion::applyDrift() {
	if (tick & 1)
		return;
	drift &= 7;
	x += drift - 4;
	if (_input.held[kLeft]) {
		--x;
		if (drift)
			--drift;
	}
	if (_input.held[kRight]) {
		++x;
		if (drift != 8)
			++drift;
	}
}

void Motion::checkPath() {
	compact = false;
	if (x == kBridgeX && bridge)
		return;
	if (x >= kPathLeft && x < kPathEnd && pathReady) {
		if (!extraLeg)
			applyDrift();
		return;
	}
	compact = odor = true;
}

byte Motion::heightFrame(byte frame) {
	if (_input.held[kUp])
		frame += frame ? 3 : 6;
	if (compact) {
		_sprites._layout = kCompact;
		frame *= 2;
	}
	return frame;
}

bool Motion::crossBog(Scene scene) {
	if (scene == kBogOfEternalStench && _input.held[kLeft] && !x)
		leftEdge = true;
	if (scene != kBogOfEternalStench || y >= top || !x || x == kBogRight) {
		drift = 0;
		return false;
	}
	beginStep();
	const byte previousY = y;
	if (_input.held[kUp])
		y -= kStep;
	if (_input.held[kDown])
		y += kStep;
	checkPath();
	const uint lowerRecord = y < kLowHeight ? kMiddleRecord : kLowRecord;
	const uint offset = y < kMiddleHeight ? uint(kHighRecord) : lowerRecord;
	if (y == kBogExit)
		crossed = true;
	const byte *record = &_fixed[offset];
	byte frame = record[0];
	if (!record[5] && _input.held[kUp])
		frame += kUpFrameOffset;
	_events.mapActor(record[5] ? kBogBanks : kWalkingBanks);
	if (previousY <= kCompactLimit)
		compact = false;
	_events.loadFrame(slot, heightFrame(frame), READ_LE_UINT16(record + 1), READ_LE_UINT16(record + 3));
	heightFrame(0);
	_sprites.place(slot, x, y);
	return true;
}

void Motion::waitForDirection() {
	if (!idlePlaced || !waitForInput)
		return;
	waitForInput = false;
	walkFrame = 0;
	_sprites._layout = kCompact;
	_events.mapActor(kPromptBanks);
	_sprites.place(0, x, y - 4);
	_events.loadFrame(0, 0, kPromptPatterns, kPromptColors);
	_sprites.publish();
	do {
		if (!_events.pollDirection())
			return;
	} while (!moving());
	for (uint i = 0; i < 3; ++i)
		_sprites._parts[i].y = kHiddenY;
}

void Motion::update(Scene scene) {
	_sprites._down = _input.held[kDown] != 0;
	if (scene != kUpsideDownRoom)
		_events.mapActor(kWalkingBanks);
	wrappedLeft = wrappedRight = false;
	_events.mapActor(kBogBanks);
	if (crossBog(scene))
		return;
	_events.mapActor(kWalkingBanks);
	if (moveToTarget() || climb())
		return;
	walk(scene);
	waitForDirection();
}

} // namespace MSX2

} // namespace Labyrinth
