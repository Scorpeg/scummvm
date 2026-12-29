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

#ifndef LABYRINTH_PRESENTATION_H
#define LABYRINTH_PRESENTATION_H

#include "labyrinth/shared/graphics/planar.h"
#include "labyrinth/shared/loaders/d88.h"
#include "labyrinth/shared/loaders/scene_data.h"

namespace Labyrinth {

namespace Scripts {

class Presentation {
public:
	enum Mode { kTitle, kIntro, kGame, kBlank };
	enum Sequence { kOpening = 1, kEnding, kTimeout };
	enum { kColors = PlanarScreen::kTileMagenta + 1, kGlyphHeight = 8, kFontSize = 256 * kGlyphHeight };

	bool load(const SceneMedia &media, Common::Platform platform);
	static bool loadFont(const Common::Archive &files, Common::Platform platform, Data &font);
	bool drawTitle(PlanarScreen &screen, const Data &font) const;
	bool loadSequence(const SceneMedia &media, Sequence sequence, PictureSequence &player) const;
	static void palette(Mode mode, byte *rgb);
	const Data &driver() const { return _driver; }

	const Data &credits() const { return _credits; }

private:
	Data _driver;
	Data _title;
	Data _credits;
};

} // namespace Scripts

} // namespace Labyrinth

#endif
