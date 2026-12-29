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

#ifndef LABYRINTH_TEXT_H
#define LABYRINTH_TEXT_H

#include "common/str.h"

#include "labyrinth/shared/resources.h"

namespace Labyrinth {

enum TextToken {
	kIgnoreGlyph = 0x40,
	kTextRowUp = 0xf6,
	kSpeech = 0xf7,
	kOpenPair = 0xf8,
	kOpenQuote = 0xf9,
	kOpenBracket = 0xfa,
	kWord = 0xfb,
	kTitleWord = 0xfc,
	kSpacedWord = 0xfd,
	kSpacedTitle = 0xfe,
	kTextLineEnd = 0xff
};

class TextEntry {
public:
	explicit TextEntry(bool apple = false);
	void reset();
	byte decodeAppleKey(byte key, uint row, uint &cycles) const;
	bool append(byte value);
	bool erase();
	uint size() const { return _length; }

	bool appleRules() const { return _apple; }

	const Common::String &display() const { return _display; }

	byte at(uint index) const { return index < sizeof(_answerBytes) ? _answerBytes[index] : 0; }

private:
	enum { kAnswerLimit = 10 };
	byte _answerBytes[kAnswerLimit + 1];
	uint _length;
	bool _apple;
	Common::String _display;
};

bool applyFemaleText(Bytes &textPrg);
bool decodeTextAtOffset(const Bytes &bank, const Bytes &source, uint offset, Common::String &result, byte textColor);
bool decodeText(const Bytes &bank, const Bytes &textPrg, uint16 address, Common::String &result,
		byte textColor = 3, uint16 loadAddress = kTownLoadBase);
int parseColorEntry(const Bytes &bank, Bytes &textPrg, const TextEntry &input);

} // namespace Labyrinth

#endif
