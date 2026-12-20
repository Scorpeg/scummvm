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

#ifndef LABYRINTH_APPLE_SCREEN_H
#define LABYRINTH_APPLE_SCREEN_H

#include "labyrinth/resources.h"

namespace Labyrinth {

struct AppleStartup;
struct ResidentVideo;

struct ApplePage {
	Bytes main;
	Bytes auxiliary;
};

class AppleDisplay {
public:
	enum {
		kColumns = 40,
		kLines = 192,
		kFieldTop = 24,
		kPageSize = 8192,
		kWidth = kColumns * 14,
		kHeight = kLines * 2,
		kPixelBytes = 4,
		kPitch = kWidth * kPixelBytes
	};

	static bool drawPlayfield(const AppleStartup &data, const Bytes &frame, Bytes &pixels, const ResidentVideo *video = nullptr);
	static bool drawTitle(const AppleStartup &data, ApplePage &page);
	static bool drawSceneCard(const AppleStartup &data, byte scene, ApplePage &page);
	static bool drawSlots(const AppleStartup &data, ApplePage &page, int active = -1, bool writing = false);
	static bool renderPage(const Bytes &main, const Bytes &auxiliary, Bytes &pixels);

private:
	static bool packTileRow(const AppleStartup &data, const byte *inks, uint column, byte &aux, byte &main);
	static bool drawCard(const AppleStartup &data, const Bytes &source, uint start, uint end, ApplePage &page);
	static uint lineOffset(uint y);
};

} // namespace Labyrinth

#endif
