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

#include "labyrinth/shared/resources.h"

#include "common/endian.h"

#include "labyrinth/shared/game/state.h"
#include "labyrinth/shared/graphics/resident_video.h"
#include "labyrinth/shared/town/text.h"

namespace Labyrinth {

namespace {

enum PackedHeader {
	kPackedLength = kPrgHeaderSize,
	kUnpackedLength = kPackedLength + 2,
	kPackedData = kUnpackedLength + 2
};

enum RunTag {
	kExplicitRun = 0x40,
	kTableRun = 0x80,
	kLongCountMask = 0x3f,
	kTableCountMask = 0x1f
};

enum ScreenData {
	kTitleBase = 0x5000,
	kLogoFillValues = 0x4cd5,
	kLogoBitmapStream = 0x4d31,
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
	kCardScreenBase = 0xcc00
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
	kSpriteRestore = 0x0927,
	kCardWait = 8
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

static const uint16 kSlotNameFields[kSlotCount] = {0xbd4e, 0xbd6f, 0xbd90};

static const byte kRunFills[] = {0, 0x55, 0xaa, 0xff};

struct BorderCell {
	byte glyph;
	byte row;
	byte col;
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

bool decompressResource(const Bytes &prg, Bytes &out) {
	out.clear();
	if (prg.size() < kPackedData)
		return false;
	const uint packed = READ_LE_UINT16(prg.data() + kPackedLength);
	const uint unpacked = READ_LE_UINT16(prg.data() + kUnpackedLength);
	if (packed != prg.size() - kPrgHeaderSize)
		return false;
	uint pos = kPackedData;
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

bool decodeTitle(const Bytes &prg, Bytes &screen, Bytes &font, uint32 *readCycles) {
	uint32 screenCycles = 0;
	uint32 fontCycles = 0;
	screen.clear();
	font.clear();
	if (prg.size() < kPrgHeaderSize || READ_LE_UINT16(prg.data()) != kTitleBase ||
		!unpackScreen(prg, kPrgHeaderSize + kTitleScreenOffset, kPrgHeaderSize + kTitleFillOffset,
					  kScreenCells, screen, readCycles ? &screenCycles : nullptr, kContinueTitleRun) ||
		!unpackScreen(prg, kPrgHeaderSize + kTitleFontOffset, kPrgHeaderSize + kTitleFillOffset,
					  kCharsetSize, font, readCycles ? &fontCycles : nullptr, kContinueTitleRun)) {
		screen.clear();
		font.clear();
		return false;
	}
	if (readCycles)
		*readCycles = screenCycles + fontCycles;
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

void SlotRoster::prepareSlot(byte slot, const GameState &state) {
	assert(slot < kSlotCount && isOpen());
	byte *field = _card.data() + (kPrgHeaderSize + kSlotNameFields[slot] - kSlotsLoadBase);
	for (byte i = 0; i < kSlotNameLimit && state.nameByte(i); ++i)
		field[i] = _names[slot][i] = state.nameByte(i);
	_sides[slot] = state.itemCounts[0] ? 2 : 1;
}

void SlotRoster::setSlot(byte slot, const GameState &state) {
	assert(slot < kSlotCount && isOpen());
	for (byte i = 0; i < kSlotNameLimit; ++i)
		_names[slot][i] = state.nameByte(i);
}

struct CardCursor {
	uint16 line = kCardTextOrigin;
	byte indent = 0;
	byte rows = 0;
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
	auto &ram = sceneState.workRam;
	const RoomTextMap &aliases = sceneState.image().roomText;
	if (aliases.contains(address))
		address = aliases[address];
	Bytes clipText;
	const Bytes *records;
	uint record;
	if (address >= kRoomLoadBase) {
		records = &overlay;
		record = address - kRoomLoadBase + kPrgHeaderSize;
	} else if (address >= kResidentBase) {
		records = &sceneState.image().program;
		record = address - kResidentBase;
	} else {
		if (sceneState.image().appleRules || address < SceneState::kClipDepth ||
			address >= SceneState::kClipDepth + SceneState::kClipColumns)
			return false;
		clipText.assign(ram + address, ram + sizeof(ram));
		records = &clipText;
		record = 0;
	}
	const Bytes &source = *records;
	if (record + 2 > source.size())
		return false;
	const byte ink = source[record + 1] ? source[record + 1] : ram[kTextInk];
	const bool roomSpeech = !(source[record] & 0x80) && !residentByte(kMessageCard);
	if (roomSpeech && sceneState.image().appleRules) {
		margin = 2;
	} else if (roomSpeech && ink >= 5 && (residentByte(kTextMode) & 0x80)) {
		const byte actor = ram[SceneState::kActorOrder + 2];
		if (!ram[byte(kActorHighX + actor)]) {
			const byte x = ram[byte(kActorX + actor)];
			margin = x < 40 ? 2 : MIN<int>((x - 40) / 4, 33);
		} else {
			margin = (ram[kNpcGap] & 0x80) ? 2 : 33;
		}
	}
	WRITE_LE_UINT16(ram + kTextSource, address);
	ram[kMargin] = MIN<byte>(source[record] & kCardMarginMask, margin);
	clearSpeechRows();
	residentByte(kSpeechTime) = 20;
	CardCursor cursor;
	cursor.line = kCardScreenBase;
	cursor.rows = residentByte(kRows);
	cursor.scrolling = !(residentByte(kTextMode) & 0x80);
	if (!paintCardRecord(sceneState.image().bank, source, record, screen, ram[kTextInk], cursor, cellColors, margin))
		return false;
	WRITE_LE_UINT16(ram + kTextLine, cursor.line);
	residentByte(kColumn) = cursor.indent;
	residentByte(kRows) = cursor.rows;
	const byte marker = 121 + margin;
	residentByte(kLineEnd) = marker;
	if (!sceneState.image().appleRules && ram[kTextInk] >= 5) {
		cellColors[marker] = ram[kTextInk] & 15;
		screen[marker] = marker < 140 ? 0xff : 0xfe;
	}
	residentByte(kSpeechActive) = 0;
	return true;
}

bool SlotRoster::compose(const Bytes &bank, byte *cells, byte &color) const {
	const uint header = kPrgHeaderSize + kSlotCard - kSlotsLoadBase;
	color = 0;
	clearCardCells(cells);
	drawTextBorder(cells);
	CardCursor cursor;
	return paintCardRecord(bank, _card, header, cells, color, cursor);
}

void ResidentVideo::prepareCardField(byte ink) {
	sceneState.workRam[kScroll] = kCardScroll;
	memset(&residentByte(kBands), ink, 4);
	paintColorBands();
	clearCardCells(screen);
	residentByte(kRows) = residentByte(kColumn) = 0;
	WRITE_LE_UINT16(sceneState.workRam + kTextPointer, kCardScreenBase + kCardTopRow * kScreenColumns);
}

bool ResidentVideo::openSceneCard(byte scene) {
	if (scene == kBlankSceneCard) {
		clearPlayfieldRows();
		sceneState.workRam[SceneState::kPlayfieldHidden] = 0xff;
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
	++sceneState.workRam[SceneState::kSpriteRequest];
	publishPendingActors();
	if (!openMessageCard(kRoomSlots))
		return false;
	memset(cellColors + kHighlightStart + active * kScreenColumns, kHighlightInk, kHighlightWidth);
	return true;
}

ResidentVideo::GuardResult ResidentVideo::checkTerrain(const Common::Functor1<byte, bool> &roomHook, SceneState::ActorTile *result) {
	if (sceneState.workRam[SceneState::kSceneSetup] & 0x80) {
		SceneState::ActorTile tile;
		if (!sceneState.readActorTile(roomHook, tile))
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
	const byte depth = sceneState.player().actors[kPlayerActor].depth;
	if (depth >= 20 && (depth < 32 || depth >= 36))
		return kAllowed;
	return showEntranceSpeech(Bytes(), depth < 20 ? kNearEdge : kMiddleBand, 5) ? kRefused : kGuardError;
}

bool ResidentVideo::beginRoomCard(byte card, bool keepHidden, const Bytes *overlay) {
	const bool apple = sceneState.image().appleRules;
	_waitingForRelease = !apple;
	if (apple)
		sceneState.startRoomDelay(kCardWait);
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
	if (!(sceneState.workRam[SceneState::kSceneSetup] & 0x80))
		return showEntranceSpeech(Bytes(), kNoPenalty, 5);
	if (!beginRoomCard(kPenaltyCard, false))
		return false;
	_chargeMinutes = true;
	return true;
}

bool ResidentVideo::roomCardDone() {
	auto &ram = sceneState.workRam;
	bool skipWait = false;
	if (_waitingForRelease) {
		if (ram[kSampledButtons])
			return false;
		_waitingForRelease = false;
		if (sceneState.player().gameOutcome != 1)
			sceneState.beginCurtainWait(kCardWait);
		else
			skipWait = true;
	}
	if (!skipWait && !(sceneState.image().appleRules ? sceneState.roomDelayDone() : sceneState.curtainWaitDone()))
		return false;
	if (residentByte(kSpriteRestore) & 0x80)
		enabledSprites = residentByte(kSpriteRestore);
	ram[kFrameTicks] = 0;
	if (_chargeMinutes) {
		_chargeMinutes = false;
		ram[SceneState::kMinutes] -= 10;
		if (ram[SceneState::kMinutes] & 0x80) {
			ram[SceneState::kMinutes] += 60;
			--ram[SceneState::kHours];
		}
	}
	return true;
}

bool ResidentVideo::openMessageCard(byte card, const Bytes *overlay) {
	auto &ram = sceneState.workRam;
	const bool inventory = card & 0x80;
	if (!card) {
		residentByte(kCardNumber) = 0;
		residentByte(kCardInk) = 0xff;
		return true;
	}
	if (inventory ? (card & 0x7f) >= 29 : card > kCardPointersLow - kCardPointersHigh)
		return false;
	const uint index = inventory ? 32 + (card & 0x7f) : card - 1;
	uint16 address = residentByte(kCardPointersLow + index) | (residentByte(kCardPointersHigh + index) << 8);
	const RoomTextMap &aliases = sceneState.image().roomText;
	if (overlay && aliases.contains(address))
		address = aliases[address];
	const bool inRoom = overlay && address >= kRoomLoadBase;
	const Bytes &source = inRoom ? *overlay : sceneState.image().program;
	const uint record = inRoom ? kPrgHeaderSize + address - kRoomLoadBase : address - kResidentBase;
	if (address < kResidentBase || record + kCardHeaderSize > source.size())
		return false;
	residentByte(kCardNumber) = card;
	WRITE_LE_UINT16(ram + kTextSource, address);
	clearWheelColors();
	clearSpeechRows();
	ram[SceneState::kPlayfieldHidden] = ram[SceneState::kSceneIrqMode] = 0xff;
	ram[kFieldInk] = 0;
	const byte color = source[record + 1];
	if (residentByte(kCardInk) & 0x80)
		residentByte(kCardInk) = color;
	if (sceneState.image().appleRules) {
		Common::String text;
		if (!decodeTextAtOffset(sceneState.image().bank, source, record + kCardHeaderSize, text, color))
			return false;
		messageRecord.clear();
		messageRecord.push_back(source[record]);
		messageRecord.push_back(residentByte(kCardInk));
		messageRecord.push_back(color ? color : ram[kTextInk]);
		for (uint i = 0; i < text.size(); ++i)
			messageRecord.push_back(text[i]);
		messageRecord.push_back(0);
		residentByte(kCardNumber) = 0;
		residentByte(kCardInk) = 0xff;
		return true;
	}
	prepareCardField(residentByte(kCardInk));
	ram[kBankMirror] = ram[kCpuBank] = kRamBank;
	drawTextBorder(screen);
	ram[kBankMirror] = ram[kCpuBank] = kGameBank;
	WRITE_LE_UINT16(ram + kTextPointer, kCardTextOrigin);
	ram[kIndent] = kCardMaxMargin;
	CardCursor cursor;
	cursor.scrolling = !(residentByte(kTextMode) & 0x80);
	if (!paintCardRecord(sceneState.image().bank, source, record, screen, ram[kTextInk], cursor, cellColors))
		return false;
	WRITE_LE_UINT16(ram + kTextPointer, cursor.line);
	residentByte(kLineEnd) = kCardMaxMargin + kLineBias;
	ram[kIndent] = residentByte(kColumn) = cursor.indent;
	if (!(residentByte(kTextMode) & 0x80))
		residentByte(kRows) = cursor.rows;
	residentByte(kCardNumber) = 0;
	residentByte(kCardInk) = 0xff;
	return true;
}

} // namespace Labyrinth
