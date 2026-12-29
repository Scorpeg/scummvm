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

#include "labyrinth/msx/rooms/pursuer.h"

namespace Labyrinth {

namespace MSX2 {

namespace {

enum {
	kFrameBank = 15,
	kWorldMask = 1023,
	kLeftFrames = 0x1b23,
	kRightFrames = 0x1b27,
	kPatterns = 0xa240,
	kColors = 0xa9e0,
	kStride = 4,
	kReach = 16,
	kSafeLane = 24,
	kOverlap = 48,
	kTop = 107,
	kBottom = 124,
	kTurnMin = 64,
	kTurnEnd = 96
};

int distance(byte section, byte x, byte otherSection, byte otherX) {
	return ABS(int(section * 256 + x) - int(otherSection * 256 + otherX));
}

} // namespace

void Pursuer::spawn() {
	section = 1;
	x = 112;
	y = 104;
	enabled = true;
}

void Pursuer::checkCapture(MotionState &actor, byte playerSection) const {
	if (actor.wrappedLeft)
		--playerSection;
	else if (actor.wrappedRight)
		++playerSection;
	if (distance(section, x, playerSection, actor.x) < kReach && ABS(int(y) - actor.y) != kSafeLane)
		actor.descending = true;
}

void Pursuer::chase(byte playerSection, byte playerX) {
	const int player = playerSection * 256 + playerX;
	int position = section * 256 + x;
	left = position >= player + kReach;
	if (left)
		position = (position - kStride) & kWorldMask;
	right = position <= player - kReach;
	if (right)
		position = (position + kStride) & kWorldMask;
	section = position >> 8;
	x = byte(position);
}

void Pursuer::stepDepth(const MotionState &actor, RefreshSource &source) {
	if (actor.descending)
		return;
	if (upward ? y > kTop : y <= kBottom) {
		y += upward ? -kStride : kStride;
		return;
	}
	const byte first = source.readRefresh();
	const byte second = source.readRefresh();
	const byte draw = 2 * first + (second >> 1) + (second & 1);
	if (draw >= kTurnMin && draw < kTurnEnd && actor.y != y && (left || right))
		upward = !upward;
}

void Pursuer::orderSprites(MotionState &actor, byte playerSection) {
	actor.useRowSlot = distance(section, x, playerSection, actor.x) < kOverlap;
	if (!actor.useRowSlot)
		return;
	if (!actor.descending)
		playerDepth = actor.y;
	const bool behind = playerDepth < y;
	actor.otherSlot = behind ? 0 : 24;
	actor.rowSlot = behind ? 8 : 0;
	actor.slot = behind ? 24 : 16;
}

bool Pursuer::update(RoomServices &room, byte playerSection, byte hedgePath, Bytes data, RefreshSource &source) {
	const bool hall = room.game.selector == kBrickHallway && room.game.corridors.hall == kGuardHall;
	const bool hedge = room.game.selector == kFirstHedge && hedgePath == 1;
	if (!hall && !hedge)
		return true;
	Motion &actor = room.motion;
	if (room.input._captureEnabled)
		checkCapture(actor, playerSection);
	if (!enabled)
		return true;
	room.banks.select(kMiddleWindow, kFrameBank);
	room.banks.select(kUpperWindow, kFrameBank + 1);
	chase(playerSection, actor.x);
	if (section != playerSection || actor.wrappedLeft || actor.wrappedRight) {
		room.sprites.clearGroup(actor.otherSlot);
	} else {
		room.sprites._layout = kVertical;
		room.sprites.place(actor.otherSlot, x, y);
		const byte phase = actor.tick & 3;
		byte frame = 0;
		if (left)
			frame = data[kLeftFrames + phase];
		else if (right)
			frame = data[kRightFrames + phase];
		stepDepth(actor, source);
		if (!room.sprites.uploadFrame(actor.otherSlot, frame, room.banks.view(kColors), room.banks.view(kPatterns)))
			return false;
	}
	orderSprites(actor, playerSection);
	return true;
}

} // namespace MSX2

} // namespace Labyrinth
