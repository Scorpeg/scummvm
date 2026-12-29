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

#ifndef LABYRINTH_D88_H
#define LABYRINTH_D88_H

#include "common/archive.h"
#include "common/array.h"
#include "common/fs.h"
#include "common/platform.h"

struct ADGameDescription;

namespace Labyrinth {

class D88Archive : public Common::Archive {
public:
	static D88Archive *open(Common::SeekableReadStream &stream, Common::Platform platform);

	bool hasFile(const Common::Path &path) const override;
	int listMembers(Common::ArchiveMemberList &list) const override;
	const Common::ArchiveMemberPtr getMember(const Common::Path &path) const override;
	Common::SeekableReadStream *createReadStreamForMember(const Common::Path &path) const override;
	Common::SeekableReadStream *openSectorData(const Common::Path &path) const;
	Common::SeekableReadStream *openRecord(uint slot) const;
	Common::SeekableReadStream *openSystem() const;

private:
	struct Member {
		Common::Path path;
		Common::Array<byte> blocks;
		uint size;
	};

	D88Archive() = default;
	bool readTracks(Common::SeekableReadStream &stream);
	bool readDirectory(bool pc88);
	const Member *findMember(const Common::Path &path) const;
	Common::SeekableReadStream *readMember(const Common::Path &path, bool rounded) const;

	Common::Array<byte> _data;
	Common::Array<Member> _members;
	uint _initialOffset = 0;
};

class SceneMedia {
public:
	bool mount(const Common::FSNode &directory, const ADGameDescription &desc);
	const Common::Archive &files() const { return _files; }

	const D88Archive *sideA() const { return _sideA; }

	const D88Archive *sideB() const { return _sideB; }

private:
	Common::SearchSet _files;
	D88Archive *_sideA = nullptr;
	D88Archive *_sideB = nullptr;
};

} // namespace Labyrinth

#endif
