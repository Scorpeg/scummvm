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

#include "labyrinth/graphics/apple2/display.h"
#include "labyrinth/loaders/apple2.h"
#include "labyrinth/graphics/c64/resident_video.h"

namespace Labyrinth {

namespace {

enum {
	kInksPerCell = 4,
	kCellWidth = kScreenWidth / AppleDisplay::kColumns,
	kDelayBit = 0x80,
	kDataMask = 0x7f,
	kByteDots = 7,
	kPairDots = kByteDots * 2,
	kColorBits = 4,
	kColorMask = 15,
	kPhaseMask = 3,
	kLeadDots = 3
};

const byte kMonitorPalette[] = {
	0x00, 0x00, 0x00, 0x9d, 0x09, 0x66, 0x2a, 0x2a, 0xe5, 0xc7, 0x34, 0xff,
	0x00, 0x80, 0x00, 0x80, 0x80, 0x80, 0x0d, 0xa1, 0xff, 0xaa, 0xaa, 0xff,
	0x55, 0x55, 0x00, 0xf2, 0x5e, 0x00, 0xc0, 0xc0, 0xc0, 0xff, 0x89, 0xe5,
	0x38, 0xcb, 0x00, 0xd5, 0xd5, 0x1a, 0x62, 0xf6, 0x99, 0xff, 0xff, 0xff};

uint expandDots(byte value, uint last) {
	uint bits = 0;
	for (uint i = 0; i < kByteDots; ++i)
		if (value & (1 << i))
			bits |= 3 << (i * 2);
	return value & kDelayBit ? (bits << 1) | last : bits;
}

} // namespace

const byte *AppleDisplay::palette() {
	return kMonitorPalette;
}

uint AppleDisplay::lineOffset(uint y) {
	return (y & 7) * 1024 + ((y >> 3) & 7) * 128 + (y >> 6) * kColumns;
}

bool AppleDisplay::packTileRow(const AppleStartup &data, const byte *inks, uint column, byte &aux, byte &main) {
	byte fields[kInksPerCell];
	for (uint i = 0; i < kInksPerCell; ++i) {
		if (inks[i] >= data.inkOffsets.size())
			return false;
		const uint offset = data.inkOffsets[inks[i]] + (column & 1) + (i >= 2 ? 2 : 0);
		if (offset >= data.patterns.size())
			return false;
		fields[i] = data.patterns[offset];
	}
	aux = (fields[0] & 0x8f) | (fields[1] & 0xf0);
	main = (fields[2] & 0x9f) | (fields[3] & 0xe0);
	return true;
}

bool AppleDisplay::drawPlayfield(const AppleStartup &data, const Bytes &frame, Bytes &pixels) {
	if (frame.size() != kScreenWidth * kScreenHeight)
		return false;
	ApplePage page;
	page.main.resize(kPageSize);
	page.auxiliary.resize(kPageSize);
	for (uint y = kPlayfieldTop; y < kPlayfieldTop + SpritePixels::kHeight; ++y) {
		const uint start = lineOffset(kFieldTop + y - kPlayfieldTop);
		const byte *row = frame.data() + y * kScreenWidth;
		for (uint col = 0; col < kColumns; ++col) {
			byte inks[kInksPerCell];
			for (uint i = 0; i < kInksPerCell; ++i)
				inks[i] = row[col * kCellWidth + i * (kCellWidth / kInksPerCell)];
			if (!packTileRow(data, inks, col, page.auxiliary[start + col], page.main[start + col]))
				return false;
		}
	}
	return renderPage(page.main, page.auxiliary, pixels);
}

bool AppleDisplay::renderPage(const Bytes &main, const Bytes &auxiliary, Bytes &pixels) {
	const bool dual = !auxiliary.empty();
	if (main.size() != kPageSize || (dual && auxiliary.size() != kPageSize))
		return false;

	pixels.resize(kWidth * kHeight);
	for (uint y = 0; y < kLines; ++y) {
		const uint offset = lineOffset(y);
		byte *row = &pixels[2 * y * kWidth];
		uint last = 0;
		uint window = 0;
		for (uint col = 0; col <= kColumns; ++col) {
			uint bits = 0;
			if (col < kColumns) {
				const byte value = main[offset + col];
				if (dual)
					bits = (auxiliary[offset + col] & kDataMask) | ((value & kDataMask) << kByteDots);
				else
					bits = expandDots(value, last);
				last = (bits >> (kPairDots - 1)) & 1;
			}
			const uint count = col == kColumns ? kLeadDots : kPairDots;
			for (uint i = 0; i < count; ++i) {
				const uint dot = col * kPairDots + i;
				window = (window >> 1) | ((bits & 1) << (kColorBits + 1));
				bits >>= 1;
				if (dot >= kLeadDots) {
					const uint phase = (dual ? dot : dot + kPhaseMask) & kPhaseMask;
					const uint color = window & kColorMask;
					row[dot - kLeadDots] = ((color << phase) | (color >> (kColorBits - phase))) & kColorMask;
				}
			}
		}
		memcpy(row + kWidth, row, kWidth);
	}
	return true;
}

} // namespace Labyrinth
