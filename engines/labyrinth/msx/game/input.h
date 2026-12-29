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

#ifndef LABYRINTH_MSX_INPUT_H
#define LABYRINTH_MSX_INPUT_H

#include "common/events.h"
#include "labyrinth/metaengine.h"
#include "labyrinth/msx/game/wheels.h"

namespace Labyrinth {

namespace MSX2 {

class Input {
public:
	void handleEvent(const Common::Event &event);
	ControlSample sample() const;

private:
	bool _held[kActionCount] = {};
};

} // namespace MSX2

} // namespace Labyrinth

#endif
