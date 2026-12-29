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

#include "common/md5.h"
#include "common/ptr.h"
#include "common/stream.h"
#include "engines/advancedDetector.h"
#include "labyrinth/msx/loaders/media.h"

namespace Labyrinth {

Common::SeekableReadStream *openCartridge(const Common::FSNode &directory, const ADGameDescription &desc) {
	const ADGameFileDescription &cartridge = desc.filesDescriptions[0];
	Common::FSList files;
	if (!directory.getChildren(files, Common::FSNode::kListFilesOnly))
		return nullptr;

	for (const Common::FSNode &file : files) {
		if (!file.getName().hasSuffixIgnoreCase(".rom"))
			continue;
		Common::ScopedPtr<Common::SeekableReadStream> stream(file.createReadStream());
		if (stream && stream->size() == cartridge.fileSize &&
			Common::computeStreamMD5AsString(*stream) == cartridge.md5 && stream->seek(0))
			return stream.release();
	}
	return nullptr;
}

} // namespace Labyrinth
