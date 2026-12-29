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

#include "common/util.h"
#include "labyrinth/shared/game/interpreter.h"
#include "labyrinth/shared/graphics/field_view.h"
#include "labyrinth/x1/sound/draw_clock.h"

namespace Labyrinth {

namespace Scripts {

namespace {

enum {
	kMarkerTop = 148,
	kMarkerLeft = 3,
	kMarkerWidth = kMarkerColumns,
	kMarkerRows = 12,
	kSharpDoor = 0x2658 - 0x100,
	kPcDoor = 0x2d22 - 0x100,
	kSharpMarkers = 0x1aa7 - 0x100,
	kPcMarkers = 0x2b45 - 0x100,
	kLeft = 4,
	kTop = 40,
	kFallColumn = 13,
	kFallRow = 5,
	kFallPattern = 12,
	kPatternStart = 0x800,
	kPatternMask = 31,
	kPatternSize = 48,
	kCharacterSize = 24,
	kTileHeight = 8,
	kPlaneStride = 2,
	kRowBytes = 6,
	kPartBytes = 12
};

byte reverseBits(byte value) {
	value = (value >> 4) | (value << 4);
	value = ((value & 0xcc) >> 2) | ((value & 0x33) << 2);
	return ((value & 0xaa) >> 1) | ((value & 0x55) << 1);
}

} // namespace

FieldView::FieldView(PlanarScreen &screen, Common::Platform platform, X1::DrawClock *clock)
	: _screen(screen), _sharp(platform == Common::kPlatformSharpX1), _clock(clock) {
}

bool FieldView::beginGrid(Field &field) {
	_fallVisible = _sharp && field._fallPending;
	field._fallPending = false;
	return _fallVisible;
}

void FieldView::removeFallMark() {
	if (!_fallVisible)
		return;
	_fallVisible = false;
	for (uint half = 0; half < 2; ++half)
		for (uint line = 0; line < kTileHeight; ++line)
			for (uint plane = 0; plane < PlanarScreen::kPlanes; ++plane)
				_screen.writePlane(plane, kLeft + 2 * kFallColumn + half, kTop + kTileHeight * kFallRow + line,
								   _underlay[half][line][plane]);
}

bool FieldView::drawMap(const SceneData &data, const Field &field, byte layer, uint camera) {
	if (data.map.size() < kTerrainStart + (layer + 1u) * kLayerBytes || camera > kFieldWidth - kViewWidth)
		return false;
	for (uint row = 0; row < kViewHeight / 2; ++row) {
		for (uint col = 0; col < kViewWidth / 2; ++col) {
			const byte tile = field.tile(layer, (camera & ~3u) + col * 2, row * 2);
			const bool mark = _fallVisible && col == kFallColumn && row == kFallRow;
			const uint pattern = (tile & kPatternMask) * 4 + (row & 1) * 2 + (col & 1);
			const byte *source = &data.map[kPatternStart + pattern * kPatternSize];
			for (uint line = 0; line < kTileHeight; ++line) {
				for (uint plane = 0; plane < PlanarScreen::kPlanes; ++plane) {
					for (uint half = 0; half < 2; ++half) {
						const uint index = _sharp ? half * kCharacterSize + plane * kTileHeight + line :
												   line * kRowBytes + plane * kPlaneStride + half;
						byte value = source[index];
						if (mark) {
							_underlay[half][line][plane] = value;
							value = data.map[kPatternStart + kFallPattern * kPatternSize + index];
						}
						const uint column = kLeft + col * 2 + half;
						const uint scan = kTop + row * kTileHeight + line;
						_screen.writePlane(plane, column, scan, value);
						if (_sharp && !mark && plane == PlanarScreen::kPlanes - 1) {
							const byte magenta = source[index - 2 * kTileHeight] & source[index - kTileHeight] & ~value;
							if (magenta)
								_screen.writeSpan(column, scan, magenta, PlanarScreen::kTileMagenta, ~magenta);
						}
					}
				}
			}
		}
	}
	return true;
}

void FieldView::clearMarkers() {
	_screen.clearRect(kMarkerLeft, kMarkerTop, kMarkerWidth, kMarkerRows);
}

void FieldView::drawMarkers(const SceneData &data, const Field &field, byte scene, byte layer) {
	clearMarkers();
	if (!scene || scene > kSceneCount)
		return;
	const uint table = _sharp ? kSharpMarkers : kPcMarkers;
	const uint picture = _sharp ? kSharpDoor : kPcDoor;
	if (table + scene > data.program.size() || picture + 16 > data.program.size() || !data.program[table + scene - 1])
		return;
	for (const Contact &entry : data.contacts) {
		if (entry.layer != layer)
			continue;
		for (uint i = 0; i < 16; ++i)
			_screen.writePlane(0, kMarkerLeft + entry.column + (i & 1), kMarkerTop + i / 2, data.program[picture + i]);
	}
	for (uint i = 0; i + 3 <= data.spawnPoints.size(); i += 3) {
		const byte *entry = &data.spawnPoints[i];
		if (entry[0] != layer)
			continue;
		for (uint x = 0; x < entry[2]; ++x)
			for (uint y = 0; y < 8; ++y)
				_screen.writePlane(0, kMarkerLeft + entry[1] + x, kMarkerTop + y, 0xff);
	}
	for (uint plane = 0; plane < ARRAYSIZE(field._markers); ++plane)
		for (uint column = 0; column < kMarkerWidth; ++column)
			for (uint line = 0; line < 4; ++line)
				_screen.writePlane(plane, kMarkerLeft + column, kMarkerTop + 8 + line, field._markers[plane][column]);
}

void FieldView::blend(uint x, uint y, const byte *source, byte flags) {
	if (_clock)
		_clock->blend(x, y);
	for (uint line = 0; line < PlanarScreen::kRowStep; ++line) {
		const uint scan = kTop + y * PlanarScreen::kRowStep + ((flags & kInverted) ? PlanarScreen::kRowStep - 1 - line : line);
		byte keep = ~(source[0] | source[1] | source[2]);
		if (flags & kMirror)
			keep = reverseBits(keep);
		for (uint plane = 0; plane < PlanarScreen::kPlanes; ++plane) {
			const byte color = (flags & kMirror) ? reverseBits(source[plane]) : source[plane];
			if (_fallVisible && x / 2 == kFallColumn && y / 2 == kFallRow) {
				byte &under = _underlay[x & 1][(scan - kTop) % kTileHeight][plane];
				under = (under & keep) | color;
			}
			_screen.writePlane(plane, kLeft + x, scan, color, keep);
		}
		source += PlanarScreen::kPlanes;
	}
}

void FieldView::drawActor(Actor &actor, uint camera) {
	if (actor.status == kInactive)
		return;
	const Frame *frame = actor.frame();
	actor.status = kOffscreen;
	if (!frame)
		return;
	const bool inverted = actor.flags & kInverted;
	const byte origin = inverted ? actor.line : kViewHeight - actor.line - frame->height;
	bool visible = origin < kViewHeight;
	if (!_sharp)
		visible = origin == 0 ? frame->height > 1 : origin < kViewHeight - 1 || origin + frame->height > 256;
	if (!visible || !inRange(camera, kViewWidth, actor.x, frame->width, _sharp ? 3 : 1))
		return;

	actor.status = 0;
	const byte top = inverted ? origin + actor.depth : origin - actor.depth;
	const byte *cell = frame->cells.data();
	for (uint row = 0; row < frame->height; ++row) {
		const byte y = top + (inverted ? frame->height - 1 - row : row);
		for (uint col = 0; col < frame->width; ++col) {
			const byte x = actor.x - camera + ((actor.flags & kMirror) ? frame->width - 1 - col : col);
			if (x < kViewWidth && y < kViewHeight && (byte)(x - actor.clipX) < actor.clipWidth &&
				(byte)(y - actor.clipY) < actor.clipHeight)
				blend(x, y, cell, actor.flags);
			cell += kPartBytes;
		}
	}
}

void FieldView::drawActors(Field &field, byte layer, uint camera) {
	Actor *order[kMarkerSlot] = {&field._actors[0]};
	uint count = 1;
	for (uint i = kFirstMonster; i < kMarkerSlot; ++i) {
		Actor &actor = field._actors[i];
		if (actor.status != kInactive && actor.layer == layer)
			order[count++] = &actor;
	}
	for (uint pass = 1; pass < count; ++pass)
		for (uint i = 1; i < count; ++i)
			if (order[i]->line >= order[i - 1]->line)
				SWAP(order[i], order[i - 1]);
	drawActor(field._actors[kMarkerSlot], camera);
	for (uint i = 0; i < count; ++i)
		drawActor(*order[i], camera);
}

} // namespace Scripts

} // namespace Labyrinth
