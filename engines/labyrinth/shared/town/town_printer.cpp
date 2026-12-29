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

#include "labyrinth/shared/town/town_printer.h"

#include "labyrinth/apple2/graphics/timing.h"
#include "labyrinth/shared/graphics/resident_video.h"
#include "labyrinth/shared/town/text.h"

namespace Labyrinth {

namespace {

enum {
	kCursorOnCycles = 130123,
	kCursorOffCycles = 130119,
	kClockUnitsPerCycle = 2000
};

enum PrinterCycles {
	kCall = 6,
	kReturn = 6,
	kJump = 3,
	kBranchTaken = 3,
	kBranchMiss = 2,
	kScrollEntry = 25,
	kScrollReturn = 17,
	kAdvancePointer = 19,
	kAdvanceRow = 20,
	kWriteGlyph = 14,
	kSelectInk = 56,
	kRestorePointer = 40,
	kMoveBack = 39,
	kResetLine = 12,
	kResetColumn = 14,
	kSelectWord = 28,
	kReadWordToken = 16,
	kNextLetter = 15,
	kWordEnd = 10,
	kLeaveDictionary = 8
};

static const byte kTextControls[] = {kTextLineEnd, kTitleWord, kWord, kSpacedTitle, kSpacedWord, kOpenBracket,
									 kOpenQuote, kOpenPair, kSpeech, kTextRowUp, kIgnoreGlyph};

static const byte kOpenGlyphs[] = {7, 2, 5, 1};

static const byte kCloseGlyphs[] = {8, 4, 6, 3};

static const uint kScrollBlocks[] = {5 * kScreenColumns, 5 * kScreenColumns, 4 * kScreenColumns};

} // namespace

TownPrinter::TownPrinter(bool apple) : _apple(apple), _line(apple ? (kAppleTopRow - 1) * kScreenColumns : kTopCell) {
}

void TownPrinter::begin() {
	assert(!busy());
	_writes.clear();
	_elapsed = _duration = _next = 0;
}

void TownPrinter::store(Store kind, uint cell, byte value) {
	_writes.push_back({_duration, cell, kind, value});
}

uint TownPrinter::advance(ResidentVideo &video, uint cycles, const byte **lastCell) {
	const uint first = _next;
	_elapsed += MIN(cycles, remaining());
	while (_next < _writes.size() && _writes[_next].cycle <= _elapsed) {
		const Write &write = _writes[_next++];
		byte *cells = write.kind == kInk ? video.cellColors : video.screen;
		cells[write.cell] = write.kind == kCopy ? video.screen[write.cell + kScreenColumns] : write.value;
		if (lastCell)
			*lastCell = cells + write.cell;
	}
	return _next - first;
}

void TownPrinter::scroll() {
	if (_apple) {
		for (uint cell = kAppleTopRow * kScreenColumns; cell < kAppleLastRow * kScreenColumns; ++cell)
			store(kCopy, cell, 0);
		for (uint col = 0; col < kScreenColumns; ++col)
			store(kGlyph, kAppleLastRow * kScreenColumns + col, ' ');
		return;
	}
	uint dest = kTopCell;
	for (uint size : kScrollBlocks) {
		_duration += 4;
		const uint low = byte(dest + kScreenColumns);
		for (uint x = 0; x < size; ++x) {
			_duration += 4 + (low + x > 255) + 5;
			store(kCopy, dest + x, 0);
			_duration += 4 + (x + 1 == size ? 2 : 3);
		}
		dest += size;
	}
	_duration += 2;
	for (int x = kScreenColumns - 3; x >= 0; --x) {
		_duration += 2 + 5;
		store(kGlyph, dest + x, ' ');
		_duration += 2 + (x ? 3 : 2);
	}
	_duration += kReturn;
}

void TownPrinter::nextLine() {
	if (_apple ? _line == kAppleLastRow * kScreenColumns : _row == kLastRow) {
		_duration += kScrollEntry;
		scroll();
		_duration += kScrollReturn;
	} else {
		_duration += kAdvancePointer;
		_duration += byte(_line) + kScreenColumns > 255 ? 2 + 5 : 3;
		_line += kScreenColumns;
		++_row;
		_duration += kAdvanceRow;
	}
}

void TownPrinter::advanceLine() {
	begin();
	_duration += kCall;
	nextLine();
}

bool TownPrinter::glyph(byte value, byte ink) {
	const uint cell = _line + _column;
	if (cell >= ResidentVideo::kScreenPageSize)
		return false;
	_duration += kWriteGlyph;
	store(kGlyph, cell, value);
	_duration += kSelectInk;
	store(kInk, cell, ink);
	_duration += kRestorePointer;
	++_column;
	return true;
}

bool TownPrinter::endLine(byte ink) {
	_duration += 4;
	if (_closer) {
		_duration += 2 + 6;
		if (!glyph(_closer, ink))
			return false;
		_closer = 0;
	} else {
		_duration += 3;
	}
	_duration += kResetLine;
	nextLine();
	_column = 0;
	_duration += kResetColumn;
	return true;
}

bool TownPrinter::word(const Bytes &bank, byte token, byte code, byte ink) {
	const uint address = bank[kWordLowOffset + token] | (bank[kWordHighOffset + token] << 8);
	if (address < kRelocatedBase || address >= kRelocatedEnd)
		return false;
	_duration += kSelectWord;
	for (uint x = 0;; ++x) {
		if (address + x >= kRelocatedEnd || x > 255)
			return false;
		byte letter = bank[address + x - kRelocatedBase];
		_duration += 4 + (byte(address) + x > 255) + 2;
		if (!letter)
			break;
		_duration += 2 + 4;
		if (!x && (code == kTitleWord || code == kSpacedTitle)) {
			_duration += 2 + 2 + 2;
			letter -= 'a' - 'A';
		} else {
			_duration += 3;
		}
		_duration += kCall;
		if (!glyph(letter, ink))
			return false;
		_duration += kNextLetter;
	}
	_duration += kWordEnd;
	if (code == kSpacedWord || code == kSpacedTitle) {
		_duration += 2 + 2 + 6;
		if (!glyph(' ', ink))
			return false;
	} else {
		_duration += 3;
	}
	_duration += kLeaveDictionary;
	return true;
}

bool TownPrinter::record(const Bytes &bank, const Bytes &overlay, uint16 address, byte ink) {
	if (address < kTownLoadBase || bank.size() < kRelocatedSize)
		return false;
	const uint start = kPrgHeaderSize + address - kTownLoadBase;
	begin();
	_duration += kCall;
	if (!endLine(ink))
		return false;
	_duration += 3 + 2;
	for (uint index = 0; index < 256 && start + index < overlay.size(); ++index) {
		byte code = overlay[start + index];
		_duration += 2 + 5 + (byte(address) + index > 255);
		if (!code) {
			_duration += 2 + 6;
			if (!endLine(ink))
				return false;
			_duration += kReturn;
			return true;
		}
		_duration += 3;
		for (byte control : kTextControls) {
			_duration += 2 + (code == control ? kBranchMiss : kBranchTaken);
			if (code == control)
				break;
		}
		if (code == kTextLineEnd) {
			_duration += kCall;
			if (!endLine(ink))
				return false;
		} else if (code >= kWord) {
			if (++index >= 256 || start + index >= overlay.size())
				return false;
			byte token = overlay[start + index];
			_duration += kReadWordToken + (byte(address) + index > 255);
			if (!word(bank, token, code, ink))
				return false;
		} else if (code >= kSpeech) {
			if (code == kSpeech) {
				_duration += kCall;
				if (!endLine(ink))
					return false;
				_duration += 4 + 2;
				if (ink >= 5) {
					_duration += 2 + 6;
					if (!endLine(ink))
						return false;
				} else {
					_duration += 3;
				}
			}
			_duration += 2 + 6;
			if (!glyph(kOpenGlyphs[code - kSpeech], ink))
				return false;
			_closer = kCloseGlyphs[code - kSpeech];
			_duration += 2 + 4;
		} else if (code == kTextRowUp) {
			_line = (_line & kHighByteMask) | byte(_line - kScreenColumns);
			--_row;
			_duration += kMoveBack;
		} else if (code != kIgnoreGlyph) {
			_duration += kCall;
			if (!glyph(code, ink))
				return false;
		}
		_duration += kJump;
	}
	return false;
}

void TownPrinter::updateAppleCursor(uint32 now) {
	const uint extra = (_line / kScreenColumns) & 1;
	uint64 elapsed = uint64(now - _cursorTime) * kAppleClockTwice;
	_cursorTime = now;
	if (!_cursorRemaining) {
		_cursorOn = _cursorVisible = true;
		_cursorRemaining = (kCursorOnCycles + extra) * kClockUnitsPerCycle;
		return;
	}
	while (elapsed >= _cursorRemaining) {
		elapsed -= _cursorRemaining;
		_cursorOn = !_cursorOn;
		_cursorVisible = _cursorOn;
		_cursorRemaining = ((_cursorOn ? kCursorOnCycles : kCursorOffCycles) + extra) * kClockUnitsPerCycle;
	}
	_cursorRemaining -= elapsed;
}

AnswerResult TownPrinter::readAnswer(ResidentVideo &video, TextEntry &input, bool &redraw, uint32 now) {
	if (busy())
		return kAwaitAnswer;
	for (;;) {
		byte code;
		const bool hasKey = video.sceneState.workRam[kKeyQueueLength] != 0;
		if (_apple) {
			updateAppleCursor(now);
			if (hasKey) {
				if (!readQueuedKey(video.sceneState.workRam, code))
					return kAwaitAnswer;
				uint cycles;
				code = input.decodeAppleKey(code, _line / kScreenColumns, cycles);
				_cursorRemaining += uint64(cycles) * kClockUnitsPerCycle;
				if (code == kKeyIgnored)
					continue;
				_cursorVisible = false;
			}
		}
		const bool cursor = !hasKey && (!_apple || _cursorVisible);
		redraw |= answerInk(video, input.size(), cursor ? ResidentVideo::kAnswerCursorInk : ResidentVideo::kAnswerInk);
		if (!hasKey || (!_apple && !readQueuedKey(video.sceneState.workRam, code)))
			return kAwaitAnswer;
		if (code == kKeyRestart) {
			if (_apple)
				continue;
			return kRestartAnswer;
		}
		if (code == kKeyDelete) {
			if (input.erase()) {
				answerGlyph(video, input.size(), ' ');
				redraw = true;
			}
			continue;
		}
		if (code != kKeyReturn) {
			if (code < kTextKeyLimit) {
				if (input.append(code)) {
					answerGlyph(video, input.size() - 1, code);
					redraw = true;
				}
				if (!_apple)
					redraw |= answerInk(video, input.size(), ResidentVideo::kAnswerCursorInk);
			}
			continue;
		}
		_cursorRemaining = 0;
		advanceLine();
		return kAnswerEntered;
	}
}

bool TownPrinter::answerInk(ResidentVideo &video, byte column, byte ink) const {
	const uint cell = _line + column;
	assert(cell < sizeof(video.cellColors));
	if (video.cellColors[cell] == ink)
		return false;
	video.cellColors[cell] = ink;
	return true;
}

void TownPrinter::answerGlyph(ResidentVideo &video, byte column, byte glyph) const {
	assert(_line + column < sizeof(video.screen));
	video.screen[_line + column] = glyph;
}

} // namespace Labyrinth
