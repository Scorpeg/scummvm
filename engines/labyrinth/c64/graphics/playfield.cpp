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

#include "labyrinth/c64/graphics/playfield.h"

namespace Labyrinth {

bool composePlayfield(const Bytes &map, const Bytes &blocks, const Bytes &characters, Bytes &pixels) {
	pixels.clear();
	if (map.size() != kMapSize || blocks.size() % 256 || characters.size() % 8)
		return false;
	pixels.resize(kScreenWidth * 128);
	for (uint row = 0; row < 16; ++row) {
		uint band = 0;
		if (row >= 14)
			band = 3;
		else if (row >= 12)
			band = 2;
		else if (row >= 2)
			band = 1;
		byte color = map[kBandColors + band] & 15;
		for (uint col = 0; col < kScreenColumns; ++col) {
			uint tile = map[col / 16] & 15;
			uint blockOffset = tile * 256 + row * 16 + col % 16;
			if (blockOffset >= blocks.size() || (uint)blocks[blockOffset] * 8 + 7 >= characters.size()) {
				pixels.clear();
				return false;
			}
			uint glyph = blocks[blockOffset];
			for (uint y = 0; y < 8; ++y) {
				byte bits = characters[glyph * 8 + y];
				for (uint x = 0; x < 8; ++x) {
					byte pixel;
					if (color & 8) {
						byte value = (bits >> (6 - (x / 2) * 2)) & 3;
						const byte colors[] = {0, (byte)(map[kMulticolorOne] & 15), (byte)(map[kMulticolorTwo] & 15), (byte)(color & 7)};
						pixel = colors[value];
					} else {
						pixel = (bits & (0x80 >> x)) ? color : 0;
					}
					pixels[(row * 8 + y) * kScreenWidth + col * 8 + x] = pixel;
				}
			}
		}
	}
	return true;
}

} // namespace Labyrinth
