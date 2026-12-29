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

#include "labyrinth/shared/game/field.h"

namespace Labyrinth {

namespace Scripts {

namespace {

enum {
	kContactWidth = 8,
	kClearWidth = 3
};

uint tileOffset(byte layer, uint x, uint y) {
	return kTerrainStart + layer * kLayerBytes + x / kCellSize * (kViewHeight / kCellSize) + y / kCellSize;
}

bool intersects(byte first, byte width, byte second, byte extent) {
	return first >= second ? first - second < extent : second - first < width;
}

byte baseDepth(const Actor &actor) {
	return actor.flags & kInverted ? actor.depth : kViewHeight - 1 - actor.depth;
}

} // namespace

void Field::updateMarker(const Actor &actor, byte layer, bool erase) {
	if (actor.layer != layer || !actor.frame())
		return;
	const uint half = actor.frame()->width / 2;
	const uint oldColumn = ((erase ? actor.x : actor.previousX) + half) / kCellSize;
	const uint center = actor.x + half;
	const uint column = center / kCellSize;
	const uint actorPlane = actor.kind < 4 ? 1 : 0;
	byte *plane = _markers[actor.kind ? actorPlane : 2];
	if (oldColumn < kMarkerColumns)
		plane[oldColumn] = 0;
	if (!erase && column < kMarkerColumns)
		plane[column] = center & 2 ? 0x0f : 0xf0;
}

bool inRange(uint16 first, byte width, uint16 second, byte extent, byte inset) {
	const byte left = (byte)(width - inset);
	const byte right = (byte)(extent - inset);
	const uint distance = first < second ? second - first : first - second;
	const byte limit = first < second ? left : right;
	const byte extra = first < second ? right : left;
	return distance <= (limit & 0x80 ? 0 : limit) || distance + (extra & 0x80 ? 0 : extra) >= 0x10000;
}

void Actor::resetBounds() {
	clipX = clipY = 0;
	clipWidth = kViewWidth;
	clipHeight = kViewHeight;
}

bool Actor::leftOf(const Actor &other) const {
	return x < other.x;
}

uint Actor::distanceTo(const Actor &other) const {
	return leftOf(other) ? other.x - x : x - other.x;
}

const Frame *Actor::frame() const {
	if (!art || pose >= art->poses.size() || image >= art->poses[pose].size())
		return nullptr;
	return &art->poses[pose][image];
}

bool Actor::selectPose(byte index, byte orientation) {
	if (!art || index >= art->poses.size() || art->poses[index].empty())
		return false;
	pose = index;
	image = 0;
	flags = (flags & kInverted) | orientation;
	return true;
}

void Actor::advance() {
	if (frame())
		image = (image + 1) % art->poses[pose].size();
}

bool Actor::overlaps(const Actor &other) const {
	const Frame *a = frame();
	const Frame *b = other.frame();
	return a && b && slot != other.slot && layer == other.layer && other.status != kInactive &&
		   intersects(line, lineHeight, other.line, other.lineHeight) &&
		   inRange(x, a->width, other.x, b->width, 3) &&
		   intersects(baseDepth(*this), a->height, baseDepth(other), b->height);
}

Actor *Field::collision(const Actor &actor) {
	for (Actor &other : _actors)
		if (actor.overlaps(other))
			return &other;
	return nullptr;
}

byte Field::tile(byte layer, uint x, uint y) const {
	const uint pos = tileOffset(layer, x, y);
	return pos < _data.map.size() ? _data.map[pos] : kWallLow | kWallHigh;
}

bool Field::paint(byte layer, uint x, uint y, byte pattern) {
	const uint pos = tileOffset(layer, x, y);
	if (pos >= _data.map.size())
		return false;
	_data.map[pos] = (_data.map[pos] & kTunnelFlag) | pattern;
	return true;
}

StepResult Field::test(const Actor &actor) const {
	const Frame *frame = actor.frame();
	if (!frame)
		return kBlocked;
	const byte sum = actor.line + actor.depth;
	const byte y = actor.flags & kInverted ? sum : kViewHeight - 1 - sum;
	const byte wall = y & 2 ? kWallHigh : kWallLow;
	uint clear = frame->width;
	for (uint i = 0; i < frame->width; ++i) {
		const byte value = tile(actor.layer, (uint16)(actor.x + i), y);
		if (value & wall)
			return kBlocked;
		if (value & kTunnelFlag)
			--clear;
	}
	return clear < kClearWidth ? kTunnel : kClearStep;
}

Contact *Field::contact(const Actor &actor) const {
	const Frame *frame = actor.frame();
	if (!frame)
		return nullptr;
	for (Contact &entry : _data.contacts)
		if (entry.layer == actor.layer && inRange(actor.x, frame->width, entry.column * kCellSize, kContactWidth, 1))
			return &entry;
	return nullptr;
}

} // namespace Scripts

} // namespace Labyrinth
