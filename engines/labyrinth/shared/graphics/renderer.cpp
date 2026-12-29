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

#include "labyrinth/shared/renderer.h"
#include "labyrinth/shared/game/wheel.h"
#include "labyrinth/shared/graphics/resident_video.h"

namespace Labyrinth {

enum {
	kTownRows = 15,
	kWheelRows = 3,
	kWheelTop = kScreenRows - kWheelRows
};

void Renderer::clearFrame(Bytes &pixels) {
	pixels.resize(kScreenWidth * kScreenHeight);
	memset(pixels.data(), 0, pixels.size());
}

void Renderer::drawRows(const Bytes &font, const byte *cells, const byte *colors, byte ink, uint top, uint count, Bytes &pixels) {
	for (uint row = 0; row < count; ++row) {
		for (uint col = 0; col < kViewColumns; ++col) {
			const uint cell = row * kScreenColumns + col;
			const byte color = colors ? colors[cell] : ink;
			const byte *glyph = font.data() + cells[cell] * kGlyphHeight;
			byte *first = pixels.data() + (top + row) * kGlyphHeight * kScreenWidth + kViewLeft + col * 8;
			for (uint y = 0; y < kGlyphHeight; ++y) {
				byte *dest = first + y * kScreenWidth;
				for (uint bit = 0; bit < 8; ++bit)
					dest[bit] = glyph[y] & (0x80 >> bit) ? color : 0;
			}
		}
	}
}

bool Renderer::renderCard(Bytes &pixels) const {
	const Bytes &bank = _video.sceneState.image().bank;
	if (bank.size() < kCharsetSize)
		return false;
	byte inks[kScreenCells];
	for (uint i = 0; i < kScreenCells; ++i)
		inks[i] = _video.cellColors[i] & 15;
	clearFrame(pixels);
	drawRows(bank, _video.screen, inks, 0, 0, kScreenRows, pixels);
	return true;
}

void Renderer::renderWheelRows(const Bytes &bank, const byte *cells, const byte *colors, Bytes &pixels) {
	if (bank.size() >= kCharsetSize && pixels.size() == kScreenWidth * kScreenHeight)
		drawRows(bank, cells, colors, 0, kWheelTop, kWheelRows, pixels);
}

void Renderer::drawWheel(const WordWheels *wheel, Bytes &pixels) const {
	if (wheel)
		renderWheelRows(_video.sceneState.image().bank, wheel->cells(), wheel->colors(), pixels);
}

bool Renderer::renderTown(const WordWheels *wheel, Bytes &pixels) const {
	const Bytes &bank = _video.sceneState.image().bank;
	if (bank.size() < kCharsetSize)
		return false;
	clearFrame(pixels);
	const uint top = kPlayfieldTop / kGlyphHeight;
	const uint start = top * kScreenColumns;
	drawRows(bank, _video.screen + start, _video.cellColors + start, 0, top, kTownRows, pixels);
	drawWheel(wheel, pixels);
	return true;
}

bool Renderer::drawPlayfield(Bytes &pixels) const {
	const Bytes &bank = _video.sceneState.image().bank;
	if (bank.size() < kCharsetSize)
		return false;
	clearFrame(pixels);
	const byte paper = _video.playfieldInk();
	const bool full = _video.sceneState.image().fullTileColors;
	const uint fine = full ? 0 : _video.playfieldInset();
	const uint first = full ? 0 : kViewLeft;
	const uint last = full ? uint(kScreenWidth) : uint(kViewRight);
	for (uint y = 0; y < SpritePixels::kHeight; ++y) {
		for (uint x = first; x < last; ++x) {
			const uint dot = x - fine;
			const uint cell = (kPlayfieldTop / kGlyphHeight + y / kGlyphHeight) * kScreenColumns + dot / 8;
			const uint glyph = _video.screen[cell] * kGlyphHeight + y % kGlyphHeight;
			if (glyph >= ResidentVideo::kGlyphBytes)
				return false;
			const byte bits = _video.videoRam[glyph];
			const byte color = _video.cellColors[cell];
			byte ink;
			if ((color & 8) || _video.sceneState.image().fullTileColors) {
				const byte fourth = _video.sceneState.image().fullTileColors ? color : byte(color & 7);
				const byte inks[] = {paper, _video.textColors[0], _video.textColors[1], fourth};
				ink = inks[(bits >> (6 - (dot & 6))) & 3];
			} else {
				ink = (bits & (0x80 >> (dot & 7))) ? color : paper;
			}
			pixels[(kPlayfieldTop + y) * kScreenWidth + x] = ink;
		}
	}
	drawRows(bank, _video.screen, _video.cellColors, 0, 0, kPlayfieldTop / kGlyphHeight, pixels);
	return true;
}

bool Renderer::renderRoom(const WordWheels *wheel, Bytes &pixels) const {
	const auto &ram = _video.sceneState.workRam;
	const bool hidden = !(ram[SceneState::kSceneSetup] & 0x80) && (ram[SceneState::kPlayfieldHidden] & 0x80);
	if (!(hidden ? renderCard(pixels) : drawPlayfield(pixels)))
		return false;
	if (!_video.sceneState.image().appleRules)
		drawActors(pixels);
	drawWheel(wheel, pixels);
	return true;
}

} // namespace Labyrinth
