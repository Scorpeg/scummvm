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

#include "labyrinth/resources.h"

#include "common/archive.h"
#include "common/endian.h"
#include "common/file.h"
#include "common/formats/c64_disk_image.h"
#include "common/fs.h"
#include "common/path.h"
#include "common/stream.h"

#include "labyrinth/resident_video.h"
#include "labyrinth/state.h"
#include "labyrinth/text.h"

#include <cstring>

namespace Labyrinth {

namespace {

enum RunTag {
	kExplicitRun = 0x40,
	kTableRun = 0x80,
	kLongCountMask = 0x3f,
	kTableCountMask = 0x1f
};

enum ScreenData {
	kPublisherBase = 0x5c00,
	kPublisherScreen = 0x400,
	kPublisherBitmap = 0x2000,
	kTitleBase = 0x5000,
	kLogoFillValues = 0x4cd5,
	kLogoBitmapStream = 0x4d31,
	kLogoSpritePointers = 0x4ccd,
	kLogoVicBank = 0x4000,
	kSpriteBlockSize = 64,
	kSpriteDataSize = 63,
	kSpriteCount = 8,
	kTitleFillOffset = 0x121,
	kTitleScreenOffset = 0x17d,
	kTitleFontOffset = 0x2d8,
	kSlotCard = 0xbd20,
	kSlotNames = 0x640d,
	kSlotSides = 0x642b,
	kSlotsFileAddress = 0x1000,
	kCardHeaderSize = 2,
	kCardMarginMask = 31,
	kCardMaxMargin = 20,
	kCardPointersHigh = 0x6c02,
	kCardPointersLow = 0x6c3f,
	kCardTextOrigin = 0xcd69,
	kCardScreenBase = 0xcc00,
	kEncryptedSize = 0x2500
};

enum ScreenDecodeCycles {
	kStartLiteralRun = 20,
	kStartExplicitRun = 30,
	kStartTableRun = 50,
	kContinueTitleRun = 8,
	kContinueLogoRun = 9,
	kEmitLiteralByte = 29,
	kEmitRepeatedByte = 30,
	kFetchStreamByte = 27,
	kCarryStreamPointer = 4
};

enum {
	kCardTopRow = 4,
	kCardRows = 15,
	kCardRightCol = 37,
	kCardRuleGlyph = 10
};

enum {
	kTextSource = 0x10,
	kTextLine = 0x99,
	kTextInk = 0x341,
	kMargin = 0x342,
	kLineEnd = 0x6748,
	kTextMode = 0x6995,
	kRows = 0x6996,
	kColumn = 0x6997
};

enum {
	kMessageCard = 0x6994,
	kActorX = 0x34,
	kActorHighX = 0x38,
	kNpcGap = 0x349
};

enum {
	kScroll = 0x62,
	kBands = 0x6998,
	kTextPointer = 0x99
};

enum {
	kRoomSlots = 0x3d,
	kSlotRecord = 0x65a0,
	kSlotVerb = 0x65bb,
	kFirstName = 0x65e8,
	kNameStride = 20,
	kHighlightStart = 0x196,
	kHighlightWidth = 17,
	kHighlightInk = 3
};

enum {
	kWrongTerrain = 0x0d49
};

enum {
	kNearEdge = 0x0d5f,
	kMiddleBand = 0x0d77
};

enum {
	kSpriteRestore = 0x0927
};

enum {
	kCustomCard = 0x3d
};

enum {
	kNoPenalty = 0x0eba,
	kPenaltyCard = 0x35
};

enum {
	kFrameTicks = 0xdc
};

enum {
	kCardInk = 0x6993,
	kCardNumber = 0x6994,
	kFieldInk = 0x2dd,
	kIndent = 0x342,
	kLineBias = 0x79,
	kBankMirror = 0x61,
	kCpuBank = 1,
	kRamBank = 0x24,
	kGameBank = 0x25
};

static const uint kStartupTopInset = 3;

static const uint16 kSlotNameFields[kSlotCount] = {0xbd4e, 0xbd6f, 0xbd90};

static const byte kRunFills[] = {0, 0x55, 0xaa, 0xff};

static const byte kLogoColors[] = {kLogoGroundColor, 0, 7, 1};

static const byte kLogoSpriteColors[] = {0, 11, 12, 1};

static const byte kTitleColors[] = {0, 8, 9, 7};

struct BorderCell {
	byte glyph, row, col;
};

static const BorderCell kCorners[] = {
	{0, 0, 0},
	{0, 0, 1},
	{0, 1, 0},
	{0, 0, 37},
	{0, 0, 36},
	{0, 1, 37},
	{0, 14, 0},
	{0, 14, 1},
	{0, 13, 0},
	{0, 14, 37},
	{0, 14, 36},
	{0, 13, 37},
};

static const BorderCell kOrnaments[] = {
	{9, 2, 2},
	{9, 2, 35},
	{9, 12, 2},
	{9, 12, 35},
	{10, 1, 2},
	{10, 1, 35},
	{10, 13, 2},
	{10, 13, 35},
	{10, 2, 1},
	{10, 2, 36},
	{10, 12, 1},
	{10, 12, 36},
	{11, 0, 2},
	{11, 1, 1},
	{11, 2, 0},
	{11, 1, 34},
	{11, 11, 1},
	{11, 11, 35},
	{11, 12, 34},
	{12, 1, 3},
	{12, 0, 35},
	{12, 1, 36},
	{12, 2, 37},
	{12, 11, 2},
	{12, 12, 3},
	{12, 11, 36},
	{13, 3, 1},
	{13, 2, 34},
	{13, 3, 35},
	{13, 12, 0},
	{13, 13, 1},
	{13, 14, 2},
	{13, 13, 34},
	{14, 2, 3},
	{14, 3, 2},
	{14, 3, 36},
	{14, 13, 3},
	{14, 12, 37},
	{14, 13, 36},
	{14, 14, 35},
};

} // namespace

Disk::~Disk() { delete _archive; }
bool Disk::open(const Common::Path &path) {
	delete _archive;
	_archive = nullptr;
	Common::File file;
	if (!file.open(path) && !file.open(Common::FSNode(path)))
		return false;
	_archive = Common::makeC64DiskImage(file);
	return _archive != nullptr;
}

bool Disk::readFile(const char *name, Bytes &output) const {
	output.clear();
	if (!_archive)
		return false;
	Common::SeekableReadStream *stream = _archive->createReadStreamForMember(Common::Path(name));
	if (!stream)
		return false;
	output.resize(stream->size());
	bool ok = stream->read(output.data(), output.size()) == output.size();
	delete stream;
	if (!ok)
		output.clear();
	return ok;
}

bool decompressResource(const Bytes &prg, Bytes &out) {
	out.clear();
	if (prg.size() < 6)
		return false;
	uint packed = prg[2] | (prg[3] << 8), unpacked = prg[4] | (prg[5] << 8);
	if (packed != prg.size() - 2)
		return false;
	uint pos = 6;
	while (out.size() < unpacked) {
		if (pos >= prg.size()) {
			out.clear();
			return false;
		}
		byte tag = prg[pos++];
		uint count = tag < kTableRun ? (tag & kLongCountMask) + 1 : (tag & kTableCountMask) + 1;
		if (count > unpacked - out.size()) {
			out.clear();
			return false;
		}
		if (tag < kExplicitRun) {
			if (count > prg.size() - pos) {
				out.clear();
				return false;
			}
			for (uint i = 0; i < count; ++i)
				out.push_back(prg[pos++]);
		} else {
			if (tag < kTableRun && pos >= prg.size()) {
				out.clear();
				return false;
			}
			byte value = tag < kTableRun ? prg[pos++] : kRunFills[(tag >> 5) & 3];
			for (uint i = 0; i < count; ++i)
				out.push_back(value);
		}
	}
	if (pos != prg.size()) {
		out.clear();
		return false;
	}
	return true;
}

static bool unpackScreen(const Bytes &prg, uint pos, uint table, uint size, Bytes &out, uint32 *readCycles, uint continueCycles) {
	const uint streamStart = pos;
	uint32 cycles = 0;
	out.clear();
	if (prg.size() <= pos || prg.size() < table + 4)
		return false;
	while (out.size() < size) {
		if (pos >= prg.size()) {
			out.clear();
			return false;
		}
		byte tag = prg[pos++];
		uint count = (tag < kTableRun ? tag & kLongCountMask : tag & kTableCountMask) + 1;
		if (count > size - out.size())
			count = size - out.size();
		if (readCycles) {
			const uint repeatCycles = tag < kTableRun ? kStartExplicitRun : kStartTableRun;
			const uint startCycles = tag < kExplicitRun ? uint(kStartLiteralRun) : repeatCycles;
			const uint emitCycles = tag < kExplicitRun ? kEmitLiteralByte : kEmitRepeatedByte;
			cycles += startCycles + (count - 1) * continueCycles + count * emitCycles;
		}
		if (tag < kExplicitRun) {
			if (count > prg.size() - pos) {
				out.clear();
				return false;
			}
			while (count--)
				out.push_back(prg[pos++]);
		} else {
			if (tag < kTableRun && pos >= prg.size()) {
				out.clear();
				return false;
			}
			const byte value = tag < kTableRun ? prg[pos++] : prg[table + ((tag >> 5) & 3)];
			while (count--)
				out.push_back(value);
		}
	}
	if (readCycles) {
		const uint consumed = pos - streamStart;
		const uint pageCrossings = ((streamStart - kPrgHeaderSize) % 256 + consumed) / 256;
		*readCycles = cycles + consumed * kFetchStreamByte + pageCrossings * kCarryStreamPointer;
	}
	return true;
}

bool decodeLogoBitmap(const Bytes &prg, Bytes &out, uint32 *readCycles) {
	return unpackScreen(prg, kPrgHeaderSize + kLogoBitmapStream - kLogoBase,
						kPrgHeaderSize + kLogoFillValues - kLogoBase, kLogoBitmapSize, out, readCycles, kContinueLogoRun);
}

bool renderPublisher(const Bytes &prg, Bytes &pixels) {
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

bool renderLogoBitmap(const Bytes &bitmap, Bytes &pixels) {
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

bool overlayLogoSprite(const Bytes &prg, byte sprite, Bytes &pixels) {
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
	for (uint y = 0; y < 21; ++y) {
		for (uint x = 0; x < 12; ++x) {
			const byte bits = prg[source + y * 3 + x / 4];
			const byte value = (bits >> (6 - 2 * (x % 4))) & 3;
			if (value) {
				const uint dest = (y + 35) * kScreenWidth + 295 + x * 2;
				pixels[dest] = kLogoSpriteColors[value];
				pixels[dest + 1] = kLogoSpriteColors[value];
			}
		}
	}
	return true;
}

bool decodeTitle(const Bytes &prg, Bytes &screen, Bytes &font, uint32 *readCycles) {
	uint32 screenCycles = 0, fontCycles = 0;
	screen.clear();
	font.clear();
	if (prg.size() < kPrgHeaderSize || READ_LE_UINT16(prg.data()) != kTitleBase ||
		!unpackScreen(prg, kPrgHeaderSize + kTitleScreenOffset, kPrgHeaderSize + kTitleFillOffset, kScreenCells, screen, readCycles ? &screenCycles : nullptr, kContinueTitleRun) ||
		!unpackScreen(prg, kPrgHeaderSize + kTitleFontOffset, kPrgHeaderSize + kTitleFillOffset, kCharsetSize, font, readCycles ? &fontCycles : nullptr, kContinueTitleRun)) {
		screen.clear();
		font.clear();
		return false;
	}
	if (readCycles)
		*readCycles = screenCycles + fontCycles;
	return true;
}

bool renderTitle(const Bytes &screen, const Bytes &font, Bytes &pixels) {
	pixels.clear();
	if (screen.size() != kScreenCells || font.size() != kCharsetSize)
		return false;
	pixels.resize(kScreenWidth * kScreenHeight);
	for (uint row = 0; row < 25; ++row) {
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

static void clearCardCells(byte *cells) {
	byte *top = cells + kCardTopRow * kScreenColumns;
	memset(top, ' ', kCardRows * kScreenColumns);
	memset(top + kCardRows * kScreenColumns, 0, 3 * kScreenColumns);
}

static void drawTextBorder(byte *cells) {
	byte *top = cells + kCardTopRow * kScreenColumns;
	byte *bottom = top + (kCardRows - 1) * kScreenColumns;
	for (int col = 35; col >= 2; --col)
		top[col] = bottom[col] = kCardRuleGlyph;
	for (const auto &cell : kCorners)
		top[cell.row * kScreenColumns + cell.col] = cell.glyph;
	for (uint row = 3; row <= 12; ++row)
		top[row * kScreenColumns] = 9;
	for (uint row = 3; row <= 11; ++row)
		top[row * kScreenColumns + kCardRightCol] = 9;
	for (const auto &cell : kOrnaments)
		top[cell.row * kScreenColumns + cell.col] = cell.glyph;
}

static bool renderCard(const Bytes &bank, const byte *cells, byte color, Bytes &pixels, const byte *inks = nullptr) {
	pixels.clear();
	pixels.resize(kScreenWidth * kScreenHeight);
	for (uint i = 0; i < pixels.size(); ++i)
		pixels[i] = 0;
	for (uint py = 0; py < kScreenHeight; ++py) {
		for (uint px = 7; px < 311; ++px) {
			const uint cx = px - 7;
			const uint cell = (py / 8) * kScreenColumns + cx / 8;
			const byte chr = cells[cell];
			const byte bits = bank[chr * 8 + py % 8];
			pixels[py * kScreenWidth + px] = (bits & (0x80 >> (cx % 8))) ? (inks ? inks[cell] & 15 : color) : 0;
		}
	}
	return true;
}

bool SlotRoster::open(const Bytes &resident, const Bytes &slots) {
	if (resident.size() < kSlotSides - kResidentBase + kSlotCount ||
		slots.size() < uint(kPrgHeaderSize + kSlotNameFields[kSlotCount - 1] - kSlotsLoadBase + kSlotNameLimit) ||
		READ_LE_UINT16(slots.data()) != kSlotsFileAddress)
		return false;
	_card = slots;
	memcpy(_names, resident.data() + kSlotNames - kResidentBase, sizeof(_names));
	memcpy(_sides, resident.data() + kSlotSides - kResidentBase, sizeof(_sides));
	return true;
}

void SlotRoster::setSlot(byte slot, const GameState &state) {
	assert(slot < kSlotCount && !_card.empty());
	byte *field = _card.data() + (kPrgHeaderSize + kSlotNameFields[slot] - kSlotsLoadBase);
	for (byte i = 0; i < kSlotNameLimit; ++i)
		_names[slot][i] = state.nameByte(i);
	for (byte i = 0; i < kSlotNameLimit && _names[slot][i]; ++i)
		field[i] = _names[slot][i];
	_sides[slot] = state.get(kItemCounts) ? 2 : 1;
}

struct CardCursor {
	uint16 line = kCardTextOrigin;
	byte indent = 0, rows = 0;
	bool scrolling = true;

	void nextLine(byte *cells) {
		if (rows == kCardRows - 1) {
			if (scrolling) {
				byte *top = cells + kCardTopRow * kScreenColumns;
				const uint length = (kCardRows - 1) * kScreenColumns;
				memmove(top, top + kScreenColumns, length);
				memset(top + length, ' ', kCardRightCol + 1);
			}
			return;
		}
		line += kScreenColumns;
		if (scrolling)
			++rows;
	}
};

static bool paintCardRecord(const Bytes &bank, const Bytes &source, uint header, byte *cells, byte &color,
							CardCursor &cursor, byte *inks = nullptr, byte maxMargin = kCardMaxMargin) {
	if (header >= source.size() || source.size() - header < kCardHeaderSize)
		return false;
	if (source[header + 1])
		color = source[header + 1];
	const byte margin = MIN<uint>(source[header] & kCardMarginMask, maxMargin);
	Common::String text;
	if (!decodeTextAtOffset(bank, source, header + kCardHeaderSize, text, color))
		return false;
	cursor.indent = margin;
	byte col = margin;
	for (uint i = 0; i < text.size(); ++i) {
		const byte code = text[i];
		if (code == kTextRowUp) {
			cursor.line = (cursor.line & kHighByteMask) | byte(cursor.line - kScreenColumns);
			if (cursor.scrolling)
				--cursor.rows;
		} else if (code == kTextLineEnd) {
			cursor.nextLine(cells);
			col = margin;
		} else {
			const uint dest = cursor.line + col - kCardScreenBase;
			if (dest >= kScreenCells)
				return false;
			cells[dest] = code;
			if (inks)
				inks[dest] = color & 15;
			++col;
		}
	}
	cursor.nextLine(cells);
	return true;
}

bool ResidentVideo::showEntranceSpeech(const Bytes &overlay, uint16 address, byte margin) {
	const bool inRoom = address >= kRoomLoadBase;
	const Bytes &source = inRoom ? overlay : _image->program;
	if (address < kResidentBase)
		return false;
	const uint record = inRoom ? address - kRoomLoadBase + kPrgHeaderSize : address - kResidentBase;
	if (record + 2 > source.size())
		return false;
	const byte ink = source[record + 1] ? source[record + 1] : workRam[kTextInk];
	if (!(source[record] & 0x80) && ink >= 5 && !residentByte(kMessageCard) && (residentByte(kTextMode) & 0x80)) {
		const byte actor = workRam[kActorOrder + 2];
		if (!workRam[byte(kActorHighX + actor)]) {
			const byte x = workRam[byte(kActorX + actor)];
			margin = x < 40 ? 2 : MIN<int>((x - 40) / 4, 33);
		} else {
			margin = (workRam[kNpcGap] & 0x80) ? 2 : 33;
		}
	}
	WRITE_LE_UINT16(workRam + kTextSource, address);
	workRam[kMargin] = MIN<byte>(source[record] & kCardMarginMask, margin);
	clearSpeechRows();
	residentByte(kSpeechTime) = 20;
	CardCursor cursor;
	cursor.line = kCardScreenBase;
	cursor.rows = residentByte(kRows);
	cursor.scrolling = !(residentByte(kTextMode) & 0x80);
	if (!paintCardRecord(_image->bank, source, record, screen, workRam[kTextInk], cursor, cellColors, margin))
		return false;
	WRITE_LE_UINT16(workRam + kTextLine, cursor.line);
	residentByte(kColumn) = cursor.indent;
	residentByte(kRows) = cursor.rows;
	const byte marker = 121 + margin;
	residentByte(kLineEnd) = marker;
	if (workRam[kTextInk] >= 5) {
		cellColors[marker] = workRam[kTextInk] & 15;
		screen[marker] = marker < 140 ? 0xff : 0xfe;
	}
	residentByte(kSpeechActive) = 0;
	return true;
}

bool SlotRoster::render(const Bytes &bank, Bytes &pixels) const {
	const uint header = kPrgHeaderSize + kSlotCard - kSlotsLoadBase;
	byte cells[kScreenCells] = {}, color = 0;
	clearCardCells(cells);
	drawTextBorder(cells);
	CardCursor cursor;
	return paintCardRecord(bank, _card, header, cells, color, cursor) && renderCard(bank, cells, color, pixels);
}

bool renderSceneCard(const ResidentImage &image, byte scene, Bytes &pixels) {
	const Bytes &resident = image.program;
	const uint pointerOffset = kCardPointersLow - kResidentBase + scene;
	if (scene > kFinalConfrontation || resident.size() <= pointerOffset)
		return false;
	const uint16 address = (resident[kCardPointersHigh - kResidentBase + scene] << 8) | resident[kCardPointersLow - kResidentBase + scene];
	if (address < kResidentBase)
		return false;
	byte cells[kScreenCells] = {}, color = 0;
	clearCardCells(cells);
	drawTextBorder(cells);
	CardCursor cursor;
	return paintCardRecord(image.bank, resident, address - kResidentBase, cells, color, cursor) && renderCard(image.bank, cells, color, pixels);
}

void ResidentVideo::prepareCardField(byte ink) {
	workRam[kScroll] = kCardScroll;
	memset(&residentByte(kBands), ink, 4);
	paintColorBands();
	clearCardCells(screen);
	residentByte(kRows) = residentByte(kColumn) = 0;
	WRITE_LE_UINT16(workRam + kTextPointer, kCardScreenBase + kCardTopRow * kScreenColumns);
}

bool ResidentVideo::openSceneCard(byte scene) {
	if (scene == kBlankSceneCard) {
		clearPlayfieldRows();
		workRam[kPlayfieldHidden] = 0xff;
		return true;
	}
	return scene <= kFinalConfrontation && openMessageCard(scene + 1);
}

bool ResidentVideo::openRoomSlots(const SlotRoster &roster, byte active, bool writing) {
	if (active >= kSlotCount)
		return false;
	memcpy(&residentByte(kSlotVerb), writing ? "save" : "load", 4);
	for (byte slot = 0; slot < kSlotCount; ++slot) {
		const byte *name = roster.name(slot);
		for (byte i = 0; i < kSlotNameLimit; ++i)
			residentByte(kFirstName + slot * kNameStride + i) = name[i] ? name[i] : ' ';
	}
	residentByte(kCardPointersLow + kRoomSlots - 1) = byte(kSlotRecord);
	residentByte(kCardPointersHigh + kRoomSlots - 1) = kSlotRecord >> 8;
	hideActors();
	++workRam[kSpriteRequest];
	publishPendingActors();
	if (!openMessageCard(kRoomSlots))
		return false;
	memset(cellColors + kHighlightStart + active * kScreenColumns, kHighlightInk, kHighlightWidth);
	return true;
}

ResidentVideo::GuardResult ResidentVideo::checkTerrain(const Common::Functor1<byte, bool> &roomHook, ActorTile *result) {
	if (workRam[kSceneSetup] & 0x80) {
		ActorTile tile;
		if (!readActorTile(roomHook, tile))
			return kGuardError;
		if (tile.terrain == 2 || tile.terrain == 3) {
			if (result)
				*result = tile;
			return kAllowed;
		}
	}
	return showEntranceSpeech(Bytes(), kWrongTerrain, 5) ? kRefused : kGuardError;
}

ResidentVideo::GuardResult ResidentVideo::checkDepth() {
	const byte depth = _state->get(kPlayerDepth);
	if (depth >= 20 && (depth < 32 || depth >= 36))
		return kAllowed;
	return showEntranceSpeech(Bytes(), depth < 20 ? kNearEdge : kMiddleBand, 5) ? kRefused : kGuardError;
}

bool ResidentVideo::beginRoomCard(byte card, bool keepHidden, const Bytes *overlay) {
	_waitingForRelease = true;
	_chargeMinutes = false;
	residentByte(kSpriteRestore) = keepHidden ? 0 : 0xff;
	enabledSprites = 0;
	return openMessageCard(keepHidden ? card & 0x7f : card, overlay);
}

bool ResidentVideo::beginCustomCard(const Bytes &overlay, uint16 address, bool keepHidden) {
	residentByte(kCardPointersLow + kCustomCard - 1) = byte(address);
	residentByte(kCardPointersHigh + kCustomCard - 1) = address >> 8;
	return beginRoomCard(kCustomCard, keepHidden, &overlay);
}

bool ResidentVideo::loseTenMinutes() {
	if (!(workRam[kSceneSetup] & 0x80))
		return showEntranceSpeech(Bytes(), kNoPenalty, 5);
	if (!beginRoomCard(kPenaltyCard, false))
		return false;
	_chargeMinutes = true;
	return true;
}

bool ResidentVideo::roomCardDone() {
	bool skipWait = false;
	if (_waitingForRelease) {
		if (workRam[kSampledButtons])
			return false;
		_waitingForRelease = false;
		if (_state->get(kGameOutcome) != 1)
			beginCurtainWait(8);
		else
			skipWait = true;
	}
	if (!skipWait && !curtainWaitDone())
		return false;
	if (residentByte(kSpriteRestore) & 0x80)
		enabledSprites = residentByte(kSpriteRestore);
	workRam[kFrameTicks] = 0;
	if (_chargeMinutes) {
		_chargeMinutes = false;
		workRam[kMinutes] -= 10;
		if (workRam[kMinutes] & 0x80) {
			workRam[kMinutes] += 60;
			--workRam[kHours];
		}
	}
	return true;
}

bool ResidentVideo::openMessageCard(byte card, const Bytes *overlay) {
	const bool inventory = card & 0x80;
	if (!card) {
		residentByte(kCardNumber) = 0;
		residentByte(kCardInk) = 0xff;
		return true;
	}
	if (inventory ? (card & 0x7f) >= 29 : card > kCardPointersLow - kCardPointersHigh)
		return false;
	const uint index = inventory ? 32 + (card & 0x7f) : card - 1;
	const uint16 address = residentByte(kCardPointersLow + index) | (residentByte(kCardPointersHigh + index) << 8);
	const bool inRoom = overlay && address >= kRoomLoadBase;
	const Bytes &source = inRoom ? *overlay : _image->program;
	const uint record = inRoom ? kPrgHeaderSize + address - kRoomLoadBase : address - kResidentBase;
	if (address < kResidentBase || record + kCardHeaderSize > source.size())
		return false;
	residentByte(kCardNumber) = card;
	WRITE_LE_UINT16(workRam + kTextSource, address);
	clearWheelColors();
	clearSpeechRows();
	workRam[kPlayfieldHidden] = workRam[kSceneIrqMode] = 0xff;
	workRam[kFieldInk] = 0;
	const byte color = source[record + 1];
	if (residentByte(kCardInk) & 0x80)
		residentByte(kCardInk) = color;
	prepareCardField(residentByte(kCardInk));
	workRam[kBankMirror] = workRam[kCpuBank] = kRamBank;
	drawTextBorder(screen);
	workRam[kBankMirror] = workRam[kCpuBank] = kGameBank;
	WRITE_LE_UINT16(workRam + kTextPointer, kCardTextOrigin);
	workRam[kIndent] = kCardMaxMargin;
	CardCursor cursor;
	cursor.scrolling = !(residentByte(kTextMode) & 0x80);
	if (!paintCardRecord(_image->bank, source, record, screen, workRam[kTextInk], cursor, cellColors))
		return false;
	WRITE_LE_UINT16(workRam + kTextPointer, cursor.line);
	residentByte(kLineEnd) = kCardMaxMargin + kLineBias;
	workRam[kIndent] = residentByte(kColumn) = cursor.indent;
	if (!(residentByte(kTextMode) & 0x80))
		residentByte(kRows) = cursor.rows;
	residentByte(kCardNumber) = 0;
	residentByte(kCardInk) = 0xff;
	return true;
}

bool ResidentVideo::renderCardField(Bytes &pixels) const {
	return renderCard(_image->bank, screen, 0, pixels, cellColors);
}

bool ResidentVideo::renderTextPanel(Bytes &pixels) const {
	const Bytes &bank = _image->bank;
	if (bank.size() < kCharsetSize)
		return false;
	pixels.clear();
	pixels.resize(kScreenWidth * kScreenHeight);
	for (uint i = 0; i < pixels.size(); ++i)
		pixels[i] = 0;
	for (uint y = 0; y < 120; ++y) {
		const uint row = y / 8;
		for (uint x = 0; x < 304; ++x) {
			const uint col = x / 8;
			const byte chr = screen[(kCardTopRow + row) * kScreenColumns + col];
			const byte bits = bank[chr * 8 + y % 8];
			const byte ink = cellColors[(kCardTopRow + row) * kScreenColumns + col];
			pixels[(y + kPlayfieldTop) * kScreenWidth + x + 7] = (bits & (0x80 >> (x % 8))) ? ink : 0;
		}
	}
	return true;
}

void renderWheelRows(const Bytes &bank, const byte *cells, const byte *colors, Bytes &pixels) {
	const byte *font = bank.data();
	const uint firstRow = 22;
	for (uint scan = 0; scan < 3 * 8; ++scan) {
		const uint y = firstRow * 8 + scan;
		for (uint col = 0; col < 38; ++col) {
			const uint cell = (scan / 8) * kScreenColumns + col;
			const byte bits = font[cells[cell] * 8 + scan % 8];
			for (uint bit = 0; bit < 8; ++bit)
				pixels[y * kScreenWidth + 7 + col * 8 + bit] = bits & (0x80 >> bit) ? colors[cell] : 0;
		}
	}
}

bool decodeActivision(const Bytes &prg, byte diskKey, byte loaderKey, byte generatorKey, Bytes &out) {
	out.clear();
	if (prg.size() < 2 + kEncryptedSize)
		return false;
	out.resize(prg.size() - 2);
	for (uint i = 0; i < out.size(); ++i)
		out[i] = prg[i + 2];
	const auto bit = [](byte key, uint shift) -> byte { return (key >> shift) & 1; };
	for (uint i = 0; i < kEncryptedSize; ++i) {
		const byte generatorTaps = (bit(generatorKey, 6) & bit(generatorKey, 2)) ^
								   (bit(generatorKey, 6) & bit(generatorKey, 5)) ^
								   (bit(generatorKey, 2) & bit(generatorKey, 5));
		const byte generatorFeedback = generatorTaps ^ bit(generatorKey, 0) ^ bit(generatorKey, 2) ^
									   bit(generatorKey, 5) ^ bit(diskKey, 0);
		const byte loaderFeedback = bit(generatorKey, 0) ^ bit(loaderKey, 6) ^ bit(loaderKey, 2) ^
									bit(loaderKey, 1) ^ bit(diskKey, 0);
		const byte diskFeedback = bit(generatorKey, 3) ^ bit(loaderKey, 6) ^ bit(loaderKey, 3) ^ bit(diskKey, 5);
		generatorKey = ((generatorKey << 1) & 0x7f) | (loaderKey >> 7) | (generatorFeedback << 7);
		loaderKey = ((loaderKey << 1) & 0x7f) | (diskKey >> 7) | (loaderFeedback << 7);
		diskKey = (diskKey << 1) | diskFeedback;
		out[i] ^= diskKey ^ loaderKey ^ generatorKey;
	}
	return true;
}

} // namespace Labyrinth
