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

#ifndef LABYRINTH_RENDERER_C64_H
#define LABYRINTH_RENDERER_C64_H

#include "labyrinth/shared/renderer.h"

class OSystem;

namespace Labyrinth {

struct ResidentVideo;

class C64Renderer : public Renderer {
public:
	explicit C64Renderer(const ResidentVideo &video) : _video(video) {}

	bool renderCard(Bytes &pixels) const override;
	bool renderRoom(const WordWheels *wheel, Bytes &pixels) const override;
	bool renderTown(const WordWheels *wheel, Bytes &pixels) const override;

	static bool renderSlots(const SlotRoster &roster, const Bytes &bank, Bytes &pixels);
	static bool renderPublisher(const Bytes &prg, Bytes &pixels);
	static bool renderLogoBitmap(const Bytes &bitmap, Bytes &pixels);
	static bool overlayLogoSprite(const Bytes &prg, byte sprite, Bytes &pixels);
	static bool renderTitle(const Bytes &screen, const Bytes &font, Bytes &pixels);
	static void renderWheelRows(const Bytes &bank, const byte *cells, const byte *colors, Bytes &pixels);

	static void setupScreen(OSystem &system);
	static void setPalette(OSystem &system);
	static void copyToScreen(OSystem &system, const Bytes &pixels);
	void drawActors(Bytes &pixels) const;

private:
	const ResidentVideo &_video;
	bool drawPlayfield(Bytes &pixels) const;
	void drawWheel(const WordWheels *wheel, Bytes &pixels) const;
};

} // namespace Labyrinth

#endif
