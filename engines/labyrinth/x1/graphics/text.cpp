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

#include "labyrinth/x1/graphics/text.h"
#include "labyrinth/x1/sound/draw_clock.h"

namespace Labyrinth {

namespace X1 {

byte Text::lineStart() const {
	return _state.scene == Scripts::kSceneCount ? _margin : 2;
}

void Text::paintGlyph(const byte *glyph, byte column, byte row, byte ink) {
	if (_sound)
		_sound->serviceSound(1);
	for (uint y = 0; y < 8; ++y) {
		for (uint x = 0; x < 2; ++x) {
			const byte bits = *glyph++;
			for (uint plane = 0; plane < Scripts::PlanarScreen::kPlanes; ++plane) {
				const bool set = ink & (1 << plane);
				const byte value = plane == 2 ? (set ? bits : 0) : (set ? 0xff : (byte)~bits);
				_screen.writePlane(plane, column + x, row * Scripts::PlanarScreen::kRowStep + y, value);
			}
		}
	}
}

} // namespace X1

} // namespace Labyrinth
