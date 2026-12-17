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

#include "labyrinth/loaders/apple2.h"

#include "common/archive.h"
#include "common/endian.h"
#include "common/ptr.h"
#include "common/stream.h"
#include "common/util.h"

#include "labyrinth/game/character.h"
#include "labyrinth/loaders/decode.h"

namespace Labyrinth {

namespace {

enum {
	kAddressSpace = 65536,
	kPublisherOffset = 0x80,
	kHiresPageSize = 8192,
	kRecordsOffset = 0x2a1,
	kShufflePrefix = 0x700,
	kDiskKey = 0xb8,
	kLoaderKey = 0xfe,
	kGeneratorKey = 0x2f,
	kDictionaryOffset = 0x188,
	kFontOffset = 0x65e,
	kFontSize = 4096,
	kBankOffset = 0x22d1,
	kPatternsOffset = kBankOffset + 0x51,
	kInkOffsets = kBankOffset + 0x9a9,
	kInkCount = 16,
	kTitleOffset = 0x32a,
	kTitlePayload = 0xaf8,
	kTitleDataSize = 0xb00,
	kMapHeaderSize = 0x200,
	kMapTileSize = 0x800,
	kMapCellSize = 0xf00,
	kMapOverlay = kRoomProgramName + 1,
	kSceneNames = 0x3340,
	kActorNames = 0x337f,
	kActorCount = 14,
	kCardsOffset = 0x3583,
	kCardsSize = 1601,
	kBlockSize = 256,
	kOverlayEntry = 0x186,
	kPackedCapacity = 0x2000,
	kPackedHeader = 4,
	kRepeatByte = 0x40,
	kRepeatPattern = 0x80,
	kPatternLength = 0x1f
};

const byte kFillBytes[] = {0, 0x55, 0xaa, 0xff};

} // namespace

bool AppleLoader::readMember(const char *name, Bytes &bytes) const {
	Common::ScopedPtr<Common::SeekableReadStream> file(_media.createReadStreamForMember(Common::Path(name)));
	if (!file || file->size() <= 0 || file->size() > kAddressSpace)
		return false;
	bytes.resize(file->size());
	return file->read(bytes.data(), bytes.size()) == bytes.size() && !file->err();
}

bool AppleLoader::unpackResource(const byte *packed, uint size, Bytes &output) {
	if (size < kPackedHeader || size > kPackedCapacity || READ_LE_UINT16(packed) != size)
		return false;
	const uint length = READ_LE_UINT16(packed + 2);
	if (!length || length > kPackedCapacity)
		return false;

	Bytes data;
	data.resize(length);
	uint pos = kPackedHeader;
	uint dest = 0;
	while (dest < length) {
		if (pos == size)
			return false;
		const byte token = packed[pos++];
		const uint mask = token < kRepeatPattern ? kRepeatByte - 1 : kPatternLength;
		const uint count = MIN<uint>((token & mask) + 1, length - dest);
		if (token < kRepeatByte) {
			if (count > size - pos)
				return false;
			memcpy(&data[dest], packed + pos, count);
			pos += count;
		} else {
			if (token < kRepeatPattern && pos == size)
				return false;
			const byte value = token < kRepeatPattern ? packed[pos++] :
				kFillBytes[(token - kRepeatPattern) / (kPatternLength + 1)];
			memset(&data[dest], value, count);
		}
		dest += count;
	}
	output.swap(data);
	return true;
}

bool AppleStartup::selectSlot(uint slot, bool restart, GameState &state) const {
	if (slot >= kSlotCount)
		return false;
	state = roster[restart ? kSlotCount - 1 : slot];
	if (restart)
		state.restartAppleSlot();
	return true;
}

bool AppleLoader::loadStartup(AppleStartup &result) const {
	AppleStartup data;
	Bytes boot, title, shuffle;
	if (!readMember("BOOT", boot) || boot.size() != kPublisherOffset + kHiresPageSize ||
		!readMember("SHUFFLE", shuffle) || shuffle.size() < kCardsOffset + kCardsSize ||
		!readMember("DASBOOT", title) || title.size() <= kTitleOffset ||
		!unpackResource(&title[kTitleOffset], title.size() - kTitleOffset, data.title) ||
		data.title.size() != kTitlePayload ||
		!readMember("LB", data.resident) || !readMember("DS", data.slots) || !readMember("TX", data.text))
		return false;

	for (uint slot = 0; slot < kSlotCount; ++slot) {
		const Common::String name = Common::String::format("STATUS %u", slot);
		Bytes status;
		if (!readMember(name.c_str(), status) || !data.roster[slot].restoreAppleSlot(status))
			return false;
	}

	data.publisher.assign(boot.begin() + kPublisherOffset, boot.end());
	data.titleRecords.assign(title.begin() + kRecordsOffset, title.begin() + kTitleOffset);
	decodePages(shuffle.data(), kShufflePrefix, kDiskKey, kLoaderKey, kGeneratorKey);
	data.dictionary.assign(shuffle.begin() + kDictionaryOffset, shuffle.begin() + kFontOffset);
	data.cards.assign(shuffle.begin() + kCardsOffset, shuffle.begin() + kCardsOffset + kCardsSize);
	data.font.assign(shuffle.begin() + kFontOffset, shuffle.begin() + kFontOffset + kFontSize);
	data.patterns.assign(shuffle.begin() + kPatternsOffset, shuffle.begin() + kPatternsOffset + kInkCount * 4);
	data.inkOffsets.assign(shuffle.begin() + kInkOffsets, shuffle.begin() + kInkOffsets + kInkCount);
	data.title.resize(kTitleDataSize);
	memset(&data.title[kTitlePayload], 0, kTitleDataSize - kTitlePayload);
	result = data;
	return true;
}

char AppleStartup::mapSuffix(byte scene) const {
	if (scene > kFinalConfrontation || scene == kWallOfHands || resident.size() <= uint(kSceneNames + scene))
		return 0;
	return resident[kSceneNames + scene];
}

bool AppleLoader::readMap(char suffix) const {
	if (_mapSuffix == suffix && !_expandedMap.empty())
		return true;
	const char name[] = {'M', suffix, 0};
	Bytes packed, map;
	if (!readMember(name, packed) || !unpackResource(packed.data(), packed.size(), map) ||
		map.size() <= kMapHeaderSize + kMapTileSize || map.size() > kMapHeaderSize + kMapTileSize + kMapCellSize ||
		map.size() % kBlockSize || map[kBlockName] != 'P' || map[kBlockName + 1] != suffix ||
		map[kRoomProgramName] != 'U' || map[kMapShift] >= kRowMasks - kColumnMasks)
		return false;
	_expandedMap.swap(map);
	_mapSuffix = suffix;
	return true;
}

bool AppleLoader::loadMap(char suffix, Bytes &map) const {
	if (!readMap(suffix))
		return false;
	map.assign(_expandedMap.begin(), _expandedMap.begin() + kMapSize);
	return true;
}

bool AppleLoader::loadTiles(char suffix, Bytes &blocks, Bytes &glyphs) const {
	if (!readMap(suffix))
		return false;
	const byte *tiles = _expandedMap.data() + kMapHeaderSize;
	glyphs.assign(tiles, tiles + kMapTileSize);
	blocks.assign(tiles + kMapTileSize, _expandedMap.data() + _expandedMap.size());
	return true;
}

bool AppleLoader::loadCharacter(const char *name, CharacterResource &actor) const {
	Bytes bytes;
	return readMember(name, bytes) && actor.setPayload(bytes);
}

bool AppleLoader::loadAvatar(byte suffix, CharacterResource &actor) const {
	const char name[] = {'A', char(suffix), 0};
	return loadCharacter(name, actor);
}

bool AppleLoader::loadNpc(const AppleStartup &data, byte npc, CharacterResource &actor) const {
	if (!npc)
		return true;
	const uint offset = kActorNames + npc * kMemberNameSize;
	if (npc >= kActorCount || offset + kMemberNameSize > data.resident.size())
		return false;
	const char name[] = {char(data.resident[offset]), char(data.resident[offset + 1]), 0};
	return loadCharacter(name, actor);
}

bool AppleLoader::loadRoom(char suffix, AppleRoom &room) const {
	if (!readMap(suffix))
		return false;
	const char overlayName[] = {'U', char(_expandedMap[kMapOverlay]), 0};
	Bytes overlay;
	if (!readMember(overlayName, overlay) || overlay.size() <= kOverlayEntry)
		return false;
	room.map = _expandedMap;
	room.overlay.swap(overlay);
	return true;
}

} // namespace Labyrinth
