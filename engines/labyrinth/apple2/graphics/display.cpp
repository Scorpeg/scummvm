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

#include "labyrinth/apple2/graphics/display.h"

#include "labyrinth/apple2/loaders/apple2.h"
#include "labyrinth/shared/graphics/resident_video.h"

namespace Labyrinth {

namespace {

enum {
	kInksPerCell = 4,
	kCellWidth = kScreenWidth / AppleDisplay::kColumns,
	kDelayBit = 0x80,
	kDataMask = 0x7f,
	kByteDots = 7,
	kPairDots = kByteDots * 2,
	kLastPattern = 0xc0,
	kLastMask = 0xf0,
	kTailMask = 0x70,
	kMiddleDot = 0x20,
	kColorBits = 4,
	kColorMask = 15
};

enum VideoInk {
	kBlack, kRed, kDarkBlue, kPurple, kDarkGreen, kGray, kBlue, kSky,
	kBrown, kOrange, kSilver, kPink, kGreen, kYellow, kAqua, kWhite,
	kHiresViolet, kHiresBlue, kHiresGreen, kHiresOrange
};

struct Color {
	byte red;
	byte green;
	byte blue;
};

const Color kColors[] = {
	{0, 0, 0}, {221, 0, 51}, {0, 0, 153}, {221, 34, 221},
	{0, 119, 34}, {85, 85, 85}, {34, 34, 255}, {102, 170, 255},
	{136, 85, 0}, {255, 102, 0}, {170, 170, 170}, {255, 153, 136},
	{17, 221, 0}, {255, 255, 0}, {68, 255, 153}, {255, 255, 255},
	{255, 0, 255}, {0, 127, 255}, {0, 255, 0}, {255, 127, 0}
};

void writeDot(byte *row, int x, const Color &color) {
	byte *pixel = row + x * AppleDisplay::kPixelBytes;
	pixel[0] = color.red;
	pixel[1] = color.green;
	pixel[2] = color.blue;
	pixel[3] = 255;
}

const Color kCompositeColors[] = {
	{0, 0, 0}, {208, 0, 48}, {0, 0, 128}, {255, 0, 255},
	{0, 128, 0}, {128, 128, 128}, {0, 0, 255}, {96, 160, 255},
	{128, 80, 0}, {255, 128, 0}, {192, 192, 192}, {255, 144, 128},
	{0, 255, 0}, {255, 255, 0}, {64, 255, 144}, {255, 255, 255}
};

const byte kArtifactInk[] = {
	0, 0, 0, 0, 8, 0, 0, 0, 1, 1, 5, 1, 9, 9, 13, 15,
	2, 2, 6, 6, 10, 10, 14, 14, 3, 3, 3, 3, 11, 11, 15, 15,
	0, 0, 4, 4, 12, 12, 12, 12, 5, 5, 5, 5, 9, 9, 13, 15,
	0, 2, 6, 6, 14, 10, 14, 14, 7, 7, 7, 7, 15, 15, 15, 15,
	0, 0, 0, 0, 8, 8, 8, 8, 1, 1, 5, 1, 9, 9, 13, 15,
	0, 2, 6, 6, 10, 10, 10, 10, 3, 3, 3, 3, 11, 11, 15, 15,
	0, 0, 4, 4, 12, 12, 12, 12, 1, 1, 5, 5, 9, 9, 13, 13,
	0, 2, 6, 6, 14, 10, 14, 14, 15, 15, 15, 7, 15, 15, 15, 15
};

void drawDoubleHires(const byte *main, const byte *aux, byte *row) {
	const uint contextDots = 3;
	uint bits = 0;
	uint count = contextDots;
	uint x = 0;
	for (uint col = 0; col <= AppleDisplay::kColumns; ++col) {
		if (col < AppleDisplay::kColumns) {
			bits |= (aux[col] & kDataMask) << count;
			bits |= (main[col] & kDataMask) << (count + kByteDots);
			count += kPairDots;
		} else {
			count += contextDots;
		}
		while (count >= kByteDots) {
			const uint phase = (x + 1) % kColorBits;
			const uint pattern = kArtifactInk[bits & kDataMask];
			const uint ink = ((pattern << phase) | (pattern >> (kColorBits - phase))) & kColorMask;
			writeDot(row, x++, kCompositeColors[ink]);
			bits >>= 1;
			--count;
		}
	}
}

struct ColorRun {
	int x;
	uint ink;
};

ColorRun hiresRun(const byte *line, uint col, uint bit, bool previous) {
	const byte value = line[col];
	const bool lit = value & (1 << bit);
	const bool delayed = value & kDelayBit;
	const int x = col * kPairDots + bit * 2 + delayed;
	if (col == AppleDisplay::kColumns - 1 && bit == kByteDots - 1 && (value & kLastMask) == kLastPattern)
		return {x, kBrown};
	if (!lit && !previous)
		return {x, kBlack};
	if (col && !bit) {
		const byte left = line[col - 1];
		if (!delayed && (left & kDelayBit)) {
			if (lit && (left & kTailMask) == kMiddleDot)
				return {x - 1, kGray};
			if (lit && previous)
				return {x - 1, col & 1 ? kAqua : kPink};
			return {x - 1, col & 1 ? kDarkBlue : kBrown};
		}
		if (delayed && !(left & kDelayBit) && !lit)
			return {x - 2, col & 1 ? kSky : kYellow};
	}
	if (lit && previous)
		return {x, kWhite};
	return {x, kHiresViolet + uint((x + (lit ? 0 : 2)) % kColorBits)};
}

void blendEdge(byte *row, int &x, uint left, uint right) {
	double weight = 0.5;
	if (left == kWhite && right != kBlack) {
		++x;
		weight = 0.1;
	} else if (left == kBlack && right != kWhite) {
		weight = 0.7;
	} else if (right == kWhite && left != kBlack) {
		--x;
		weight = 0.9;
	} else if (right == kBlack && left != kWhite) {
		weight = 0.7;
	} else if (left == kGray) {
		++x;
		weight = 0.1;
	} else if (right == kGray) {
		--x;
		weight = 0.9;
	}
	if (x >= AppleDisplay::kWidth) {
		++x;
		return;
	}
	const Color &a = kColors[left];
	const Color &b = kColors[right];
	auto mix = [weight](byte from, byte to) {
		return byte(from * (1 - weight) + to * weight + 0.5);
	};
	writeDot(row, x++, {mix(a.red, b.red), mix(a.green, b.green), mix(a.blue, b.blue)});
}

void drawHires(const byte *line, byte *row) {
	ColorRun runs[AppleDisplay::kColumns * kByteDots];
	uint count = 0;
	uint lastInk = kBlack;
	bool previous = false;
	for (uint col = 0; col < AppleDisplay::kColumns; ++col) {
		for (uint bit = 0; bit < kByteDots; ++bit) {
			const ColorRun run = hiresRun(line, col, bit, previous);
			previous = line[col] & (1 << bit);
			if (run.ink == lastInk)
				continue;
			lastInk = run.ink;
			while (count && runs[count - 1].x >= run.x)
				--count;
			if (!count || runs[count - 1].ink != run.ink)
				runs[count++] = run;
		}
	}
	int start = 0;
	for (uint i = 0; i <= count; ++i) {
		int end = i < count ? runs[i].x : AppleDisplay::kWidth;
		const uint ink = i ? runs[i - 1].ink : uint(kBlack);
		if (i && i < count)
			blendEdge(row, end, ink, runs[i].ink);
		const int stop = i && i < count ? end - 1 : end;
		for (int x = start; x < stop; ++x)
			writeDot(row, x, kColors[ink]);
		start = end;
	}
}

} // namespace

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

void AppleDisplay::fillRectangle(const AppleStartup &data, ApplePage &page, byte left, byte top, byte width, byte height, byte ink) {
	enum { kInkPhases = 4, kByteColumns = 2 * kColumns };
	for (uint x = 0; x < width; ++x) {
		const byte column = left + x;
		if (column >= kByteColumns)
			continue;
		Bytes &plane = column & 1 ? page.main : page.auxiliary;
		const uint phase = (column & 1) * 2 + ((column >> 1) & 1);
		const byte pattern = data.patterns[ink * kInkPhases + phase];
		for (uint y = 0; y < height; ++y) {
			const byte line = top + y;
			if (line < kLines)
				plane[lineOffset(line) + column / 2] = pattern;
		}
	}
}

void AppleDisplay::drawGlyph(const AppleStartup &data, ApplePage &page, byte glyph, uint col, uint row, byte ink, byte paper, bool inverse) {
	enum { kRows = 8, kPlane = 256 * kRows, kPhases = 4 };
	if (inverse)
		SWAP(ink, paper);
	for (uint line = 0; line < kRows; ++line) {
		const uint pos = lineOffset(row * kRows + line) + col;
		const uint offset = glyph * kRows + line;
		auto blend = [&](byte mask, uint phase) {
			return (mask & data.patterns[ink * kPhases + phase]) |
				   (~mask & data.patterns[paper * kPhases + phase]);
		};
		page.auxiliary[pos] = blend(data.font[offset], col & 1);
		page.main[pos] = blend(data.font[kPlane + offset], (col & 1) + 2);
	}
}

bool AppleDisplay::drawWheels(const AppleStartup &data, ApplePage &page, const byte *cells, const byte *colors) {
	enum {
		kTopRow = 21, kMiddleRow = 22, kCellCount = 3 * kColumns,
		kWheelPaper = 2, kWheelInk = 7, kPrefixPaper = 15, kPrefixColor = 1
	};
	if (data.font.size() != 4096 || data.patterns.size() != 64)
		return false;
	page.main.resize(kPageSize);
	page.auxiliary.resize(kPageSize);
	for (uint i = 0; i < kCellCount; ++i) {
		const uint row = kTopRow + i / kColumns;
		const bool selected = row == kMiddleRow;
		const byte ink = colors[i] == kPrefixColor && selected ? kPrefixPaper : kWheelInk;
		if (cells[i])
			drawGlyph(data, page, cells[i], i % kColumns, row, ink, kWheelPaper, selected);
		else
			drawGlyph(data, page, ' ', i % kColumns, row, 0, 0);
	}
	return true;
}

bool AppleDisplay::drawMapStrip(const AppleStartup &data, ApplePage &page, const ResidentVideo &video) {
	enum {
		kStripRow = 20, kStripInk = 5, kFirstLine = kStripRow * 8 + 3,
		kMarkerBits = 0x2a8c, kMarkerKeep = 0x2a92, kMarkerBase = 3,
		kByteIndex = 0x4800, kPhase = 0x48a0, kStripWidth = 140
	};
	const auto &strip = video.appleStrip;
	if (page.main.size() != kPageSize || page.auxiliary.size() != kPageSize)
		return false;
	if (!strip.visible) {
		for (uint line = kStripRow * 8; line < (kStripRow + 1) * 8; ++line) {
			memset(page.main.data() + lineOffset(line), 0, kColumns);
			memset(page.auxiliary.data() + lineOffset(line), 0, kColumns);
		}
		return true;
	}
	const Bytes &lb = data.resident;
	if (data.font.size() != 4096 || data.patterns.size() != 64 || lb.size() < kPhase + kStripWidth)
		return false;
	for (uint col = 0; col < kColumns; ++col)
		drawGlyph(data, page, strip.glyphs[col], col, kStripRow, kStripInk, 0);
	for (uint16 marker : strip.markers) {
		const uint half = marker >> 1;
		if (!half || half > 255)
			continue;
		const uint x = half - ((half + 4) >> 3);
		if (x >= kStripWidth)
			continue;
		const byte lane = lb[kByteIndex + x];
		const uint mask = kMarkerBase + lb[kPhase + x];
		if (lane >= kColumns * 2 || mask >= kMarkerBase * 2)
			return false;
		Bytes &plane = lane & 1 ? page.main : page.auxiliary;
		for (uint line = kFirstLine; line <= kFirstLine + 1; ++line) {
			const uint pos = lineOffset(line) + lane / 2;
			plane[pos] = (page.main[pos] & lb[kMarkerKeep + mask]) | lb[kMarkerBits + mask];
		}
	}
	return true;
}

bool AppleDisplay::drawPlayfield(const AppleStartup &data, const Bytes &frame, Bytes &pixels, const ResidentVideo *video) {
	ApplePage page;
	return buildPlayfield(data, frame, page, video) &&
		   (!video || drawMapStrip(data, page, *video)) &&
		   renderPage(page.main, page.auxiliary, pixels);
}

bool AppleDisplay::buildPlayfield(const AppleStartup &data, const Bytes &frame, ApplePage &page, const ResidentVideo *video) {
	if (frame.size() != kScreenWidth * kScreenHeight)
		return false;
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
	if (video) {
		enum {
			kActorBytes = 0x4800, kSplitColumns = 0x48a0, kKeepBits = 0x4940,
			kActorPalette = 0x339b, kInkMap = 0x4998,
			kActorHeight = 128, kActorWidth = 140
		};
		const Bytes &lb = data.resident;
		if (lb.size() < kInkMap + 16 || data.patterns.size() < 64)
			return false;
		for (uint i = 0; i < ARRAYSIZE(video->appleCells); ++i) {
			const auto &cell = video->appleCells[i];
			if (!cell.visible)
				continue;
			if (data.font.size() != 4096 || cell.ink >= 16 || cell.paper >= 16)
				return false;
			drawGlyph(data, page, cell.glyph, i % kColumns, ResidentVideo::kAppleTopRow + i / kColumns, cell.ink, cell.paper);
		}
		for (const AppleSpan &span : video->appleSpans) {
			if (span.column >= kActorWidth || span.kind >= AppleSpan::kKinds || span.color > 3)
				return false;
			const uint col = lb[kActorBytes + span.column];
			const bool split = lb[kSplitColumns + span.column] != 0;
			const byte lane = col & 3;
			byte ink = lb[kActorPalette + AppleSpan::kKinds * span.color + span.kind];
			if (span.color == AppleSpan::kVariableInk &&
				(span.kind == AppleSpan::kAvatar || span.kind == AppleSpan::kGuard || span.kind == AppleSpan::kItem))
				ink = lb[kInkMap + (span.ink & 15)];
			if (ink >= 16 || col + uint(split) >= 2 * kColumns)
				return false;
			for (uint half = 0; half <= uint(split); ++half) {
				const byte mask = lb[kKeepBits + 8 * split + 4 * half + lane];
				const byte bits = data.patterns[4 * ink + (((lane + half) & 1) << 1) + (((lane + half) >> 1) & 1)];
				const byte color = (mask ^ kDataMask) & bits;
				Bytes &plane = (col + half) & 1 ? page.main : page.auxiliary;
				const uint stop = span.end >= kActorHeight || span.end < span.first ? uint(kActorHeight) : uint(span.end);
				for (uint y = span.first; y < stop; ++y) {
					const uint line = kFieldTop + kActorHeight - 1 - y;
					byte &value = plane[lineOffset(line) + (col + half) / 2];
					value = (value & mask) | (span.accent && y + 1 == span.end ? 0 : color);
				}
			}
		}
	}
	return true;
}

bool AppleDisplay::renderPage(const Bytes &main, const Bytes &auxiliary, Bytes &pixels) {
	const bool dual = !auxiliary.empty();
	if (main.size() != kPageSize || (dual && auxiliary.size() != kPageSize))
		return false;

	pixels.resize(kPitch * kHeight);
	for (uint y = 0; y < kLines; ++y) {
		const uint offset = lineOffset(y);
		byte *row = &pixels[2 * y * kPitch];
		if (dual)
			drawDoubleHires(main.data() + offset, auxiliary.data() + offset, row);
		else
			drawHires(main.data() + offset, row);
		memcpy(row + kPitch, row, kPitch);
	}
	return true;
}

} // namespace Labyrinth
