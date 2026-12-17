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

namespace Labyrinth {

namespace {

enum {
	kAddressSpace = 65536,
	kPublisherOffset = 0x80,
	kHiresPageSize = 8192,
	kTitleOffset = 0x32a,
	kTitlePayload = 0xaf8,
	kTitleDataSize = 0xb00,
	kMapHeaderSize = 0x200,
	kMapTileSize = 0x800,
	kMapCellSize = 0xf00,
	kMapOverlay = 0x10f,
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

bool AppleLoader::loadStartup(AppleStartup &result) const {
	AppleStartup data;
	Bytes boot, title;
	if (!readMember("BOOT", boot) || boot.size() != kPublisherOffset + kHiresPageSize ||
		!readMember("DASBOOT", title) || title.size() <= kTitleOffset ||
		!unpackResource(&title[kTitleOffset], title.size() - kTitleOffset, data.title) ||
		data.title.size() != kTitlePayload ||
		!readMember("LB", data.resident) || !readMember("DS", data.slots) || !readMember("TX", data.text))
		return false;

	data.publisher.assign(boot.begin() + kPublisherOffset, boot.end());
	data.title.resize(kTitleDataSize);
	memset(&data.title[kTitlePayload], 0, kTitleDataSize - kTitlePayload);
	result = data;
	return true;
}

bool AppleLoader::loadRoom(char suffix, AppleRoom &room) const {
	const char mapName[] = {'M', suffix, 0};
	AppleRoom data;
	Bytes packed;
	if (!readMember(mapName, packed) || !unpackResource(packed.data(), packed.size(), data.map) ||
		data.map.size() < kMapHeaderSize + kMapTileSize || data.map.size() > kMapHeaderSize + kMapTileSize + kMapCellSize)
		return false;

	const char overlayName[] = {'U', char(data.map[kMapOverlay]), 0};
	if (!readMember(overlayName, data.overlay) || data.overlay.size() <= kOverlayEntry)
		return false;
	room = data;
	return true;
}

} // namespace Labyrinth
