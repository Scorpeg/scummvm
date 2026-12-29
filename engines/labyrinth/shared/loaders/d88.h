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

}

#endif
