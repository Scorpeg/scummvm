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

#ifndef LABYRINTH_SCRIPT_H
#define LABYRINTH_SCRIPT_H

#include "common/array.h"
#include "common/platform.h"

namespace Labyrinth {

namespace Scripts {

enum {
	kBankSize = 256,
	kSceneCount = 20,
	kInitialTicks = 716,
	kHoursLeft = 0xbc,
	kCurrentRoom = 0xbf,
	kRestartFlag = 0xc5,
	kArrivalFlag = 0xc6,
	kSceneVisit = 0xa8,
	kLeftMask = 0xf0,
	kRightMask = 0xf8,
	kCommandFlag = 0x80,
	kCallLimit = 10
};

enum Command {
	kContinue, kPrint, kRandom, kCompare, kSelect, kJump, kCall, kReturn,
	kPlaySound, kRequestSound, kCopy, kIncrement, kDecrement, kAdd, kSubtract, kWaitInput,
	kInventory, kClear, kWait, kTake, kFindActor, kContact, kAnd, kOr,
	kInvert, kXor, kAnimate, kExit, kSelectCall, kPlace, kSpawn, kActorStatus,
	kReadContact, kWriteField, kReadField, kPaint, kScene, kCommandCount,
	kBadScript, kOutsideResource
};

struct ScriptState {
	byte v[kBankSize] = {};
	byte w[kBankSize] = {};
	byte seed = 0;
	byte scene = 0;
	byte layer = 0;
	uint16 ticks = 0;
	uint16 x = 0;
	byte depth = 0;
	byte line = 0;
	byte motion = 0;
	byte timer = 0;
	uint16 camera = 0;

	bool restore(const byte *record, uint size);
	void save(byte *record) const;
	bool initialize(const Common::Array<byte> &rows);
	bool chargeMove();
	byte rollRange(byte range);
};

struct ScriptAction {
	Command command = kContinue;
	uint offset = 0;
	byte values[4] = {};
	byte *outputs[2] = {};
};

class Interpreter {
public:
	Interpreter(ScriptState &state, Common::Platform platform);
	void load(const Common::Array<byte> &program, bool finale);
	void start(byte left, byte right);
	ScriptAction step();
	uint position() const { return _pos; }

	bool diagnostic() const { return _errors != 0; }

	uint diagnostics() const { return _errors; }

	bool pageError() const { return _pageError; }

	const Common::Array<byte> &program() const { return _program; }

private:
	ScriptState &_state;
	Common::Array<byte> _program;
	uint _pos = 0;
	uint _returns[kCallLimit] = {};
	uint _depth = 0;
	bool _finale = false;
	bool _sharp;
	uint _errors = 0;
	bool _failed = false;
	bool _pageError = false;
	byte _discard = 0;

	byte fetch();
	byte *operand(bool destination = false);
	byte *readTarget(byte &value);
	byte readValue();
	bool rejectsPage() const;
	void branch();
	void push(uint target);
	bool compare(byte left, byte right, byte condition);
	void readText();
	void execute(ScriptAction &action);
};

} // namespace Scripts

} // namespace Labyrinth

#endif
