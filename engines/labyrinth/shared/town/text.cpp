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

#include "labyrinth/shared/town/text.h"

#include "common/keyboard.h"

#include "labyrinth/shared/input.h"
#include "labyrinth/shared/town/town_data.h"

namespace Labyrinth {

namespace {

enum {
	kControlR = 18,
	kDiscardKey = 40,
	kTestRange = 4,
	kClearCursor = 305,
	kEraseEmpty = 428,
	kEraseLetter = 437,
	kDeleteTest = 5,
	kTypeSpace = 533,
	kTypeCapital = 557,
	kTypeLower = 567,
	kFullEntry = 121
};

static const byte kOpeningSpeech = 0;

static const byte kColorChoices = 9;

} // namespace

static byte foldInputCase(byte value) {
	return value > 'Z' ? value - ('a' - 'A') : value;
}

static bool findDictionaryWord(const Bytes &bank, byte token, uint &pos) {
	const uint address = bank[kWordLowOffset + token] |
						 (bank[kWordHighOffset + token] << 8);
	if (address < kRelocatedBase || address >= kRelocatedEnd)
		return false;
	pos = address - kRelocatedBase;
	return true;
}

TextEntry::TextEntry(bool apple) : _answerBytes{}, _length(0), _apple(apple) {}

void TextEntry::reset() {
	_length = 0;
	_answerBytes[0] = 0;
	_display.clear();
}

byte TextEntry::decodeAppleKey(byte key, uint row, uint &cycles) const {
	const uint odd = row & 1;
	cycles = 0;
	if (key == Common::KEYCODE_RETURN || key == kKeyReturn)
		return kKeyReturn;
	if (key == Common::KEYCODE_BACKSPACE || key == Common::KEYCODE_DELETE || key == kKeyDelete) {
		cycles = (_length ? kEraseLetter : kEraseEmpty) + odd;
		if (key == Common::KEYCODE_DELETE)
			cycles += kDeleteTest;
		return kKeyDelete;
	}
	if (key == kControlR) {
		cycles = kClearCursor + odd;
		return kKeyRestart;
	}
	if (key == ' ' || (key >= 'A' && key <= 'Z') || (key >= 'a' && key <= 'z')) {
		const uint letterCycles = key <= 'Z' ? kTypeCapital : kTypeLower;
		cycles = (key == ' ' ? uint(kTypeSpace) : letterCycles) + 2 * odd;
		if (_length == kAnswerLimit)
			cycles -= kFullEntry + (key >= 'a');
		return key;
	}
	cycles = kDiscardKey + kTestRange * ((key > 'Z') + (key > 'z'));
	return kKeyIgnored;
}

bool TextEntry::append(byte value) {
	if (value >= kTextKeyLimit || _length >= kAnswerLimit)
		return false;
	if (_apple && value != ' ' && !(value >= 'A' && value <= 'Z') && !(value >= 'a' && value <= 'z'))
		return false;
	_answerBytes[_length++] = foldInputCase(value);
	_display += (char)value;
	return true;
}

bool TextEntry::erase() {
	if (!_length)
		return false;
	--_length;
	_answerBytes[_apple ? _length : _length + 1] = 0;
	_display.deleteLastChar();
	return true;
}

bool applyFemaleText(Bytes &textPrg) {
	using namespace TownData;
	if (!kTheaterSpeeches.contains(textPrg, kOpeningSpeech))
		return false;
	for (const TheaterWordSlot &slot : kFemaleCasting) {
		if (slot.fileOffset() >= textPrg.size())
			return false;
	}
	for (const TheaterWordSlot &slot : kFemaleCasting)
		textPrg[slot.fileOffset()] = slot.word;
	kTheaterSpeeches.write(textPrg, kOpeningSpeech, kTeenageGirlSpeech);
	return true;
}

bool decodeText(const Bytes &bank, const Bytes &textPrg, uint16 address, Common::String &result, byte textColor, uint16 loadAddress) {
	result.clear();
	if (bank.size() < kRelocatedSize || address < loadAddress || textPrg.size() < kPrgHeaderSize)
		return false;
	return decodeTextAtOffset(bank, textPrg, kPrgHeaderSize + address - loadAddress, result, textColor);
}

bool decodeTextAtOffset(const Bytes &bank, const Bytes &source, uint offset, Common::String &result, byte textColor) {
	result.clear();
	if (bank.size() < kRelocatedSize)
		return false;
	uint pos = offset;
	Common::String decoded;
	byte closingGlyph = 0;
	while (pos < source.size()) {
		byte code = source[pos++];
		if (!code || code == kTextLineEnd || code == kSpeech) {
			if (closingGlyph)
				decoded += (char)closingGlyph;
			closingGlyph = 0;
			if (!code) {
				result = decoded;
				return true;
			}
			decoded += (char)kTextLineEnd;
			if (code == kTextLineEnd)
				continue;
			if (textColor >= 5)
				decoded += (char)kTextLineEnd;
			decoded += (char)7;
			closingGlyph = 8;
		} else if (code >= kWord && code <= kSpacedTitle) {
			if (pos >= source.size())
				return false;
			byte token = source[pos++];
			uint wordPos;
			if (!findDictionaryWord(bank, token, wordPos))
				return false;
			bool first = true;
			while (wordPos < kRelocatedSize && bank[wordPos]) {
				byte chr = bank[wordPos++];
				if (first && (code == kTitleWord || code == kSpacedTitle))
					chr -= 'a' - 'A';
				decoded += (char)chr;
				first = false;
			}
			if (wordPos >= kRelocatedSize)
				return false;
			if (code == kSpacedWord || code == kSpacedTitle)
				decoded += ' ';
		} else if (code == kOpenBracket) {
			decoded += (char)1;
			closingGlyph = 3;
		} else if (code == kOpenQuote) {
			decoded += (char)5;
			closingGlyph = 6;
		} else if (code == kOpenPair) {
			decoded += (char)2;
			closingGlyph = 4;
		} else if (code == kTextRowUp) {
			decoded += (char)kTextRowUp;
		} else if (code != kIgnoreGlyph) {
			decoded += (char)code;
		}
	}
	return false;
}

int parseColorEntry(const Bytes &bank, Bytes &textPrg, const TextEntry &input) {
	const uint table = TownData::fileOffset(TownData::kColorTokens);
	const uint wordEnd = kRelocatedSize;
	if (bank.size() < wordEnd || textPrg.size() < table + kColorChoices + 1)
		return -1;
	byte &matched = textPrg[TownData::fileOffset(TownData::kColorMatch)];
	if (!input.size()) {
		const byte previous = textPrg[TownData::fileOffset(TownData::kColorResult)];
		return input.appleRules() && matched && previous < kColorChoices ? previous : -1;
	}
	matched = 0;
	for (byte color = 0; color <= kColorChoices; ++color) {
		uint pos;
		if (!findDictionaryWord(bank, textPrg[table + color], pos))
			return -1;
		const uint address = kRelocatedBase + pos;
		const uint operand = TownData::fileOffset(TownData::kColorWordOperand);
		textPrg[operand] = byte(address);
		textPrg[operand + 1] = byte(address >> 8);
		uint index = 0;
		while (pos < wordEnd && bank[pos] && foldInputCase(bank[pos]) == input.at(index)) {
			++pos;
			++index;
		}
		if (pos == wordEnd)
			return -1;
		if (!bank[pos]) {
			textPrg[TownData::fileOffset(TownData::kColorResult)] = color;
			matched = 1;
			return color < kColorChoices ? color : -1;
		}
	}
	return -1;
}

} // namespace Labyrinth
