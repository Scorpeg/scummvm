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

#ifndef LABYRINTH_SCRIPT_FIELD_H
#define LABYRINTH_SCRIPT_FIELD_H

#include "labyrinth/shared/loaders/scene_data.h"

namespace Labyrinth {

namespace Scripts {

enum {
	kFieldWidth = 296,
	kViewWidth = 72,
	kViewHeight = 24,
	kCellSize = 4,
	kMarkerColumns = kFieldWidth / kCellSize,
	kTerrainStart = 0x2000,
	kLayerBytes = kFieldWidth / kCellSize * (kViewHeight / kCellSize),
	kWallLow = 0x40,
	kWallHigh = 0x20,
	kTunnelFlag = 0x80,
	kMirror = 0x40,
	kInverted = 0x80,
	kOffscreen = 0x80,
	kInactive = 0xff,
	kFirstMonster = 1,
	kFirstObject = 9,
	kSpawnSlot = 13,
	kMarkerSlot = 14,
	kActorCount = 15
};

enum StepResult { kBlocked, kClearStep, kTunnel };

struct Actor : Placement {
	const Shape *art = nullptr;
	byte motion = 0;
	byte timer = 0;
	byte facing = 0;
	byte lastFacing = 0;
	byte latched = 0;
	byte phase = 0;
	byte patrolIndex = 0;
	uint16 previousX = 0;
	byte halfStep = 0;
	byte flags = 0;
	byte pose = 0;
	byte image = 0;
	byte clipX = 0;
	byte clipY = 0;
	byte clipWidth = kViewWidth;
	byte clipHeight = kViewHeight;

	const Frame *frame() const;
	void resetBounds();
	uint distanceTo(const Actor &other) const;
	bool leftOf(const Actor &other) const;
	bool overlaps(const Actor &other) const;
	bool selectPose(byte index, byte orientation);
	void advance();
};

bool inRange(uint16 first, byte width, uint16 second, byte extent, byte inset);

class Field {
public:
	Field(SceneData &data) : _data(data) {}
	byte tile(byte layer, uint x, uint y) const;
	bool paint(byte layer, uint x, uint y, byte pattern);
	StepResult test(const Actor &actor) const;
	Contact *contact(const Actor &actor) const;
	Actor *collision(const Actor &actor);

	void updateMarker(const Actor &actor, byte layer, bool erase = false);
	byte _markers[3][kMarkerColumns] = {};
	bool _fallPending = false;
	Actor _actors[kActorCount] = {};

private:
	SceneData &_data;
};

} // namespace Scripts

} // namespace Labyrinth

#endif
