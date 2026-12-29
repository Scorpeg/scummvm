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

#include "common/algorithm.h"
#include "common/endian.h"
#include "common/md5.h"
#include "common/memstream.h"
#include "common/ptr.h"

#include "engines/advancedDetector.h"
#include "labyrinth/shared/loaders/d88.h"

namespace Labyrinth {

namespace {

enum {
	kTrackCount = 80,
	kTrackTable = 32,
	kLengthField = 28,
	kHeaderSize = 688,
	kSectorHeader = 16,
	kSectorSize = 256,
	kSectorCount = 16,
	kTrackSize = kSectorCount * kSectorSize,
	kStoredTrack = kSectorCount * (kSectorHeader + kSectorSize),
	kImageSize = kHeaderSize + kTrackCount * kStoredTrack,
	kSystemSize = 4 * kTrackSize,
	kBlockSize = 2048,
	kBlockCount = (kTrackCount * kTrackSize - kSystemSize) / kBlockSize,
	kRowSize = 32,
	kRecordSize = 128,
	kExtentSize = 128 * kRecordSize,
	kDeleted = 0xe5,
	kSlotBytes = 1024,
	kSaveTrack = 3,
	kInitialTrack = 2,
	kSlotLimit = 4
};

bool matches(const Common::Archive &archive, const ADGameFileDescription &file) {
	Common::ScopedPtr<Common::SeekableReadStream> stream(archive.createReadStreamForMember(Common::Path(file.fileName)));
	return stream && stream->size() == file.fileSize && Common::computeStreamMD5AsString(*stream) == file.md5;
}

Common::SeekableReadStream *copyBytes(const byte *source, uint size) {
	Common::MemoryReadStream stream(source, size);
	return stream.readStream(size);
}

} // namespace

D88Archive *D88Archive::open(Common::SeekableReadStream &stream, Common::Platform platform) {
	if (platform != Common::kPlatformPC88 && platform != Common::kPlatformSharpX1)
		return nullptr;

	Common::ScopedPtr<D88Archive> archive(new D88Archive());
	if (!archive->readTracks(stream) || !archive->readDirectory(platform == Common::kPlatformPC88))
		return nullptr;

	return archive.release();
}

bool D88Archive::readTracks(Common::SeekableReadStream &stream) {
	byte header[kHeaderSize];
	if (stream.size() != kImageSize || !stream.seek(0) || stream.read(header, sizeof(header)) != sizeof(header))
		return false;
	if (READ_LE_UINT32(header + kLengthField) != kImageSize)
		return false;

	_data.resize(kTrackCount * kTrackSize);
	bool tracks[kTrackCount] = {};
	for (uint track = 0; track < kTrackCount; ++track) {
		uint32 offset = READ_LE_UINT32(header + kTrackTable + track * 4);
		if (offset < kHeaderSize || offset > kImageSize - kStoredTrack || (offset - kHeaderSize) % kStoredTrack)
			return false;
		uint index = (offset - kHeaderSize) / kStoredTrack;
		if (tracks[index] || !stream.seek(offset))
			return false;
		tracks[index] = true;

		bool sectors[kSectorCount] = {};
		for (uint i = 0; i < kSectorCount; ++i) {
			byte info[kSectorHeader];
			if (stream.read(info, sizeof(info)) != sizeof(info))
				return false;
			if (info[0] != track / 2 || info[1] != track % 2 || !info[2] || info[2] > kSectorCount ||
				info[3] != 1 || READ_LE_UINT16(info + 4) != kSectorCount || info[7] || info[8] ||
				READ_LE_UINT16(info + 14) != kSectorSize)
				return false;

			uint sector = info[2] - 1;
			if (sectors[sector])
				return false;
			sectors[sector] = true;
			if (stream.read(&_data[track * kTrackSize + sector * kSectorSize], kSectorSize) != kSectorSize)
				return false;
		}
	}
	return true;
}

bool D88Archive::readDirectory(bool pc88) {
	const uint reserved = pc88 ? 2 : 1;
	_initialOffset = kInitialTrack * kTrackSize + (pc88 ? 0 : kTrackSize - kSlotBytes);
	bool used[kBlockCount] = {};
	for (uint pos = 0; pos < reserved * kBlockSize; pos += kRowSize) {
		const byte *row = &_data[kSystemSize + pos];
		if (row[0] == kDeleted || !row[1])
			continue;
		if (row[0] || row[12] > 1 || row[13] || row[14] || row[15] > 128)
			return false;

		Common::String name;
		for (uint i = 1; i <= 11; ++i) {
			if (i == 9)
				name += '.';
			const byte c = row[i] & 0x7f;
			if (c == ' ')
				continue;
			if (c < '!' || c > '~' || c == '/' || c == '\\' || c == '.')
				return false;
			name += c;
		}

		Member member;
		member.path = Common::Path(name);
		member.size = row[12] * kExtentSize + row[15] * kRecordSize;
		if (!member.size || hasFile(member.path))
			return false;

		const uint count = (member.size + kBlockSize - 1) / kBlockSize;
		for (uint i = 0; i < 16; ++i) {
			const byte block = row[16 + i];
			if (i >= count) {
				if (block)
					return false;
				continue;
			}
			if (block < reserved || block >= kBlockCount || used[block])
				return false;
			used[block] = true;
			member.blocks.push_back(block);
		}
		_members.push_back(member);
	}
	return !_members.empty();
}

const D88Archive::Member *D88Archive::findMember(const Common::Path &path) const {
	for (const Member &member : _members) {
		if (member.path.equalsIgnoreCase(path))
			return &member;
	}
	return nullptr;
}

bool D88Archive::hasFile(const Common::Path &path) const {
	return findMember(path) != nullptr;
}

int D88Archive::listMembers(Common::ArchiveMemberList &list) const {
	for (const Member &member : _members)
		list.push_back(Common::ArchiveMemberPtr(new Common::GenericArchiveMember(member.path, *this)));
	return _members.size();
}

const Common::ArchiveMemberPtr D88Archive::getMember(const Common::Path &path) const {
	const Member *member = findMember(path);
	if (!member)
		return Common::ArchiveMemberPtr();
	return Common::ArchiveMemberPtr(new Common::GenericArchiveMember(member->path, *this));
}

Common::SeekableReadStream *D88Archive::createReadStreamForMember(const Common::Path &path) const {
	return readMember(path, false);
}

Common::SeekableReadStream *D88Archive::openSectorData(const Common::Path &path) const {
	return readMember(path, true);
}

Common::SeekableReadStream *D88Archive::readMember(const Common::Path &path, bool rounded) const {
	const Member *member = findMember(path);
	if (!member)
		return nullptr;
	const uint size = rounded ? ((member->size + kSectorSize - 1) / kSectorSize) * kSectorSize : member->size;
	byte *data = (byte *)malloc(size);
	if (!data)
		return nullptr;
	uint offset = 0;
	for (byte block : member->blocks) {
		uint length = MIN<uint>(kBlockSize, size - offset);
		memcpy(data + offset, &_data[kSystemSize + block * kBlockSize], length);
		offset += length;
	}
	return new Common::MemoryReadStream(data, size, DisposeAfterUse::YES);
}

Common::SeekableReadStream *D88Archive::openRecord(uint slot) const {
	if (slot > kSlotLimit)
		return nullptr;
	const uint pos = slot ? kSaveTrack * kTrackSize + (slot - 1) * kSlotBytes : _initialOffset;
	return copyBytes(&_data[pos], kSlotBytes);
}

Common::SeekableReadStream *D88Archive::openSystem() const {
	return copyBytes(_data.begin(), kSystemSize);
}

bool SceneMedia::mount(const Common::FSNode &directory, const ADGameDescription &desc) {
	Common::FSList files;
	if (!directory.getChildren(files, Common::FSNode::kListFilesOnly))
		return false;

	const ADGameFileDescription *signatures = desc.filesDescriptions;
	Common::ScopedPtr<D88Archive> first;
	Common::ScopedPtr<D88Archive> second;
	Common::sort(files.begin(), files.end(), [](const Common::FSNode &a, const Common::FSNode &b) {
		return a.getName() < b.getName();
	});
	for (const Common::FSNode &file : files) {
		Common::ScopedPtr<Common::SeekableReadStream> stream(file.createReadStream());
		if (!stream || stream->size() != kImageSize)
			continue;

		Common::ScopedPtr<D88Archive> disk(D88Archive::open(*stream, desc.platform));
		if (!disk)
			continue;
		if (!first && matches(*disk, signatures[0]) && matches(*disk, signatures[1]))
			first.reset(disk.release());
		else if (!second && matches(*disk, signatures[2]) && matches(*disk, signatures[3]))
			second.reset(disk.release());
		if (first && second)
			break;
	}
	if (!first || !second)
		return false;

	_files.clear();
	_sideA = first.release();
	_sideB = second.release();
	_files.add("scene-a", _sideA);
	_files.add("scene-b", _sideB);
	return true;
}

} // namespace Labyrinth
