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

#ifndef LABYRINTH_TOWN_PRINTER_H
#define LABYRINTH_TOWN_PRINTER_H

#include "labyrinth/shared/resources.h"

namespace Labyrinth {

struct ResidentVideo;
class TextEntry;

enum AnswerResult {
	kAwaitAnswer,
	kAnswerEntered,
	kRestartAnswer
};

class TownPrinter {
public:
	explicit TownPrinter(bool apple = false);
	bool record(const Bytes &bank, const Bytes &overlay, uint16 address, byte ink);
	void advanceLine();
	AnswerResult readAnswer(ResidentVideo &video, TextEntry &input, bool &redraw, uint32 now = 0);
	bool busy() const { return _elapsed < _duration; }

	uint remaining() const { return _duration - _elapsed; }
	uint advance(ResidentVideo &video, uint cycles, const byte **lastCell = nullptr);
	bool answerInk(ResidentVideo &video, byte column, byte ink) const;
	void answerGlyph(ResidentVideo &video, byte column, byte glyph) const;

private:
	enum { kTopCell = 4 * kScreenColumns,
		   kLastRow = 14,
		   kAppleTopRow = 3,
		   kAppleLastRow = 19 };
	enum Store {
		kGlyph,
		kInk,
		kCopy
	};
	struct Write {
		uint cycle;
		uint cell;
		Store kind;
		byte value;
	};
	Common::Array<Write> _writes;
	uint _elapsed = 0;
	uint _duration = 0;
	uint _next = 0;
	bool _apple;
	bool _cursorOn = false;
	bool _cursorVisible = false;
	uint32 _cursorTime = 0;
	uint64 _cursorRemaining = 0;
	void updateAppleCursor(uint32 now);
	uint16 _line;
	byte _row = 0;
	byte _column = 0;
	byte _closer = 0;
	void begin();
	void store(Store kind, uint cell, byte value);
	void scroll();
	void nextLine();
	bool endLine(byte ink);
	bool word(const Bytes &bank, byte token, byte code, byte ink);
	bool glyph(byte value, byte ink);
};

} // namespace Labyrinth

#endif
