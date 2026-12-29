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

#ifndef LABYRINTH_SCENE_TEXT_H
#define LABYRINTH_SCENE_TEXT_H

#include "labyrinth/shared/game/word_wheels.h"
#include "labyrinth/shared/graphics/planar.h"

namespace Labyrinth {

namespace Scripts {

class SceneText {
public:
	SceneText(PlanarScreen &screen, const SceneData &scene, const ScriptState &state);
	virtual ~SceneText() = default;
	void clearRows();
	bool drawError(bool sharp, bool page);
	bool drawSlot(bool sharp, bool saving, bool selected);
	bool drawTime(bool sharp);
	bool drawItem(byte column, byte row, byte code, byte count);
	bool print(const Data &program, uint pos);
	bool drawWheels(const WordWheels &wheels, uint mask);
	bool drawString(const byte *text, uint size, byte x, byte y, byte ink);

protected:
	PlanarScreen &_screen;
	const SceneData &_scene;
	const ScriptState &_state;

	virtual void paintGlyph(const byte *glyph, byte column, byte row, byte ink) = 0;
	virtual byte lineStart() const { return 2; }
	byte _margin = 0;

private:
	byte _column = 0;
	byte _row = 0;
	byte _ink = 0;

	void glyph(byte code);
	void number(byte value);
	bool string(const byte *&text, const byte *end);
	bool indexed(byte selector);
};

} // namespace Scripts

} // namespace Labyrinth

#endif
