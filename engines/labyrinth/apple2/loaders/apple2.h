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

#ifndef LABYRINTH_APPLE2_H
#define LABYRINTH_APPLE2_H

#include "labyrinth/shared/game/state.h"
#include "labyrinth/shared/loader.h"

namespace Common {

class Archive;

} // namespace Common

namespace Labyrinth {

class AppleSpeaker;

struct AppleStartup {
	Bytes shuffle;
	Bytes publisher;
	Bytes title;
	Bytes titleRecords;
	Bytes font;
	Bytes dictionary;
	Bytes patterns;
	Bytes inkOffsets;
	Bytes resident;
	Bytes slots;
	Bytes lossMusic;
	Bytes cards;
	Bytes text;
	GameState roster[kSlotCount];

	char mapSuffix(byte scene) const;
	bool prepareRoomText(ResidentImage &image) const;
	bool prepareScenes(ResidentImage &image) const;
	bool prepareTown(ResidentImage &image, Bytes &out) const;
	bool selectSlot(uint slot, bool restart, GameState &state) const;
};

struct AppleRoom {
	Bytes map;
	Bytes overlay;
};

class AppleLoader : public SceneLoader {
public:
	explicit AppleLoader(const Common::Archive &media, AppleSpeaker *speaker = nullptr) : _media(media), _speaker(speaker) {}

	bool loadStartup(AppleStartup &result) const;
	bool supportsRoom(byte suffix) const override;
	bool loadMap(char suffix, Bytes &map) const override;
	bool loadTiles(char suffix, Bytes &blocks, Bytes &glyphs) const override;
	bool loadOverlay(const char *name, Bytes &program, RoomTextMap *aliases = nullptr) const override;
	bool loadObjects(const char *name, Bytes &objects) const override;
	bool loadRoom(char suffix, AppleRoom &room) const;
	static bool readMessage(const Bytes &lb, const Bytes &shuffle, byte id, Bytes &result);
	static bool expandSpeech(const Bytes &lb, const Bytes &source, uint &pos, uint end, Bytes &out, uint limit);
	static bool unpackResource(const byte *packed, uint size, Bytes &output);

private:
	const Common::Archive &_media;
	AppleSpeaker *_speaker;

	mutable Bytes _expandedMap;
	mutable char _mapSuffix = 0;

	bool loadRoomProgram(const char *name, Bytes &program, RoomTextMap *aliases) const;
	bool readMap(char suffix) const;
	bool loadCharacter(const char *name, CharacterResource &actor, uint capacity) const override;
	bool readMember(const char *name, Bytes &bytes) const;
};

} // namespace Labyrinth

#endif
