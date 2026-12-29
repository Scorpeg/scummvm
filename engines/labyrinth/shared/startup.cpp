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

#include "labyrinth/shared/startup.h"

#include "labyrinth/shared/graphics/resident_video.h"
#include "labyrinth/c64/sound/score.h"

namespace Labyrinth {

namespace {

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
	video.sceneState.workRam[kDrawPhase] = 0;
	for (uint actor = 0; actor < ARRAYSIZE(kShapePages); ++actor) {
		video.sceneState.workRam[kShapeBaseLow + actor] = 0;
		video.sceneState.workRam[kShapeBaseHigh + actor] = kShapePages[actor];
	}
	if (!(image.program[kDiskCheckMode - kResidentBase] & 0x80))
		image.program[kSceneDisk - kResidentBase] = 0;
	return true;
}

} // namespace Labyrinth
