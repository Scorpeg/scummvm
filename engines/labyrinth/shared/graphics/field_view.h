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

#ifndef LABYRINTH_SCRIPT_VIEW_H
#define LABYRINTH_SCRIPT_VIEW_H

#include "labyrinth/shared/game/field.h"
#include "labyrinth/shared/graphics/planar.h"

namespace Labyrinth {

namespace X1 {

class DrawClock;

} // namespace X1

namespace Scripts {

class FieldView {
public:
	FieldView(PlanarScreen &screen, Common::Platform platform, X1::DrawClock *clock = nullptr);
	bool drawMap(const SceneData &data, const Field &field, byte layer, uint camera);
	bool beginGrid(Field &field);
	void removeFallMark();
	void clearMarkers();
	void drawMarkers(const SceneData &data, const Field &field, byte scene, byte layer);
	void drawActors(Field &field, byte layer, uint camera);
	void drawActor(Actor &actor, uint camera);

private:
	PlanarScreen &_screen;
	bool _sharp;
	X1::DrawClock *_clock;
	bool _fallVisible = false;
	byte _underlay[2][8][PlanarScreen::kPlanes] = {};
	void blend(uint x, uint y, const byte *source, byte flags);
};

} // namespace Scripts

} // namespace Labyrinth

#endif
