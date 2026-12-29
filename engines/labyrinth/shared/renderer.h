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

class Renderer {
public:
	virtual ~Renderer() {}

	virtual bool renderCard(Bytes &pixels) const = 0;
	virtual bool renderRoom(const WordWheels *wheel, Bytes &pixels) const = 0;
	virtual bool renderTown(const WordWheels *wheel, Bytes &pixels) const = 0;
};

} // namespace Labyrinth

#endif
