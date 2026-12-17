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

#include "labyrinth/graphics/c64/renderer.h"

#include "common/system.h"

#include "engines/util.h"

#include "graphics/paletteman.h"

namespace Labyrinth {

namespace {

static const byte kC64Palette[] = {
	0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0x8b, 0x3e, 0x42, 0x7c, 0xd3, 0xcd,
	0x97, 0x46, 0xa0, 0x5c, 0xb2, 0x54, 0x3c, 0x39, 0xa9, 0xe3, 0xe7, 0x6e,
	0x94, 0x57, 0x31, 0x59, 0x3c, 0x07, 0xcd, 0x77, 0x7c, 0x50, 0x50, 0x50,
	0x83, 0x83, 0x83, 0xaf, 0xf8, 0xa6, 0x7f, 0x7d, 0xf4, 0xba, 0xba, 0xba};

} // namespace

void C64Renderer::setupScreen(OSystem &system) {
	initGraphics(kScreenWidth, kScreenHeight);
	setPalette(system);
}

void C64Renderer::setPalette(OSystem &system) {
	system.getPaletteManager()->setPalette(kC64Palette, 0, ARRAYSIZE(kC64Palette) / 3);
}

void C64Renderer::copyToScreen(OSystem &system, const Bytes &pixels) {
	assert(pixels.size() == kScreenWidth * kScreenHeight);
	system.copyRectToScreen(pixels.data(), kScreenWidth, 0, 0, kScreenWidth, kScreenHeight);
}

} // namespace Labyrinth
