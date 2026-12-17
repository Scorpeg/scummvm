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

#ifndef LABYRINTH_STARTUP_H
#define LABYRINTH_STARTUP_H

#include "labyrinth/resources.h"

namespace Common {
class Archive;
}
namespace Labyrinth {

struct ResidentVideo;
class ResidentScore;
bool startResident(ResidentImage &image, ResidentVideo &video, ResidentScore &score);
struct StartupData {
	Bytes publisher, logo, title, slots, text;
	ResidentImage resident;
};
bool readPrgMember(const Common::Archive &archive, const char *name, Bytes &bytes);
bool loadStartup(const Common::Archive &sideA, StartupData &result);

} // namespace Labyrinth

#endif
