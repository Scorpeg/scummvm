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

#include "labyrinth/loaders/c64.h"

#include "common/archive.h"
#include "common/endian.h"
#include "common/md5.h"
#include "common/memstream.h"
#include "common/path.h"
#include "common/ptr.h"
#include "common/stream.h"

#include "labyrinth/game/character.h"
#include "labyrinth/game/state.h"
#include "labyrinth/loaders/media.h"
#include "labyrinth/startup.h"

namespace Labyrinth {

namespace {

enum ResidentSignature {
	kDiskKey = 0x27,
	kLoaderKey = 0x42,
	kGeneratorKey = 0x6e,
	kJumpAbsolute = 0x4c,
	kFirstApiTarget = 0x4171,
	kJumpSize = 3
};

enum {
	kEncryptedSize = 0x2500,
	kCastleWheel = 0x8f2b,
	kActorNames = 0x5969,
	kNpcEnd = 0xbc00,
	kBlockBytes = 256,
	kPackedHeaderSize = 6,
	kMaxPackedSize = 65535 + kPrgHeaderSize
};

static const uint16 kSuffixes[] = {
	kMapSuffix, kBlockSuffix, kGlyphSuffix, kRoomSuffix, kObjectSuffix, kNpcFileSuffix};

bool readMember(const Common::Archive &media, const char *name, uint minSize, uint maxSize, Bytes &result, uint skip = 0) {
	Common::ScopedPtr<Common::SeekableReadStream> stream(openResource(media, name));
	if (!stream)
		return false;
	const int64 size = stream->size();
	if (size < minSize || size > maxSize || size < skip || (skip && !stream->seek(skip)))
		return false;
	Bytes data;
	data.resize((uint)size - skip);
	if (stream->read(data.data(), data.size()) != data.size())
		return false;
	result.swap(data);
	return true;
}

} // namespace

void ResidentImage::clearSceneMembers() {
	for (uint16 suffix : kSuffixes)
		at(suffix) = '-';
}

bool decodeActivision(const Bytes &prg, byte diskKey, byte loaderKey, byte generatorKey, Bytes &out) {
	out.clear();
	if (prg.size() < kPrgHeaderSize + kEncryptedSize)
		return false;
	out.resize(prg.size() - kPrgHeaderSize);
	for (uint i = 0; i < out.size(); ++i)
		out[i] = prg[i + kPrgHeaderSize];
	const auto bit = [](byte key, uint shift) -> byte { return (key >> shift) & 1; };
	for (uint i = 0; i < kEncryptedSize; ++i) {
		const byte generatorTaps = (bit(generatorKey, 6) & bit(generatorKey, 2)) ^
								   (bit(generatorKey, 6) & bit(generatorKey, 5)) ^
								   (bit(generatorKey, 2) & bit(generatorKey, 5));
		const byte generatorFeedback = generatorTaps ^ bit(generatorKey, 0) ^ bit(generatorKey, 2) ^
									   bit(generatorKey, 5) ^ bit(diskKey, 0);
		const byte loaderFeedback = bit(generatorKey, 0) ^ bit(loaderKey, 6) ^ bit(loaderKey, 2) ^
									bit(loaderKey, 1) ^ bit(diskKey, 0);
		const byte diskFeedback = bit(generatorKey, 3) ^ bit(loaderKey, 6) ^ bit(loaderKey, 3) ^ bit(diskKey, 5);
		generatorKey = ((generatorKey << 1) & 0x7f) | (loaderKey >> 7) | (generatorFeedback << 7);
		loaderKey = ((loaderKey << 1) & 0x7f) | (diskKey >> 7) | (loaderFeedback << 7);
		diskKey = (diskKey << 1) | diskFeedback;
		out[i] ^= diskKey ^ loaderKey ^ generatorKey;
	}
	return true;
}

bool C64Loader::readProgram(const char *name, Bytes &program) const {
	return readMember(_media, name, kPrgHeaderSize, kPrgHeaderSize + kAddressSpaceSize, program);
}

bool C64Loader::readPacked(const char *name, Bytes &data) const {
	Bytes packed;
	return readMember(_media, name, kPackedHeaderSize, kMaxPackedSize, packed) && decompressResource(packed, data);
}

bool C64Loader::loadStartup(StartupData &result) const {
	StartupData data;
	Bytes game;
	if ((_media.hasFile(Common::Path("DDENTERTAIN")) || _media.hasFile(Common::Path("DDENTERTAIN.prg"))) &&
		!readProgram("DDENTERTAIN", data.publisher))
		return false;
	if (!readProgram("LO", data.logo) ||
		!readProgram("L2", data.title) ||
		!readProgram("DS", data.slots) ||
		!readProgram("TX", data.text) ||
		!readProgram("ACTIVISION", game))
		return false;
	Common::MemoryReadStream gameStream(game.data(), game.size());
	if (Common::computeStreamMD5AsString(gameStream) != "700d318d58592286360952b4aefabdd8")
		return false;
	if (!decodeActivision(game, kDiskKey, kLoaderKey, kGeneratorKey, data.resident.program))
		return false;
	if (data.resident.program.size() < kJumpSize || data.resident.program[0] != kJumpAbsolute ||
		READ_LE_UINT16(data.resident.program.data() + 1) != kFirstApiTarget)
		return false;
	result = data;
	return true;
}

bool C64Loader::loadLossMusic(Bytes &music) const {
	return readProgram("LR", music);
}

bool C64Loader::loadCastleWheel(Bytes &wheel) const {
	Bytes program;
	return readProgram("UQ", program) && copyWheelTemplate(program, kPrgHeaderSize + kCastleWheel - kRoomLoadBase, wheel);
}

bool C64Loader::loadMap(char suffix, Bytes &map) const {
	const char name[] = {'M', suffix, 0};
	return readPacked(name, map) && map.size() == kMapSize &&
		map[kBlockName] == 'P' && map[kRoomProgramName] == 'U';
}

bool C64Loader::loadTiles(char suffix, Bytes &blocks, Bytes &glyphs) const {
	const char tiles[] = {'P', suffix, 0};
	const char chars[] = {'C', suffix, 0};
	return readPacked(tiles, blocks) && blocks.size() % kBlockBytes == 0 && blocks.size() <= kRoomBlockBytes &&
		readPacked(chars, glyphs) && glyphs.size() % kGlyphHeight == 0 && glyphs.size() <= kRoomGlyphBytes;
}

bool C64Loader::loadOverlay(const char *name, Bytes &program) const {
	return readMember(_media, name, kPrgHeaderSize, kPrgHeaderSize + kNpcLoadBase - kRoomLoadBase, program);
}

bool C64Loader::loadObjects(const char *name, Bytes &objects) const {
	return readMember(_media, name, kPrgHeaderSize, kPrgHeaderSize + kObjectEnd - kObjectBase, objects, kPrgHeaderSize);
}

bool C64Loader::loadCharacter(const char *name, CharacterResource &actor, uint capacity) const {
	Bytes payload;
	return readMember(_media, name, kPrgHeaderSize + kActionStateEnd, kPrgHeaderSize + capacity, payload, kPrgHeaderSize) &&
		actor.setPayload(payload);
}

bool C64Loader::loadSceneAvatar(ResidentImage &image, byte suffix, CharacterResource &avatar) const {
	if (image.program.size() <= kAvatarFileSuffix - kResidentBase)
		return false;
	const char name[] = {char(image.at(kAvatarFileSuffix - 1)), char(suffix), 0};
	if (!avatar.payload().empty() && image.at(kAvatarFileSuffix) == suffix)
		return true;
	if (!loadCharacter(name, avatar, kRoomLoadBase - kAvatarLoadBase))
		return false;
	image.at(kAvatarFileSuffix) = suffix;
	return true;
}

bool C64Loader::loadSceneNpc(ResidentImage &image, byte npc, CharacterResource &body) const {
	if (!npc)
		return true;
	const uint address = kActorNames + npc * kMemberNameSize;
	if (image.program.size() < address - kResidentBase + kMemberNameSize)
		return false;
	const byte *pair = &image.at(address);
	if (!body.payload().empty() && pair[0] == image.at(kNpcFileSuffix - 1) && pair[1] == image.at(kNpcFileSuffix))
		return true;
	const char name[] = {char(pair[0]), char(pair[1]), 0};
	if (!loadCharacter(name, body, kNpcEnd - kNpcLoadBase))
		return false;
	image.at(kNpcFileSuffix - 1) = pair[0];
	image.at(kNpcFileSuffix) = pair[1];
	return true;
}

} // namespace Labyrinth
