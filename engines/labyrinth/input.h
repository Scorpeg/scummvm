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

#ifndef LABYRINTH_INPUT_H
#define LABYRINTH_INPUT_H

#include "common/scummsys.h"

#include "labyrinth/resources.h"

namespace Common {
struct KeyState;
}
namespace Labyrinth {

enum {
	kKeyIgnored = 0xfa,
	kKeyReturn = 0xff,
	kKeyDelete = 0xfe,
	kKeyRestart = 0xef,
	kKeyWheelUp = 0xfc,
	kKeyWheelDown = 0xfd,
	kKeyWheelSwitch = 0xfb,
	kKeySlotOne = 0xf6,
	kKeySlotTwo = 0xf5,
	kKeySlotThree = 0xf3,
	kKeyRestartOne = 0xf0,
	kKeyRestartTwo = 0xf1,
	kKeyRestartThree = 0xf2
};

class KeyTable {
public:
	bool load(const Bytes &bank);
	byte code(uint matrixIndex) const { return matrixIndex < 128 ? _codes[matrixIndex] : (byte)kKeyIgnored; }
	byte translate(const Common::KeyState &key) const;

private:
	byte _codes[128] = {};
};
int keyMatrixIndex(const Common::KeyState &key);

enum JoystickButton {
	kStickUp = 1,
	kStickDown = 2,
	kStickLeft = 4,
	kStickRight = 8,
	kStickFire = 16,
	kStickButtons = kStickUp | kStickDown | kStickLeft | kStickRight | kStickFire
};

enum InputAddress {
	kKeyQueueReady = 0x02df,
	kKeyQueue = 0x02e0,
	kKeyQueueLength = 0x02f2,
	kKeyCapacity = 16,
	kHorizontalInput = 0x0308,
	kVerticalInput = 0x0309,
	kJoystickFire = 0x030a,
	kFireLatch = 0x030b,
	kSampledButtons = 0x030c
};

void enqueueKey(byte *workRam, byte key);
bool readQueuedKey(byte *workRam, byte &key);

struct InputState {
	byte portPins = 0xff;
	byte portB = 0, portA = 0, portDirectionA = 0, portDirectionB = 0;
	byte accumulatedButtons = 0, previousButtons = 0, directionActivity = 0xff;
	void resetKeyboard();
	void setMatrixKey(const Common::KeyState &key, bool down);
	void scanKeyboard(byte *workRam, ResidentImage &resident);
	void sampleJoystick(byte *workRam);
	void consumeJoystick(byte *workRam);

private:
	uint64 _matrix = 0;
	Common::Array<uint64> _keyChanges;
	uint64 _sampledMatrix = 0;
};

} // namespace Labyrinth

#endif
