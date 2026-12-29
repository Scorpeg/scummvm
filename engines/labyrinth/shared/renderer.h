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

#ifndef LABYRINTH_RENDERER_H
#define LABYRINTH_RENDERER_H

#include "labyrinth/shared/resources.h"

namespace Labyrinth {

class WordWheels;

struct ResidentVideo;

class Renderer {
public:
	explicit Renderer(const ResidentVideo &video) : _video(video) {}

	virtual ~Renderer() {}

	bool renderCard(Bytes &pixels) const;
	bool renderRoom(const WordWheels *wheel, Bytes &pixels) const;
	bool renderTown(const WordWheels *wheel, Bytes &pixels) const;
	static void renderWheelRows(const Bytes &bank, const byte *cells, const byte *colors, Bytes &pixels);

protected:
	enum {
		kViewLeft = 7,
		kViewColumns = 38,
		kViewRight = kViewLeft + kViewColumns * 8
	};

	const ResidentVideo &_video;
	static void clearFrame(Bytes &pixels);
	static void drawRows(const Bytes &font, const byte *cells, const byte *colors, byte ink, uint top, uint count, Bytes &pixels);

private:
	virtual void drawActors(Bytes &pixels) const = 0;
	bool drawPlayfield(Bytes &pixels) const;
	void drawWheel(const WordWheels *wheel, Bytes &pixels) const;
};

} // namespace Labyrinth

#endif
