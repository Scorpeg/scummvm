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

#include "common/endian.h"
#include "common/ptr.h"
#include "common/stream.h"
#include "labyrinth/shared/game/interpreter.h"
#include "labyrinth/shared/loaders/scene_data.h"

namespace Labyrinth {

namespace Scripts {

namespace {

enum {
	kComBase = 0x100,
	kFinalTrack = 4,
	kPcSoundTable = 0x3b79 - kComBase,
	kSharpSoundTable = 0x2c89 - kComBase,
	kSummonOffset = 0x2b00,
	kPcMarker = 0x138d - kComBase,
	kSharpMarker = 0x0356 - kComBase,
	kMonsterRow = 138,
	kMonsterHeader = 10,
	kMonsterSize = 16,
	kItemRow = 41,
	kItemHeader = 5,
	kItemSize = 9,
	kFirstItem = 9,
	kContactRow = 173,
	kContactSize = 6,
	kSpawnOffset = 97,
	kSpawnBytes = 48,
	kEndList = 0xff,
	kCellBytes = 12,
	kFrameHeader = 4,
	kMonsterBase = 0x20,
	kWordMaskBits = 8 * 8,
	kGlyphData = 224 * 16
};

struct Vocabulary {
	uint right;
	uint left;
};

const Vocabulary kPcWords = {0x03b7 - kComBase, 0x042a - kComBase};
const Vocabulary kSharpWords = {0x3d00 - kComBase, 0x3d73 - kComBase};
const Vocabulary kPcFinalWords = {0x0203 - kComBase, 0x01e0 - kComBase};
const Vocabulary kSharpFinalWords = {0x1733 - kComBase, 0x1710 - kComBase};

bool recordEnd(const Data &data, uint pos, uint limit, uint &end) {
	if (pos + 2 > limit)
		return false;
	const uint size = READ_LE_UINT16(&data[pos]);
	end = pos + size;
	return size >= 2 && end <= limit;
}

} // namespace

bool Shape::read(const Data &data, uint &pos) {
	uint end;
	if (!recordEnd(data, pos, data.size(), end))
		return false;

	poses.clear();
	pos += 2;
	while (pos < end) {
		uint stop;
		if (!recordEnd(data, pos, end, stop))
			return false;
		poses.resize(poses.size() + 1);
		pos += 2;
		if (pos == stop)
			continue;

		const uint count = data[pos++] + 1;
		for (uint i = 0; i < count; ++i) {
			uint next;
			if (!recordEnd(data, pos, stop, next) || next - pos < kFrameHeader)
				return false;
			Frame frame;
			frame.width = data[pos + 2];
			frame.height = data[pos + 3];
			pos += kFrameHeader;
			if (!frame.width || !frame.height || next - pos != frame.width * frame.height * kCellBytes)
				return false;
			frame.cells = Data(&data[pos], next - pos);
			poses.back().push_back(Common::move(frame));
			pos = next;
		}
		if (pos != stop)
			return false;
	}
	return !poses.empty();
}

bool SceneData::loadRecord(const Common::Archive &files, const Common::String &name, Data &data) const {
	Common::ScopedPtr<Common::SeekableReadStream> stream(files.createReadStreamForMember(Common::Path(name)));
	if (!stream || stream->size() <= 0 || stream->size() > 0xffff)
		return false;
	data.resize(stream->size());
	return stream->read(data.data(), data.size()) == data.size();
}

bool SceneData::load(const Common::Archive &files, Common::Platform platform, byte scene) {
	if (!scene || scene > kSceneCount)
		return false;

	*this = SceneData();
	const bool sharp = platform == Common::kPlatformSharpX1;
	const bool finale = scene == kSceneCount;
	const uint index = scene - 1;
	const char suffix = 'A' + index;
	const Vocabulary &words = finale ? (sharp ? kSharpFinalWords : kPcFinalWords) : (sharp ? kSharpWords : kPcWords);
	_words[0] = words.right;
	_words[1] = words.left;
	if (!loadRecord(files, finale ? "LMAIN20.COM" : "LMAIN.COM", program) ||
		!loadRecord(files, Common::String::format("SCENE%c.COM", suffix), script) ||
		!loadRecord(files, Common::String::format("TMAPBLK%c.DAT", suffix), map) ||
		!loadRecord(files, "SCNINITB.COM", init) || !loadRecord(files, "PANEL.DAT", panel) ||
		!loadRecord(files, "FONT.COM", font) || font.size() < kGlyphData)
		return false;
	for (uint side = 0; side < ARRAYSIZE(_words); ++side) {
		uint pos = _words[side];
		do {
			while (pos < program.size() && program[pos])
				++pos;
			if (++pos >= program.size() || ++wordCount[side] > kWordMaskBits)
				return false;
		} while (program[pos]);
	}
	if (finale)
		return loadRecord(files, "SCENE20.DAT", picture) && loadRecord(files, "FUKUROU.DAT", owl) &&
			   readSound(files, index, sharp);

	Data shapes;
	for (uint i = 0; i < 2; ++i) {
		uint pos = 0;
		if (!loadRecord(files, i ? "CHR2.DAT" : "CHR1.DAT", shapes) || !characters[i].read(shapes, pos))
			return false;
		if (!i) {
			pos = kSummonOffset;
			if (!summoned.read(shapes, pos))
				return false;
			pos = sharp ? kSharpMarker : kPcMarker;
			if (!marker.read(program, pos))
				return false;
		}
	}

	return readMonsters(files, index) && readItems(files, index) && readContacts(files, index) &&
		   readSound(files, index, sharp);
}

const byte *SceneData::word(bool left, uint index) const {
	uint pos = _words[left];
	while (pos < program.size()) {
		const uint start = pos;
		while (pos < program.size() && program[pos])
			++pos;
		if (pos == program.size())
			break;
		if (!index--)
			return &program[start];
		++pos;
	}
	return nullptr;
}

bool SceneData::readMonsters(const Common::Archive &files, uint index) {
	Data table;
	Data bank;
	uint start = kMonsterRow * index;
	if (!loadRecord(files, "B.COM", table) || start + kMonsterHeader > table.size())
		return false;
	const byte *row = &table[start];
	const uint count = row[kMonsterHeader - 1];
	if (count > 8 || start + kMonsterHeader + count * kMonsterSize > table.size())
		return false;
	for (uint i = 0; row[i] != kEndList; ++i) {
		if (i >= kMonsterHeader - 2)
			return false;
		const char suffix = kMonsterBase + row[i];
		if (suffix < 'A' || suffix > 'Z' || !loadRecord(files, Common::String::format("MONSTER%c.DAT", suffix), bank))
			return false;
		uint pos = 1;
		for (uint n = 0; n < bank[0]; ++n) {
			Shape shape;
			if (!shape.read(bank, pos))
				return false;
			monsters.push_back(Common::move(shape));
		}
	}
	for (uint i = 0; i < count; ++i) {
		const byte *r = row + kMonsterHeader + kMonsterSize * i;
		if (r[2] >= monsters.size())
			return false;
		Placement actor = {(byte)(i + 1), r[2], r[4], r[5], READ_LE_UINT16(r + 6), r[8], r[12],
						   r[3], r[1], r[10], r[11], r[13], r[9], r[14], (byte)(r[15] + 16)};
		placements.push_back(actor);
	}
	return true;
}

bool SceneData::readItems(const Common::Archive &files, uint index) {
	Data table;
	Data bank;
	const uint start = kItemRow * index;
	if (!loadRecord(files, "A.COM", table) || start + kItemRow > table.size() ||
		!loadRecord(files, "ITEMFILE.DAT", bank))
		return false;
	const byte *row = &table[start];
	if (row[4] > 4)
		return false;
	for (uint i = 0; row[i] != kEndList; ++i) {
		if (i >= 3)
			return false;
		uint pos = 0;
		for (uint n = 0; n < row[i]; ++n) {
			if (!recordEnd(bank, pos, bank.size(), pos))
				return false;
		}
		Shape shape;
		if (!shape.read(bank, pos))
			return false;
		items.push_back(Common::move(shape));
	}
	for (uint i = 0; i < row[4]; ++i) {
		const byte *r = row + kItemHeader + kItemSize * i;
		if (r[1] >= items.size())
			return false;
		Placement item = {(byte)(kFirstItem + i), r[1], r[2], r[3], READ_LE_UINT16(r + 4), r[6], r[0],
						  4, 0, 0, 0, 0, r[7], r[8], 0};
		placements.push_back(item);
	}
	return true;
}

bool SceneData::readContacts(const Common::Archive &files, uint index) {
	Data data;
	const uint start = kContactRow * index;
	if (!loadRecord(files, "TUNNEL.COM", data) || start + kContactRow > data.size())
		return false;
	const byte *row = &data[start];
	spawnPoints = Data(row + kSpawnOffset, kSpawnBytes);
	const uint tiles = kSpawnOffset + kSpawnBytes;
	contactTiles = Data(row + tiles, kContactRow - tiles);
	for (uint pos = 0; pos < kSpawnOffset; pos += kContactSize) {
		const byte *r = row + pos;
		if (r[0] == kEndList)
			return true;
		if (pos + kContactSize > kSpawnOffset)
			return false;
		Contact contact = {r[0], r[1], r[2], r[3], r[4], r[5]};
		contacts.push_back(contact);
	}
	return false;
}

bool SceneData::readSound(const Common::Archive &files, uint index, bool sharp) {
	const uint table = sharp ? kSharpSoundTable : kPcSoundTable;
	const bool finale = index == kSceneCount - 1;
	if (!finale && table + index >= program.size())
		return false;
	const byte selector = finale ? 0 : program[table + index];
	Data bank;
	if (!loadRecord(files, Common::String::format("PBGM0%d.DAT", selector & 15), bank))
		return false;
	const uint pos = finale ? (uint)kFinalTrack : (byte)((int8)selector >> 2);
	if (pos + 4 > bank.size())
		return false;
	const uint offset = READ_LE_UINT16(&bank[pos]);
	const uint length = READ_LE_UINT16(&bank[pos + 2]);
	if (!length || offset + length > bank.size())
		return false;
	sound = Data(&bank[offset], length);
	return true;
}

} // namespace Scripts

} // namespace Labyrinth
