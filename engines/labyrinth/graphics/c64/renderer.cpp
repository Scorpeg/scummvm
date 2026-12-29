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

#include "common/endian.h"
#include "common/util.h"

#include "labyrinth/shared/game/wheel.h"
#include "labyrinth/graphics/c64/resident_video.h"

namespace Labyrinth {

namespace {

enum {
	kPublisherBase = 0x5c00,
	kPublisherScreen = 0x400,
	kPublisherBitmap = 0x2000,
	kLogoSpritePointers = 0x4ccd,
	kLogoVicBank = 0x4000,
	kSpriteDataSize = 63,
	kSpriteCount = 8,
	kStartupTopInset = 3,
	kSparkleTop = 35,
	kSparkleLeft = 295,
	kVicScreenX = 24,
	kViewLeft = 7,
	kViewColumns = 38,
	kViewRight = kViewLeft + kViewColumns * 8,
	kSpritePairs = 12,
	kVicBank = 0xc000,
	kRowHeight = 21,
	kBottomRow = 13,
	kTownRows = 15,
	kWheelRows = 3,
	kWheelTop = kScreenRows - kWheelRows
};

static const byte kLogoColors[] = {kLogoGroundColor, 0, 7, 1};

static const byte kLogoSpriteColors[] = {0, 11, 12, 1};

static const byte kTitleColors[] = {0, 8, 9, 7};

void clearFrame(Bytes &pixels) {
	pixels.resize(kScreenWidth * kScreenHeight);
	memset(pixels.data(), 0, pixels.size());
}

void drawRows(const Bytes &font, const byte *cells, const byte *colors, byte ink, uint top, uint count, Bytes &pixels) {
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

} // namespace

bool C64Renderer::renderPublisher(const Bytes &prg, Bytes &pixels) {
	if (prg.size() != kPrgHeaderSize + kPublisherScreen + kPublisherBitmap ||
		READ_LE_UINT16(prg.data()) != kPublisherBase)
		return false;

	const byte *screen = prg.data() + kPrgHeaderSize;
	const byte *bitmap = screen + kPublisherScreen;
	pixels.resize(kScreenWidth * kScreenHeight);
	for (uint cell = 0; cell < kScreenCells; ++cell) {
		const byte ink = screen[cell] >> 4;
		const byte paper = screen[cell] & 15;
		const uint x = (cell % kScreenColumns) * 8;
		const uint y = (cell / kScreenColumns) * kGlyphHeight;
		for (uint row = 0; row < kGlyphHeight; ++row) {
			const byte bits = *bitmap++;
			byte *dest = pixels.data() + (y + row) * kScreenWidth + x;
			for (uint bit = 0; bit < 8; ++bit)
				dest[bit] = (bits & (0x80 >> bit)) ? ink : paper;
		}
	}
	return true;
}

bool C64Renderer::renderLogoBitmap(const Bytes &bitmap, Bytes &pixels) {
	pixels.clear();
	if (bitmap.size() != kLogoBitmapSize)
		return false;
	pixels.resize(kScreenWidth * kScreenHeight, kLogoGroundColor);

	for (uint y = kStartupTopInset; y < kScreenHeight; ++y) {
		for (uint col = 0; col < kScreenColumns; ++col) {
			const byte packed = bitmap[((y / 8) * kScreenColumns + col) * 8 + y % 8];
			for (uint pair = 0; pair < 4; ++pair) {
				const byte color = kLogoColors[(packed >> (6 - 2 * pair)) & 3];
				const uint dest = (y - kStartupTopInset) * kScreenWidth + col * 8 + pair * 2;
				pixels[dest] = color;
				pixels[dest + 1] = color;
			}
		}
	}
	return true;
}

bool C64Renderer::overlayLogoSprite(const Bytes &prg, byte sprite, Bytes &pixels) {
	const uint pointers = kPrgHeaderSize + kLogoSpritePointers - kLogoBase;
	if (pixels.size() != kScreenWidth * kScreenHeight || sprite >= kSpriteCount ||
		prg.size() < pointers + kSpriteCount || READ_LE_UINT16(prg.data()) != kLogoBase)
		return false;
	const uint address = kLogoVicBank + prg[pointers + sprite] * kSpriteBlockSize;
	if (address < kLogoBase)
		return false;
	const uint source = kPrgHeaderSize + address - kLogoBase;
	if (source + kSpriteDataSize > prg.size())
		return false;
	for (uint y = 0; y < kRowHeight; ++y) {
		for (uint x = 0; x < kSpritePairs; ++x) {
			const byte bits = prg[source + y * kSpriteRowBytes + x / 4];
			const byte value = (bits >> (6 - 2 * (x % 4))) & 3;
			if (value) {
				const uint dest = (y + kSparkleTop) * kScreenWidth + kSparkleLeft + x * 2;
				pixels[dest] = kLogoSpriteColors[value];
				pixels[dest + 1] = kLogoSpriteColors[value];
			}
		}
	}
	return true;
}

bool C64Renderer::renderTitle(const Bytes &screen, const Bytes &font, Bytes &pixels) {
	pixels.clear();
	if (screen.size() != kScreenCells || font.size() != kCharsetSize)
		return false;
	pixels.resize(kScreenWidth * kScreenHeight, 0);
	for (uint row = 0; row < kScreenRows; ++row) {
		for (uint col = 0; col < kScreenColumns; ++col) {
			const uint cell = row * kScreenColumns + col;
			for (uint y = row ? 0 : kStartupTopInset; y < 8; ++y) {
				const byte bits = font[screen[cell] * 8 + y];
				const uint dest = (row * 8 + y - kStartupTopInset) * kScreenWidth + col * 8;
				if (cell < kTitleMulticolorCells) {
					for (uint x = 0; x < 4; ++x) {
						const byte color = kTitleColors[(bits >> (6 - 2 * x)) & 3];
						pixels[dest + x * 2] = color;
						pixels[dest + x * 2 + 1] = color;
					}
				} else {
					for (uint x = 0; x < 8; ++x)
						pixels[dest + x] = (bits & (0x80 >> x)) ? 1 : 0;
				}
			}
		}
	}
	return true;
}

bool C64Renderer::renderSlots(const SlotRoster &roster, const Bytes &bank, Bytes &pixels) {
	byte cells[kScreenCells] = {};
	byte ink;
	if (bank.size() < kCharsetSize || !roster.compose(bank, cells, ink))
		return false;
	clearFrame(pixels);
	drawRows(bank, cells, nullptr, ink, 0, kScreenRows, pixels);
	return true;
}

bool C64Renderer::renderCard(Bytes &pixels) const {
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

void C64Renderer::renderWheelRows(const Bytes &bank, const byte *cells, const byte *colors, Bytes &pixels) {
	if (bank.size() >= kCharsetSize && pixels.size() == kScreenWidth * kScreenHeight)
		drawRows(bank, cells, colors, 0, kWheelTop, kWheelRows, pixels);
}

void C64Renderer::drawWheel(const WordWheels *wheel, Bytes &pixels) const {
	if (wheel)
		renderWheelRows(_video.sceneState.image().bank, wheel->cells(), wheel->colors(), pixels);
}

bool C64Renderer::renderTown(const WordWheels *wheel, Bytes &pixels) const {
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

bool C64Renderer::drawPlayfield(Bytes &pixels) const {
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

void C64Renderer::drawActors(Bytes &pixels) const {
	assert(pixels.size() == kScreenWidth * kScreenHeight);
	const bool full = _video.sceneState.image().fullTileColors;
	const int first = full ? 0 : kViewLeft;
	const int last = full ? int(kScreenWidth) : int(kViewRight);
	PublishedSprite sprites[kActorSpriteCount];
	_video.readSprites(sprites);
	for (int slot = kActorSpriteCount - 1; slot >= 0; --slot) {
		const PublishedSprite &sprite = sprites[slot];
		if (!sprite.visible)
			continue;
		const int left = int(sprite.x) - kVicScreenX;
		const int pairWidth = sprite.expanded ? 4 : 2;
		if (left >= last || left + int(kSpritePairs) * pairWidth <= first)
			continue;
		const byte inks[] = {0, _video.spriteColors[0], sprite.ink, _video.spriteColors[1]};
		uint band = kSpriteBands - 1, row = kBottomRow;
		for (uint y = 0; y < SpritePixels::kHeight; ++y) {
			if (y >= kRowHeight && (y - kRowHeight) % (kRowHeight - 1) == 0)
				--band;
			const byte pointer = sprite.pointers[band];
			const uint address = kVicBank + pointer * kSpriteBlockSize + row * kSpriteRowBytes;
			if (address >= ResidentVideo::kVideoRamBase) {
				const byte *bits = _video.videoRam + (address - ResidentVideo::kVideoRamBase);
				for (uint pair = 0; pair < kSpritePairs; ++pair) {
					const byte ink = (bits[pair / 4] >> (6 - 2 * (pair % 4))) & 3;
					if (ink) {
						const int x = left + pair * pairWidth;
						const uint line = (kPlayfieldTop + SpritePixels::kHeight - 1 - y) * kScreenWidth;
						for (int dot = MAX<int>(x, first); dot < MIN<int>(x + pairWidth, last); ++dot)
							pixels[line + dot] = inks[ink];
					}
				}
			}
			row = row ? row - 1 : kRowHeight - 1;
		}
	}
}

bool C64Renderer::renderRoom(const WordWheels *wheel, Bytes &pixels) const {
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
