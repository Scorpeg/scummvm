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

#ifndef LABYRINTH_LOADER_H
#define LABYRINTH_LOADER_H

#include "labyrinth/shared/resources.h"

namespace Labyrinth {

class CharacterResource;

class SceneLoader {
public:
	virtual ~SceneLoader() {}

	virtual bool supportsRoom(byte suffix) const { return true; }
	virtual bool loadMap(char suffix, Bytes &map) const = 0;
	virtual bool loadTiles(char suffix, Bytes &blocks, Bytes &glyphs) const = 0;
	virtual bool loadOverlay(const char *name, Bytes &program, RoomTextMap *aliases = nullptr) const = 0;
	virtual bool loadObjects(const char *name, Bytes &objects) const = 0;
	bool loadSceneAvatar(ResidentImage &image, byte suffix, CharacterResource &avatar) const;
	bool loadSceneNpc(ResidentImage &image, byte npc, CharacterResource &body) const;

protected:
	virtual bool loadCharacter(const char *name, CharacterResource &actor, uint capacity) const = 0;
};

} // namespace Labyrinth

#endif
