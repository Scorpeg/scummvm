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

#ifndef LABYRINTH_MSX_INTRO_H
#define LABYRINTH_MSX_INTRO_H

#include "labyrinth/msx/graphics/pages.h"

namespace Labyrinth {

namespace MSX2 {

class IntroArt {
public:
	explicit IntroArt(Bytes opening) : _opening(opening) {}

	void loadLettering(Pages &pages) const;
	void drawBackdrop(Pages &pages) const;
	void startSpeech(Pages &pages) const;
	uint drawPose(Pages &pages, uint offset = 0) const;
	static void scrollTitle(Pages &pages);
	static void printCharacter(Pages &pages, byte code, uint16 &x, uint16 &y);

private:
	Bytes _opening;
};

} // namespace MSX2

} // namespace Labyrinth

#endif
