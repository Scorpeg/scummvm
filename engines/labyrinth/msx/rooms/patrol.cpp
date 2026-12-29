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

#include "labyrinth/msx/rooms/patrol.h"

namespace Labyrinth {

namespace MSX2 {

void Patrol::movePlayer(Bytes tiles) {
	Motion &actor = _room.motion;
	const byte *held = _room.input._controls.held;
	const uint position = (actor.x << 8) | actor.y;
	bool free[16] = {};
	for (uint i = 0; i < ARRAYSIZE(free); ++i) {
		const uint16 probe = position + i + (_data[_layout.probeX + i] << 8) + _data[_layout.probeX + 16 + i] + _layout.probeBias;
		const uint pos = (probe >> 11) * _layout.rows + byte(probe) / 8;
		if (pos < tiles.size()) {
			for (uint n = 0; n < _layout.passCount; ++n)
				if (tiles[pos] == _data[_layout.passable + n])
					free[i] = true;
		}
	}
	if (held[kUp] && actor.y >= kTop && free[1] && free[2])
		actor.y -= kStride;
	if (held[kDown] && actor.y < _layout.rows * 8 && free[13] && free[14])
		actor.y += kStride;
	if (held[kLeft] && actor.x && free[4] && free[8])
		actor.x -= kStride;
	if (held[kRight] && actor.x < kRightLimit && free[7] && free[11])
		actor.x += kStride;
}

bool Patrol::placePlayer(Bytes tiles, byte slot) {
	Motion &actor = _room.motion;
	_room.sprites._layout = kCompact;
	++actor.tick;
	movePlayer(tiles);
	const byte *held = _room.input._controls.held;
	byte frame = 0;
	if (held[kDown])
		frame = _data[_layout.poseTable + 4 + (actor.tick & 1)];
	if (held[kUp])
		frame = _data[_layout.poseTable + (actor.tick & 3)];
	if (held[kRight])
		frame = _data[_layout.poseTable + 12 + (actor.tick & 3)];
	if (held[kLeft])
		frame = _data[_layout.poseTable + 8 + (actor.tick & 3)];
	_room.sprites.place(slot, actor.x, actor.y);
	return _room.sprites.uploadFrame(slot, frame, _data.subspan(_layout.actorColors), _data.subspan(_layout.actorPatterns));
}

void Patrol::turn(bool blocked) {
	if (blocked) {
		if (!_blocked[_heading])
			return;
	} else {
		++_turnTick;
		if (_turnTick && _turnTick != 48 && _turnTick != 80 && _turnTick != 112 && _turnTick != 144 && _turnTick != 224)
			return;
	}
	const Heading first = _heading < kWest ? kWest : kNorth;
	const Heading other = _heading < kWest ? kEast : kSouth;
	if (_blocked[first] && _blocked[other]) {
		if (blocked)
			_heading = Heading(_heading ^ 1);
	} else if (_blocked[first] || _blocked[other]) {
		_heading = _blocked[first] ? other : first;
	} else {
		const byte next = _seedLow + _seedHigh + _source.readRefresh();
		_seedLow = _seedHigh;
		_seedHigh = next;
		_heading = next & 1 ? first : other;
	}
}

int Patrol::guardCell(byte top) const {
	const int col = (_guardX + (_heading == kWest ? kStride : 0)) / 8;
	const int row = (byte(_guardY - top) + (_heading == kNorth ? kStride : 0)) / 8;
	return col * _layout.rows + row;
}

void Patrol::stepGuard() {
	switch (_heading) {
	case kSouth:
		_guardY += kStride;
		break;
	case kNorth:
		_guardY -= kStride;
		break;
	case kWest:
		_guardX -= kStride;
		break;
	case kEast:
		_guardX += kStride;
		break;
	}
}

bool Patrol::drawGuard() {
	_room.sprites._layout = kCompact;
	const byte slot = _room.motion.otherSlot;
	_room.sprites.place(slot, _guardX, _guardY);
	++_pose;
	const byte frame = 3 * (2 * _heading + !(_pose & 1));
	return _room.sprites.uploadFrame(slot, frame, _data.subspan(_layout.guardColors), _data.subspan(_layout.guardPatterns));
}

bool Patrol::drawTrap(byte x, byte y) {
	_room.sprites._layout = kCompact;
	for (uint i = 0; i < Sprites::kParts; ++i) {
		SpritePart &part = _room.sprites._parts[kTrapSlot + i];
		part.x = x;
		part.y = y + 16;
		part.pattern = 4 * kTrapSlot;
	}
	const Bytes blank = _data.subspan(_layout.trapArt);
	return _room.sprites.uploadFrame(kTrapSlot, 0, blank, blank);
}

bool Patrol::contact() const {
	return ABS(int(_room.motion.x) - _guardX) < 8 && ABS(int(_room.motion.y) - _guardY) < 10;
}

} // namespace MSX2

} // namespace Labyrinth
