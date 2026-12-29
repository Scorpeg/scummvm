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

#ifndef LABYRINTH_X1_TEXT_H
#define LABYRINTH_X1_TEXT_H

#include "labyrinth/shared/graphics/scene_text.h"

namespace Labyrinth {

namespace X1 {

struct SoundService;

class Text : public Scripts::SceneText {
public:
	Text(Scripts::PlanarScreen &screen, const Scripts::SceneData &data, const Scripts::ScriptState &state,
		 SoundService *sound = nullptr) : SceneText(screen, data, state), _sound(sound) {}

private:
	SoundService *_sound;
	void paintGlyph(const byte *glyph, byte column, byte row, byte ink) override;
	byte lineStart() const override;
};

} // namespace X1

} // namespace Labyrinth

#endif
