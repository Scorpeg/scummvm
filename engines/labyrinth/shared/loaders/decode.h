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

#ifndef LABYRINTH_DECODE_H
#define LABYRINTH_DECODE_H

#include "common/scummsys.h"

namespace Labyrinth {

inline void decodePages(byte *data, uint size, byte diskKey, byte loaderKey, byte generatorKey) {
	const auto bit = [](byte key, uint shift) -> byte { return (key >> shift) & 1; };
	for (uint i = 0; i < size; ++i) {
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
		data[i] ^= diskKey ^ loaderKey ^ generatorKey;
	}
}

} // namespace Labyrinth

#endif
