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

#include "labyrinth/shared/graphics/scene_text.h"

namespace Labyrinth {

namespace Scripts {

namespace {

enum {
	kScriptError = 0x10bf - 0x100,
	kPcFinalError = 0x0723 - 0x100,
	kSharpFinalError = 0x1bd8 - 0x100,
	kPageError = 6,
	kErrorInk = 2,
	kPcSlot = 0x3ccf - 0x100,
	kSharpSlot = 0x2e03 - 0x100,
	kRestoreLabel = 6,
	kSaveLabel = 13,
	kSlotHelp = 20,
	kSlotBusy = 55,
	kPcWarning = 0x15d4 - 0x100,
	kSharpWarning = 0x0598 - 0x100,
	kTextStart = 2,
	kTextRows = 50,
	kTextWrap = 79,
	kWhite = 7,
	kBlank = 0xef,
	kDigit = 0xf0,
	kCarriageReturn = 13,
	kSetPosition = 14,
	kClearLine = 12,
	kSelectWord = 2,
	kFirstWheelRow = 42,
	kRightColumn = 28,
	kLeftEnd = 26,
	kRightEnd = 44,
	kFinalRightEnd = 52
};

} // namespace

SceneText::SceneText(PlanarScreen &screen, const SceneData &scene, const ScriptState &state) :
	_screen(screen), _scene(scene), _state(state) {
}

void SceneText::glyph(byte code) {
	const uint offset = (code - PlanarScreen::kFirstGlyph) * PlanarScreen::kGlyphBytes;
	if (offset + PlanarScreen::kGlyphBytes <= _scene.font.size())
		paintGlyph(&_scene.font[offset], _column, _row, _ink);
	_column += 2;
	if (_column >= kTextWrap) {
		_column = 0;
		if (++_row == kTextRows)
			_row = 0;
	}
}

void SceneText::clearRows() {
	const byte space[] = {kBlank, 0};
	for (byte y = 2; y <= 6; y += 2) {
		for (byte x = 2; x <= 76; x += 2)
			drawString(space, sizeof(space), x, y, kWhite);
	}
}

bool SceneText::drawError(bool sharp, bool page) {
	const bool finale = _state.scene == kSceneCount;
	if (sharp && !finale)
		return false;
	uint pos = finale ? (sharp ? kSharpFinalError : kPcFinalError) : kScriptError;
	if (page)
		pos += kPageError;
	return pos < _scene.program.size() && drawString(&_scene.program[pos], _scene.program.size() - pos,
												   kTextStart, kTextStart, kErrorInk);
}

bool SceneText::drawSlot(bool sharp, bool saving, bool selected) {
	const uint pos = sharp ? kSharpSlot : kPcSlot;
	if (pos + kSlotBusy >= _scene.program.size())
		return false;
	const byte *base = &_scene.program[pos];
	const uint size = _scene.program.size() - pos;
	if (selected)
		return drawString(base + kSlotBusy, size - kSlotBusy, kTextStart, 6, kWhite);
	const byte *label = base + (saving ? kSaveLabel : kRestoreLabel);
	return drawString(base, size, kTextStart, 2, kWhite) && string(label, _scene.program.end()) &&
		   drawString(base + kSlotHelp, size - kSlotHelp, kTextStart, 4, kWhite);
}

bool SceneText::drawTime(bool sharp) {
	const uint pos = sharp ? kSharpWarning : kPcWarning;
	if (pos + 3 >= _scene.program.size())
		return false;
	clearRows();
	const byte *text = &_scene.program[pos];
	if (!drawString(text, 3, kTextStart, kTextStart, kWhite))
		return false;
	number(_state.v[kHoursLeft]);
	text += 3;
	return string(text, _scene.program.end());
}

bool SceneText::drawItem(byte column, byte row, byte code, byte count) {
	_column = column;
	_row = row;
	_ink = kWhite;
	if (count && !indexed(code))
		return false;
	const byte end = column + (count ? 24 : 30);
	while (_column < end)
		glyph(kBlank);
	if (count)
		number(count);
	return true;
}

void SceneText::number(byte value) {
	_ink = kWhite;
	glyph(value >= 100 ? kDigit + value / 100 : kBlank);
	glyph(value >= 10 ? kDigit + (value / 10) % 10 : kBlank);
	glyph(kDigit + value % 10);
}

bool SceneText::string(const byte *&text, const byte *end) {
	_margin = _column;
	while (text < end) {
		const byte code = *text++;
		if (!code)
			return true;
		if (code < 8) {
			_ink = code;
		} else if (code == kCarriageReturn) {
			_column = lineStart();
			_row += 2;
			if (_row == kTextRows)
				_row = 0;
		} else if (code == kSetPosition) {
			if (end - text < 2)
				return false;
			_margin = _column = *text++;
			_row = *text++;
		} else if (code >= PlanarScreen::kFirstGlyph) {
			glyph(code);
		}
	}
	return false;
}

bool SceneText::drawString(const byte *text, uint size, byte x, byte y, byte ink) {
	_column = x;
	_row = y;
	_ink = ink;
	return string(text, text + size);
}

bool SceneText::indexed(byte selector) {
	const uint index = selector & 0x7f;
	const byte *text = _scene.word(selector & 0x80, index ? index : 256);
	_ink = kWhite;
	return text && string(text, _scene.program.end());
}

bool SceneText::print(const Data &program, uint pos) {
	if (pos >= program.size())
		return false;
	_column = _row = kTextStart;
	const byte *text = &program[pos];
	while (text < program.end()) {
		const byte code = *text;
		if (!code)
			return true;
		if (code == kClearLine) {
			const byte x = _column;
			const byte y = _row;
			clearRows();
			_column = x;
			_row = y;
			++text;
		} else if (code < 8) {
			if (program.end() - text < 2)
				return false;
			const byte index = text[1];
			text += 2;
			if (code == kSelectWord) {
				if (!indexed(_state.w[index]))
					return false;
			} else if (code == 1 || code == 3) {
				number(_state.v[code == 1 ? index : _state.v[index]]);
			} else {
				return false;
			}
		} else {
			_ink = kWhite;
			if (!string(text, program.end()))
				return false;
		}
	}
	return false;
}

bool SceneText::drawWheels(const WordWheels &wheels, uint mask) {
	for (uint side = 1; side <= 2; ++side) {
		if (!(mask & side))
			continue;
		const bool left = side == WordWheels::kLeft;
		const bool focused = side == wheels.focus();
		const uint end = left ? kLeftEnd : (_state.scene == kSceneCount ? kFinalRightEnd : kRightEnd);
		for (uint row = 0; row < 3; ++row) {
			const byte *text = _scene.word(left, wheels.word((WordWheels::Focus)side, row));
			if (!text)
				return false;
			_column = left ? kTextStart : kRightColumn;
			_row = kFirstWheelRow + 2 * row;
			_ink = row == 1 ? (focused ? 6 : 5) : (focused ? 4 : 1);
			if (!string(text, _scene.program.end()))
				return false;
			_ink = kWhite;
			const uint padding = (byte)(end - _column) / 2;
			for (uint i = 0; i < padding; ++i)
				glyph(kBlank);
		}
	}
	return true;
}

} // namespace Scripts

} // namespace Labyrinth
