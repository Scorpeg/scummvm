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

#include "common/endian.h"
#include "labyrinth/shared/game/interpreter.h"

namespace Labyrinth {

namespace Scripts {

namespace {

enum Comparison {
	kEqual = 1,
	kNotEqual = 2,
	kLess = 3,
	kGreater = 4,
	kLessEqual = 5,
	kGreaterEqual = 6
};

enum {
	kBlockSize = 256,
	kPageBlocks = 8,
	kPageSize = kPageBlocks * kBlockSize,
	kPageLimit = 4,
	kHeader = 2 * kBankSize,
	kHeaderSize = 12,
	kInitialRow = 128,
	kMotionCount = 11,
	kClearLine = 12,
	kPositionText = 14,
	kLiteralText = 8,
	kRandomFactor = 61,
	kVariable = 1,
	kWord = 2,
	kIndirect = 3
};

} // namespace

bool ScriptState::restore(const byte *record, uint size) {
	if (size < kHeader + kHeaderSize)
		return false;
	const byte *header = record + kHeader;
	if (!header[0] || header[0] > kSceneCount || header[8] >= kMotionCount)
		return false;

	memcpy(v, record, kBankSize);
	memcpy(w, record + kBankSize, kBankSize);
	scene = header[0];
	layer = header[1];
	ticks = READ_LE_UINT16(header + 2);
	x = READ_LE_UINT16(header + 4);
	depth = header[6];
	line = header[7];
	motion = header[8];
	timer = header[9];
	camera = READ_LE_UINT16(header + 10);
	return true;
}

void ScriptState::save(byte *record) const {
	memcpy(record, v, kBankSize);
	memcpy(record + kBankSize, w, kBankSize);
	byte *header = record + kHeader;
	header[0] = scene;
	header[1] = layer;
	WRITE_LE_UINT16(header + 2, ticks);
	WRITE_LE_UINT16(header + 4, x);
	header[6] = depth;
	header[7] = line;
	header[8] = motion;
	header[9] = timer;
	WRITE_LE_UINT16(header + 10, camera);
}

bool ScriptState::initialize(const Common::Array<byte> &rows) {
	if (!scene || scene > kSceneCount || rows.size() < scene * kInitialRow)
		return false;
	uint pos = (scene - 1) * kInitialRow;
	const uint end = pos + kInitialRow;
	for (uint list = 0; list < 3; ++list) {
		if (pos == end)
			return false;
		const uint count = rows[pos++];
		if (!count || pos + count * 2 > end)
			return false;
		byte *bank = list == 2 ? w : v;
		for (uint i = 0; i < count; ++i) {
			const byte index = rows[pos++];
			bank[index] = rows[pos++];
		}
	}
	return true;
}

bool ScriptState::chargeMove() {
	if (--ticks)
		return false;
	ticks = kInitialTicks;
	--v[kHoursLeft];
	return true;
}

byte ScriptState::rollRange(byte range) {
	seed = seed * kRandomFactor + 1;
	return ((seed * (range ? (uint)range : (uint)kBankSize)) >> 8) + 1;
}

Interpreter::Interpreter(ScriptState &state, Common::Platform platform) :
	_state(state), _sharp(platform == Common::kPlatformSharpX1) {
}

void Interpreter::load(const Common::Array<byte> &program, bool finale) {
	_program = program;
	_finale = finale;
	_depth = _pos = 0;
	_failed = false;
	_pageError = false;
	_errors = 0;
}

void Interpreter::start(byte left, byte right) {
	_depth = _pos = 0;
	_failed = false;
	_pageError = false;
	_errors = 0;
	_state.v[0] = _state.w[0] = right;
	_state.v[1] = _state.w[1] = left + kCommandFlag;
}

byte Interpreter::fetch() {
	if (_pos >= _program.size()) {
		_failed = true;
		return 0;
	}
	return _program[_pos++];
}

byte *Interpreter::operand(bool destination) {
	const byte mode = fetch();
	const byte index = fetch();
	if (_failed)
		return &_discard;
	switch (mode) {
	case 0:
		if (!destination)
			return &_program[_pos - 1];
		break;
	case kVariable:
		return &_state.v[index];
	case kWord:
		return &_state.w[index];
	case kIndirect:
		return &_state.v[_state.v[index]];
	}
	_errors += !_sharp || _finale;
	_discard = diagnostic() ? 0 : mode;
	return &_discard;
}

byte Interpreter::readValue() {
	return *operand();
}

byte *Interpreter::readTarget(byte &value) {
	const uint start = _pos;
	byte *target = operand();
	value = *target;
	if (!_failed && !_program[start]) {
		if (_pos >= _program.size()) {
			_failed = true;
			return &_discard;
		}
		return &_program[_pos];
	}
	return target;
}

void Interpreter::branch() {
	const uint origin = _pos;
	const byte lo = fetch();
	const byte hi = fetch();
	if (!_failed)
		_pos = (origin + lo + (hi << 8)) & 0xffff;
}

void Interpreter::push(uint target) {
	if (_depth == kCallLimit) {
		_failed = true;
		return;
	}
	_returns[_depth++] = target;
}

bool Interpreter::compare(byte left, byte right, byte condition) {
	switch (condition) {
	case kEqual:
		return left == right;
	case kNotEqual:
		return left != right;
	case kLess:
		return left < right;
	case kGreater:
		return left > right;
	case kLessEqual:
		return left <= right;
	case kGreaterEqual:
		return left >= right;
	default:
		_errors += !_sharp || _finale;
		return false;
	}
}

void Interpreter::readText() {
	while (_pos < _program.size()) {
		const byte control = _program[_pos];
		if (!control)
			return;
		if (control == kClearLine) {
			++_pos;
		} else if (control < kLiteralText) {
			_pos += 2;
		} else {
			while (byte code = fetch()) {
				if (code == kPositionText)
					_pos += 2;
			}
		}
	}
	_failed = true;
}

bool Interpreter::rejectsPage() const {
	const uint page = _pos / kPageSize;
	const uint blocks = (_program.size() + kBlockSize - 1) / kBlockSize;
	return page >= kPageLimit || page * kPageBlocks > blocks;
}

ScriptAction Interpreter::step() {
	ScriptAction action;
	action.offset = _pos;
	_pageError = false;
	_errors = 0;
	if (_failed || _pos >= _program.size()) {
		action.command = kBadScript;
		return action;
	}
	execute(action);
	if (_failed) {
		action.command = kBadScript;
	} else {
		_pageError = !_sharp && rejectsPage();
		if (_pageError)
			++_errors;
		if ((_pageError || _pos >= _program.size()) && action.command != kExit && action.command != kWaitInput)
			action.command = kOutsideResource;
	}
	return action;
}

void Interpreter::execute(ScriptAction &action) {
	const byte op = fetch();
	if (op >= kCommandCount) {
		_errors += !_sharp || _finale;
		if (!diagnostic())
			_failed = true;
		return;
	}
	if (_finale && (op == kInventory || (op >= kTake && op <= kContact) || op == kAnimate ||
					(op >= kPlace && op <= kPaint)))
		return;

	switch (op) {
	case kContinue:
		return;
	case kRandom: {
		const byte value = _state.rollRange(readValue());
		*operand(true) = value;
		return;
	}
	case kCompare: {
		const byte left = readValue();
		const byte right = readValue();
		if (compare(left, right, fetch()))
			branch();
		else
			_pos += 2;
		return;
	}
	case kSelect:
	case kSelectCall: {
		const byte selector = readValue();
		const byte maximum = readValue();
		if (op == kSelectCall)
			push(_pos + (byte)(2 * (maximum + 1)));
		if (selector <= maximum)
			_pos += (byte)(selector * 2);
		branch();
		return;
	}
	case kJump:
	case kCall:
		if (op == kCall)
			push(_pos + 2);
		branch();
		return;
	case kReturn:
		if (!_depth)
			_failed = true;
		else
			_pos = _returns[--_depth];
		return;
	case kCopy: {
		const byte source = readValue();
		*operand(true) = source;
		return;
	}
	case kIncrement:
	case kDecrement:
	case kInvert: {
		byte value;
		byte *target = readTarget(value);
		if (op == kInvert)
			*target = ~value;
		else
			*target += op == kIncrement ? 1 : -1;
		return;
	}
	case kAdd:
	case kSubtract:
	case kAnd:
	case kOr:
	case kXor: {
		const byte value = readValue();
		byte second;
		byte *target = readTarget(second);
		switch (op) {
		case kAdd:
			*target += value;
			break;
		case kSubtract:
			*target = second - value;
			break;
		case kAnd:
			*target &= value;
			break;
		case kOr:
			*target |= value;
			break;
		case kXor:
			*target ^= value;
			break;
		}
		return;
	}
	}

	action.command = (Command)op;
	uint inputs = 0;
	uint outputs = 0;
	switch (op) {
	case kPrint:
		readText();
		return;
	case kWait:
		action.values[0] = fetch();
		return;
	case kWaitInput:
	case kInventory:
	case kClear:
	case kExit:
		return;
	case kPlaySound:
	case kAnimate:
	case kActorStatus:
	case kWriteField:
		inputs = 4;
		break;
	case kReadField:
		inputs = 3;
		outputs = 1;
		break;
	case kPaint:
		inputs = 3;
		break;
	case kRequestSound:
		inputs = 2;
		break;
	case kTake:
	case kFindActor:
	case kContact:
	case kPlace:
	case kSpawn:
		inputs = outputs = 1;
		break;
	case kReadContact:
		outputs = 2;
		break;
	case kScene:
		inputs = 1;
		break;
	default:
		_failed = true;
		return;
	}
	for (uint i = 0; i < inputs; ++i)
		action.values[i] = readValue();
	for (uint i = 0; i < outputs; ++i)
		action.outputs[i] = operand(true);
}

} // namespace Scripts

} // namespace Labyrinth
