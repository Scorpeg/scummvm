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
	0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0x96, 0x28, 0x2e, 0x5b, 0xd6, 0xce,
	0x9f, 0x2d, 0xad, 0x41, 0xb9, 0x36, 0x27, 0x24, 0xc4, 0xef, 0xf3, 0x47,
	0x9f, 0x48, 0x15, 0x5e, 0x35, 0x00, 0xda, 0x5f, 0x66, 0x47, 0x47, 0x47,
	0x78, 0x78, 0x78, 0x91, 0xff, 0x84, 0x68, 0x64, 0xff, 0xae, 0xae, 0xae};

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
