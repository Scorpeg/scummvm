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

#ifndef LABYRINTH_LOADER_C64_H
#define LABYRINTH_LOADER_C64_H

#include "labyrinth/loader.h"

namespace Common {
class Archive;
}

namespace Labyrinth {

struct StartupData;

class C64Loader : public SceneLoader {
public:
	explicit C64Loader(const Common::Archive &media) : _media(media) {}

	bool loadStartup(StartupData &result) const;
	bool loadLossMusic(Bytes &music) const;
	bool loadCastleWheel(Bytes &wheel) const;
	bool loadMap(char suffix, Bytes &map) const override;
	bool loadTiles(char suffix, Bytes &blocks, Bytes &glyphs) const override;
	bool loadOverlay(const char *name, Bytes &program) const override;
	bool loadObjects(const char *name, Bytes &objects) const override;
	bool loadSceneAvatar(ResidentImage &image, byte suffix, CharacterResource &avatar) const override;
	bool loadSceneNpc(ResidentImage &image, byte npc, CharacterResource &body) const override;
	bool loadCharacter(const char *name, CharacterResource &actor, uint capacity = 65535) const;

private:
	bool readProgram(const char *name, Bytes &program) const;
	bool readPacked(const char *name, Bytes &data) const;

	const Common::Archive &_media;
};

} // namespace Labyrinth

#endif
