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

#ifndef LABYRINTH_CHARACTER_H
#define LABYRINTH_CHARACTER_H

#include "labyrinth/resources.h"

namespace Common {
class Archive;
}
namespace Labyrinth {

struct ComponentTransition {
	byte nextState, graphicState, frameId;
	uint16 frameOffset;
	bool visible;
};

class CharacterResource {
public:
	bool load(const Common::Archive &media, const char *name, uint capacity = 65535);

	bool transition(byte component, byte action, byte previousState, ComponentTransition &out) const;

	bool resolveFrame(byte component, byte graphicState, ComponentTransition &out) const;
	const Bytes &payload() const { return _payload; }

private:
	Bytes _payload;
};

} // namespace Labyrinth

#endif
