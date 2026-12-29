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
#include "common/util.h"
#include "labyrinth/shared/game/field_actors.h"

namespace Labyrinth {

namespace Scripts {

namespace {

enum {
	kComBase = 0x100,
	kPcPatrol = 0x1ef9 - kComBase,
	kSharpPatrol = 0x0eba - kComBase,
	kPcPositions = 0x23dd - kComBase,
	kSharpPositions = 0x139e - kComBase,
	kLayerPositions = 17,
	kLayerSlots = 8,
	kConditionalPair = 9,
	kConditionalSingle = 11,
	kAlternatePair = 16,
	kPairFlag = 0xc3,
	kAlternateFlag = 0xc1,
	kRemainingTargets = 0xc4,
	kLift = 0xbe,
	kMovingPose = 0x85,
	kFollowDirection = 0x8d,
	kAlternateActor = 0x8f,
	kLiftActor = 0x93,
	kThrown = 0xa8,
	kFirstTrigger = 0xae,
	kLastTrigger = 0xb5,
	kLeft = 4,
	kRight = 6,
	kUp = 8,
	kDown = 2,
	kTurnBack = 1,
	kPatrol = 2,
	kChase = 3,
	kProximity = 4,
	kEvade = 5,
	kFlee = 6,
	kChaseDelay = 10,
	kTriggerDelay = 20,
	kMissSound = 5,
	kHitSound = 6
};

void reverse(Actor &a) {
	a.direction = a.direction == kLeft ? kRight : kLeft;
}

} // namespace

FieldActors::FieldActors(ScriptState &state, SceneData &data, Field &field, Movement &motion, Common::Platform platform)
	: _state(state), _data(data), _field(field), _motion(motion), _player(field._actors[0]), _sharp(platform == Common::kPlatformSharpX1) {
}

bool FieldActors::place() {
	for (const Placement &entry : _data.placements) {
		const bool monster = entry.slot < kFirstObject;
		const Common::Array<Shape> &art = monster ? _data.monsters : _data.items;
		if (entry.slot >= kSpawnSlot || entry.shape >= art.size())
			return false;
		Actor &a = _field._actors[entry.slot];
		static_cast<Placement &>(a) = entry;
		a.previousX = a.x;
		a.art = &art[entry.shape];
		a.flags = 0;
		a.resetBounds();
		a.facing = monster ? a.direction : (byte)kDown;
		if (!_motion.setMotion(a, monster ? 1 : 0, 0))
			return false;
		if (a.behavior == kPatrol) {
			a.patrolIndex = 0;
		} else if (a.behavior == kChase) {
			a.phase = 0;
			a.latched = kDown;
			a.timer = kChaseDelay;
		} else if (a.behavior == kProximity) {
			a.phase = 1;
		}
		if (monster && a.status == kOffscreen)
			resolveStatus(a);
	}
	return true;
}

void FieldActors::resolveStatus(Actor &a) {
	switch (_state.scene) {
	case kConditionalPair:
		a.status = (a.code == kMovingPose) == (_state.v[kPairFlag] != 0) ? 0 : kInactive;
		break;
	case kConditionalSingle:
		a.status = _state.v[kPairFlag] ? 0 : kInactive;
		break;
	case kAlternatePair:
		a.status = (a.code == kAlternateActor) == (_state.v[kAlternateFlag] == 0) ? 0 : kInactive;
		break;
	}
}

bool FieldActors::changeLayer() {
	memset(_field._markers, 0, sizeof(_field._markers));
	if (_state.scene != kLayerPositions)
		return true;
	const uint start = (_sharp ? kSharpPositions : kPcPositions) + _state.layer * kLayerSlots * 2;
	if (_state.layer >= 4 || start + kLayerSlots * 2 > _data.program.size())
		return false;
	for (uint i = 0; i < kLayerSlots; ++i) {
		Actor &a = _field._actors[kFirstMonster + i];
		const byte *pos = &_data.program[start + i * 2];
		a.layer = _state.layer;
		if (pos[1] == 0x80) {
			a.status = kInactive;
		} else {
			a.status = 0;
			a.x = READ_LE_UINT16(pos);
			a.line = 6;
			a.depth = 4;
		}
	}
	return true;
}

byte FieldActors::patrol(Actor &a) {
	const uint pos = (_sharp ? kSharpPatrol : kPcPatrol) + a.patrol * 2;
	if (pos + 2 > _data.program.size())
		return 0;
	const uint address = READ_LE_UINT16(&_data.program[pos]);
	if (address < kComBase)
		return 0;
	for (uint i = 0; i < 2; ++i) {
		const uint next = address - kComBase + a.patrolIndex++;
		if (next >= _data.program.size())
			return 0;
		const byte direction = _data.program[next];
		if (direction != 0xff)
			return direction;
		a.patrolIndex = 0;
	}
	return 0;
}

byte FieldActors::testDirection(Actor &a) {
	if (!_motion.probe(a))
		reverse(a);
	return a.direction;
}

byte FieldActors::chase(Actor &a) {
	if (a.layer != _state.layer)
		return 0;
	if (a.phase == 1) {
		if (--a.timer)
			return testDirection(a);
		a.phase = 0;
		a.timer = kChaseDelay;
	}
	const byte heading = a.leftOf(_player) ? kRight : kLeft;
	if (!--a.timer) {
		a.timer = kChaseDelay;
		a.direction = a.latched;
		if (!_motion.move(a) || !(a.line & 3)) {
			a.latched += 6;
			if (a.latched >= 9)
				a.latched -= 12;
		}
	}
	return heading;
}

byte FieldActors::evade(Actor &a) {
	a.latched = a.direction;
	a.direction = kUp;
	const bool clear = _motion.probe(a);
	a.direction = a.latched;
	if (!clear)
		return testDirection(a);
	const uint distance = a.distanceTo(_player);
	if (distance < 16)
		return kUp;
	if (distance < 48)
		return 0;
	if (distance < 72 || (distance < 88 && _state.rollRange(2) == 1))
		return a.leftOf(_player) ? kLeft : kRight;
	return _state.rollRange(2) == 1 ? kLeft : kRight;
}

byte FieldActors::choose(Actor &a) {
	switch (a.behavior) {
	case kTurnBack:
		return testDirection(a);
	case kPatrol:
		return patrol(a);
	case kChase:
		return chase(a);
	case kProximity:
		if (a.phase != 1 && a.layer == _player.layer && a.frame()) {
			if (a.distanceTo(_player) >= (byte)(a.frame()->width - 1))
				a.phase = 0;
			else
				a.phase = !a.phase && _state.rollRange(10) == 1 ? 3 : 2;
		}
		if (!a.phase)
			return chase(a);
		return a.phase == 1 ? testDirection(a) : 0;
	case kEvade:
		return evade(a);
	case kFlee:
		if (a.layer != _state.layer)
			return 0;
		if (a.direction != (a.leftOf(_player) ? kLeft : kRight))
			reverse(a);
		if (!_motion.probe(a))
			a.behavior = kTurnBack;
		return a.direction;
	default:
		return 0;
	}
}

void FieldActors::animate(Actor &a) {
	if (a.facing != a.lastFacing) {
		_motion.selectPose(a);
	} else if (a.code == kLiftActor) {
		if (_player.motion != kSuspended || _state.v[kLift])
			a.advance();
	} else if (a.code == kMovingPose && a.direction) {
		a.advance();
	} else {
		a.poseClock -= 0x10;
		if (!(a.poseClock & 0xf0)) {
			a.poseClock |= a.poseClock << 4;
			a.advance();
		}
	}
}

bool FieldActors::updateMonster(Actor &a) {
	if (a.status == kInactive)
		return false;
	a.direction = choose(a);
	_motion.turn(a);
	if (a.code == kFollowDirection && a.facing == kDown)
		a.facing = a.direction;
	_field.updateMarker(a, _state.layer);
	a.halfStep ^= 1;
	const byte steps = (int8)(a.halfStep + a.speed) >> 1;
	for (uint i = 0; i < steps; ++i) {
		const bool moved = _motion.move(a);
		_field.updateMarker(a, _state.layer);
		if (!moved) {
			if (a.behavior == kChase) {
				a.phase = !a.phase;
				a.timer = kChaseDelay;
			}
			reverse(a);
			break;
		}
	}
	animate(a);
	if (a.behavior == kProximity && a.phase == 3) {
		_endProximity = true;
		return true;
	}
	if (a.behavior == kChase && a.code >= kFirstTrigger && a.code <= kLastTrigger &&
		a.layer == _player.layer && a.x == _player.x) {
		if (!--_delay) {
			_triggered = true;
			return true;
		}
		_waiting = true;
	}
	return false;
}

void FieldActors::throwItem(Actor &a) {
	if (!a.phase) {
		if (++a.depth >= 18) {
			a.phase = 1;
			a.timer = 3;
			a.advance();
		}
	} else if (a.phase == 1) {
		++a.line;
		if (!--a.timer) {
			a.phase = 2;
			a.advance();
		}
	} else if (--a.depth < (a.line == 5 ? 10 : 7)) {
		a.status = kInactive;
		_motion._sound = kMissSound;
	} else {
		a.lineHeight = 1;
		Actor *hit = _field.collision(a);
		a.lineHeight = 0;
		if (hit && (hit->image & 3) < 2) {
			a.status = hit->status = kInactive;
			_motion._sound = kHitSound;
			--_state.v[kRemainingTargets];
		}
	}
}

void FieldActors::approach(Actor &a) {
	if (a.status == kInactive)
		return;
	if (a.code == kThrown) {
		throwItem(a);
	} else if (a.phase != 1) {
		if (a.distanceTo(_player) < 6) {
			a.phase = 1;
			return;
		}
		a.direction = a.leftOf(_player) ? kRight : kLeft;
		_motion.move(a);
		_field.updateMarker(a, _state.layer);
		a.advance();
	}
}

void FieldActors::beginTick(byte key) {
	_motion.testFall();
	_triggered = _waiting = _endProximity = false;
	_motion.updatePlayer(key);
	_slot = kFirstMonster;
}

bool FieldActors::resumeTick() {
	if (_endProximity) {
		_field._actors[_slot - 1].phase = 2;
		_endProximity = false;
	}
	while (_slot < kFirstObject)
		if (updateMonster(_field._actors[_slot++]))
			return true;
	for (uint i = kFirstObject; i < kSpawnSlot; ++i)
		if (_field._actors[i].status != kInactive) {
			_motion.move(_field._actors[i]);
			_field.updateMarker(_field._actors[i], _state.layer);
		}
	approach(_field._actors[kSpawnSlot]);
	if (_triggered)
		_delay = kTriggerDelay;
	else if (!_waiting)
		_delay = 1;
	return false;
}

} // namespace Scripts

} // namespace Labyrinth
