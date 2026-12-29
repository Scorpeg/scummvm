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

#include "labyrinth/shared/loaders/media.h"

#include "common/algorithm.h"
#include "common/archive.h"
#include "common/file.h"
#include "common/formats/c64_disk_image.h"
#include "common/stream.h"

namespace Labyrinth {

static bool compareFileNames(const Common::FSNode &a, const Common::FSNode &b) {
	return a.getName().compareToIgnoreCase(b.getName()) < 0;
}

bool mountAppleFiles(const Common::FSNode &directory, Common::SearchSet &search) {
	Common::FSList folders;
	if (!directory.getChildren(folders, Common::FSNode::kListDirectoriesOnly))
		return false;

	for (const Common::FSNode &folder : folders) {
		if (folder.getName().equalsIgnoreCase("side_a"))
			search.addDirectory("side_a", folder, 2);
		else if (folder.getName().equalsIgnoreCase("side_b"))
			search.addDirectory("side_b", folder, 1);
	}
	search.addDirectory("apple-files", directory);
	return true;
}

bool mountMedia(const Common::FSNode &directory, Common::SearchSet &search, MediaSources &sources) {
	Common::FSList files;
	if (!directory.isDirectory() || !directory.getChildren(files, Common::FSNode::kListFilesOnly))
		return false;
	sources.names.clear();
	sources.paths.clear();
	search.addDirectory("labyrinth-directory", directory, 1);
	sources.names.push_back("labyrinth-directory");
	sources.paths.push_back(directory.getPath());
	Common::sort(files.begin(), files.end(), compareFileNames);
	uint index = 0;
	for (const Common::FSNode &node : files) {
		if (!node.getName().hasSuffixIgnoreCase(".d64"))
			continue;
		Common::File file;
		if (!file.open(node))
			continue;
		Common::Archive *archive = Common::makeC64DiskImage(file);
		if (archive) {
			Common::String name = Common::String::format("labyrinth-d64-%u", index++);
			search.add(name, archive, 0, true);
			sources.names.push_back(name);
			sources.paths.push_back(node.getPath());
		}
	}
	return true;
}

Common::SeekableReadStream *openResource(const Common::Archive &search, const char *name) {
	Common::SeekableReadStream *stream = search.createReadStreamForMember(Common::Path(name));
	if (!stream)
		stream = search.createReadStreamForMember(Common::Path(Common::String(name) + ".prg"));
	return stream;
}

} // namespace Labyrinth
