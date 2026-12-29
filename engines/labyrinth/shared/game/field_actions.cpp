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

#include "common/util.h"
#include "labyrinth/shared/game/field_actions.h"

namespace Labyrinth {

namespace Scripts {

namespace {

enum {
	kCounts = 0xd8,
	kFirstCode = 0x80,
	kCountLimit = 10,
	kFull = 0xfe,
	kMissing = 0xff,
	kDoorRoom = 3,
	kDoorCenter = 36,
	kLeftDoor = 32,
	kRightDoor = 40,
	kOpenTile = 30,
	kContactBlock = 12,
	kClosed = 0xff,
	kPartial = 0x40,
	kFixed = 0x80,
	kShared = 0xaa,
	kThrown = 0xa8,
	kThrowFacing = 8,
	kThrowTicks = 4,
	kThrowOffset = 4,
	kMoving = 0x92,
	kNoColumn = 0x7f,
	kBehind = 0x80,
	kBehaviorField = 5,
	kClassField = 11,
	kLayerField = 15,
	kLeftField = 16,
	kPageField = 17,
	kLineField = 18,
	kPhaseField = 47
};

} // namespace

FieldActions::FieldActions(ScriptState &state, SceneData &data, Field &field, Movement &motion)
	: _state(state), _data(data), _field(field), _motion(motion), _player(field._actors[0]) {
}

Actor *FieldActions::find(byte code, byte ordinal, bool objects) const {
	const uint first = objects ? kFirstObject : kFirstMonster;
	const uint end = objects ? kMarkerSlot : kFirstObject;
	for (uint i = first; i < end; ++i) {
		Actor &actor = _field._actors[i];
		if (actor.code == code && !--ordinal)
			return &actor;
	}
	return nullptr;
}

byte FieldActions::itemCount(byte code) const {
	const uint index = kCounts + (byte)(code - kFirstCode);
	return index < kBankSize ? _state.v[index] : _state.w[index - kBankSize];
}

bool FieldActions::giveItem(byte item, byte amount) {
	if (!item || item >= _data.wordCount[1] || !amount || kCounts + item >= kBankSize)
		return false;
	byte &count = _state.v[kCounts + item];
	if (count >= kCountLimit || amount > kCountLimit - count)
		return false;
	count += amount;
	_state.w[kLeftMask + item / 8] |= 1 << (item % 8);
	return true;
}

byte FieldActions::take() {
	if (!_player.frame())
		return kMissing;
	for (uint i = kFirstObject; i < kMarkerSlot; ++i) {
		Actor &item = _field._actors[i];
		if (!item.frame() || item.status == kInactive || item.layer != _state.layer || item.depth)
			continue;
		if (!inRange(_player.x, _player.frame()->width + 2, item.x, item.frame()->width + 2, 3))
			continue;
		const uint index = kCounts + (byte)(item.code - kFirstCode);
		byte &count = index < kBankSize ? _state.v[index] : _state.w[index - kBankSize];
		if (count >= kCountLimit)
			return kFull;
		++count;
		_field.updateMarker(item, _state.layer, true);
		item.status = kInactive;
		_redraw = true;
		return item.code;
	}
	return kMissing;
}

byte FieldActions::place(byte code) {
	Actor &item = _field._actors[kFirstObject];
	if (item.code != code || item.status != kInactive)
		return kMissing;
	item.status = 0;
	item.layer = _player.layer;
	item.x = _player.x;
	item.line = _player.line - 2;
	if (item.line >= 0x80)
		item.line += 3;
	item.depth = 0;
	_redraw = true;
	return 0;
}

byte FieldActions::visible(byte code) const {
	byte best = kMissing;
	uint distance = 0xffff;
	for (uint i = kFirstMonster; i < kFirstObject; ++i) {
		const Actor &a = _field._actors[i];
		if (a.status == kInactive || a.layer != _state.layer || !a.frame())
			continue;
		if (a.x + a.frame()->width - 1 < _state.camera || a.x > _state.camera + kViewWidth)
			continue;
		if (code == a.code && code)
			return code;
		const uint delta = a.distanceTo(_player);
		if (!code && delta < distance) {
			distance = delta;
			best = a.code;
		}
	}
	return best;
}

bool FieldActions::paint(byte x, byte y, const byte *block, uint size, uint skip) {
	if (size < skip + 2)
		return false;
	const uint width = block[0] ? block[0] : 256;
	const uint height = block[1] ? block[1] : 256;
	if (width * height > size - 2 - skip)
		return false;
	block += 2 + skip;
	for (uint col = 0; col < width; ++col)
		for (uint row = 0; row < height; ++row)
			if (!_field.paint(_state.layer, (x + col) * kCellSize, (byte)((y + row) * kCellSize), *block++))
				return false;
	_redraw = true;
	return true;
}

byte FieldActions::updateContact(byte value) {
	Contact *contact = _field.contact(_player);
	if (!contact)
		return kMissing;
	byte high = 0;
	byte low = kClosed;
	switch (contact->flags) {
	case 0:
		high = kClosed;
		low = 0;
		break;
	case kPartial:
		high = kFixed;
		low = kShared;
		break;
	case kFixed:
		high = low = kShared;
		break;
	}
	if (value != high)
		return value == low ? 1 : kMissing;

	const Data &tiles = _data.contactTiles;
	if (tiles.size() < 4 || !paint(contact->column + tiles[0], tiles[1], &tiles[2], tiles.size() - 2,
								 value == kClosed ? kContactBlock : 0))
		return kMissing;
	contact->flags = value;
	if (_state.scene == kDoorRoom && _state.v[kSceneVisit + kDoorRoom - 1] == 1 && !value) {
		const uint start = contact->column < kDoorCenter ? kLeftDoor : kRightDoor;
		for (uint i = 0; i < 2; ++i)
			_field.paint(0, (start + i) * kCellSize, kViewHeight - 1 - 8, kOpenTile + i);
	}
	return 0;
}

bool FieldActions::animate(Actor &a, byte direction, byte count) {
	_motionBefore = a.motion;
	_timerBefore = a.timer;
	_facingBefore = a.facing;
	if (!direction || direction == 5) {
		const bool left = direction ? a.leftOf(_player) : _player.leftOf(a);
		direction = left ? 6 : 4;
	}
	a.facing = direction;
	if (!_motion.setMotion(a, 2, 0)) {
		a.facing = _facingBefore;
		_motion.setMotion(a, _motionBefore, _timerBefore);
		return false;
	}
	_animated = &a;
	_repeats = count ? count : 256;
	_redraw = true;
	return true;
}

void FieldActions::advance() {
	if (_repeats)
		_animated->advance();
}

void FieldActions::finishFrame() {
	if (_repeats && !--_repeats) {
		_animated->facing = _facingBefore;
		_motion.setMotion(*_animated, _motionBefore, _timerBefore);
	}
}

uint16 FieldActions::spawnX() const {
	byte previous = kMissing;
	byte last = kMissing;
	const byte camera = _state.camera / kCellSize;
	for (uint pos = 0; pos + 3 <= _data.spawnPoints.size(); pos += 3) {
		const byte *entry = &_data.spawnPoints[pos];
		byte offset = entry[1] - camera;
		if (entry[1] < camera)
			offset += entry[2] - 1;
		if (entry[0] == _state.layer && offset < kViewWidth / kCellSize) {
			previous = last;
			last = entry[1];
		}
	}
	const byte center = _player.x / kCellSize;
	const byte first = previous == kMissing ? (byte)kNoColumn : (previous - center) & kBehind;
	const byte second = last == kMissing ? (byte)kNoColumn : (last - center) & kBehind;
	if ((first ^ second) == kBehind)
		return (first == kBehind ? last : previous) * kCellSize - kCellSize;
	return _state.camera + (second == kBehind ? kViewWidth - 1 : 0);
}

void FieldActions::finishThrow(byte &result) {
	result = spawn(kThrown);
}

byte FieldActions::spawn(byte code) {
	Actor &actor = _field._actors[kSpawnSlot];
	if (actor.status != kInactive)
		return kMissing;
	actor = Actor();
	actor.slot = kSpawnSlot;
	actor.kind = 6;
	actor.code = code;
	actor.layer = _state.layer;
	actor.lineHeight = 1;
	actor.facing = 2;
	actor.art = &_data.summoned;
	if (code == kThrown) {
		actor.x = _player.x + kThrowOffset;
		actor.line = ((int8)_player.line >> 1) + 1;
		actor.depth = _player.frame()->height;
	} else {
		actor.x = spawnX();
	}
	if (!_motion.setMotion(actor, code == kMoving ? 1 : 0, 0)) {
		actor.status = kInactive;
		return kMissing;
	}
	return code;
}

bool FieldActions::record(const ScriptAction &action) {
	const byte *args = action.values;
	Actor *actor = args[0] ? find(args[1], 1, args[0] != 1) : &_player;
	if (!actor)
		return false;
	byte *field;
	switch (args[2]) {
	case kBehaviorField:
		field = &actor->behavior;
		break;
	case kClassField:
		field = &actor->kind;
		break;
	case kLayerField:
		field = &actor->layer;
		break;
	case kLineField:
		field = &actor->line;
		break;
	case kPhaseField:
		field = &actor->phase;
		break;
	case kLeftField:
	case kPageField:
		if (action.command != kReadField)
			return false;
		*action.outputs[0] = args[2] == kLeftField ? actor->x : actor->x >> 8;
		return true;
	default:
		return false;
	}
	if (action.command == kReadField)
		*action.outputs[0] = *field;
	else
		*field = args[3];
	return true;
}

bool FieldActions::execute(const ScriptAction &action) {
	_redraw = false;
	const byte *args = action.values;
	switch (action.command) {
	case kTake:
		*action.outputs[0] = take();
		break;
	case kPlace:
		*action.outputs[0] = place(args[0]);
		break;
	case kFindActor:
		*action.outputs[0] = visible(args[0]);
		break;
	case kReadContact: {
		const Contact *entry = _field.contact(_player);
		*action.outputs[0] = entry ? 0xff : 0;
		*action.outputs[1] = entry ? entry->flags : 0;
		break;
	}
	case kContact:
		*action.outputs[0] = updateContact(args[0]);
		break;
	case kActorStatus:
		if (Actor *a = find(args[0], args[3], false)) {
			a->status = args[1];
			_redraw = args[2] != 0;
		}
		break;
	case kAnimate:
		if (Actor *a = find(args[0], args[3], false))
			return animate(*a, args[1], args[2]);
		break;
	case kReadField:
	case kWriteField:
		return record(action);
	case kSpawn:
		if (args[0] == kThrown && _field._actors[kSpawnSlot].status == kInactive) {
			_player.facing = kThrowFacing;
			if (!_motion.setMotion(_player, kTimedPose, kThrowTicks))
				return false;
			_redraw = true;
		} else {
			*action.outputs[0] = spawn(args[0]);
		}
		break;
	case kPaint:
		return paint(args[0], args[1], &_state.v[args[2]], kBankSize - args[2], 0);
	case kScene:
		return _motion.selectScene(args[0]);
	default:
		return false;
	}
	return true;
}

} // namespace Scripts

} // namespace Labyrinth
