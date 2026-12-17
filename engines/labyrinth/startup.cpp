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

#include "labyrinth/startup.h"

#include "common/archive.h"
#include "common/endian.h"
#include "common/md5.h"
#include "common/memstream.h"
#include "common/path.h"
#include "common/stream.h"

#include "labyrinth/media.h"
#include "labyrinth/resident_video.h"
#include "labyrinth/score.h"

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
	kDrawPhase = 0x12,
	kShapeBaseLow = 0x0258,
	kShapeBaseHigh = 0x025c,
	kDiskCheckMode = 0x63e6,
	kSceneDisk = 0x5095
};

static const byte kShapePages[] = {0x79, 0xa0, 0xa0, 0x79};

} // namespace

bool ResidentImage::prepareBank() {
	if (!bank.empty())
		return bank.size() == kRelocatedSize;
	const uint source = kRelocatedSource - kResidentBase;
	if (program.size() < source + kRelocatedSize)
		return false;
	bank.resize(kRelocatedSize);
	memcpy(bank.data(), program.data() + source, bank.size());
	return true;
}

bool startResident(ResidentImage &image, ResidentVideo &video, ResidentScore &score) {
	if (!video.prepareDisplay(image))
		return false;
	if (score.memory().empty() && !score.load(image))
		return false;
	score.resetChannels(video);
	video.enableRasterIrq(image);
	if (!score.serviceEffects())
		return false;
	video.workRam[kDrawPhase] = 0;
	for (uint actor = 0; actor < ARRAYSIZE(kShapePages); ++actor) {
		video.workRam[kShapeBaseLow + actor] = 0;
		video.workRam[kShapeBaseHigh + actor] = kShapePages[actor];
	}
	if (!(image.program[kDiskCheckMode - kResidentBase] & 0x80))
		image.program[kSceneDisk - kResidentBase] = 0;
	return true;
}

bool readPrgMember(const Common::Archive &archive, const char *name, Bytes &bytes) {
	Common::SeekableReadStream *stream = openResource(archive, name);
	if (!stream)
		return false;
	int64 size = stream->size();
	if (size < 2 || size > 65538) {
		delete stream;
		return false;
	}
	bytes.resize((uint)size);
	bool ok = stream->read(bytes.data(), bytes.size()) == bytes.size();
	delete stream;
	return ok;
}

bool loadStartup(const Common::Archive &sideA, StartupData &result) {
	StartupData data;
	Bytes game;
	if ((sideA.hasFile(Common::Path("DDENTERTAIN")) || sideA.hasFile(Common::Path("DDENTERTAIN.prg"))) &&
		!readPrgMember(sideA, "DDENTERTAIN", data.publisher))
		return false;
	if (!readPrgMember(sideA, "LO", data.logo) ||
		!readPrgMember(sideA, "L2", data.title) || !readPrgMember(sideA, "DS", data.slots) || !readPrgMember(sideA, "TX", data.text) ||
		!readPrgMember(sideA, "ACTIVISION", game))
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

} // namespace Labyrinth
