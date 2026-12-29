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
#include "labyrinth/shared/game/field_motion.h"

namespace Labyrinth {

namespace Scripts {

namespace {

enum {
	kComBase = 0x100,
	kPatchTable = 0x272 - kComBase,
	kEntrance = 1,
	kDoors = 3,
	kDescent = 4,
	kAscent = 5,
	kFirstArch = 6,
	kLastArch = 8,
	kPatchedRoom = 11,
	kTunnelExit = 13,
	kOtherPlayer = 14,
	kReversedRoom = 19,
	kPit = 0xff,
	kDoorSide = 0xbd,
	kLift = 0xbe,
	kPatchFlags = 0xc0,
	kPitFlag = 0xc2,
	kAlternateCount = 0xc4,
	kLeft = 4,
	kRight = 6,
	kUp = 8,
	kDown = 2,
	kWalkTicks = 8,
	kRunTicks = 15,
	kCoastTicks = 3,
	kStepSound = 9,
	kWindowStep = 56,
	kLastWindow = 224,
	kDoorSplit = 144,
	kThroughDoor = 0x80,
	kFallThrough = 0xff,
	kFloorLimit = 0xf3,
	kPitX = 33,
	kPitDepth = 23,
	kTileData = 0x800,
	kTileBytes = 192,
	kTileStride = 6,
	kPitColumns = 18,
	kActivator = 0x8d,
	kDormant = 0xa2,
	kActivated = 0xa3
};

struct MotionTables {
	uint playerPose;
	uint monsterPose;
	uint playerTurn;
	uint monsterTurn;
	uint archLayers;
	uint clipRows;
	uint heightSteps;
	uint pitExit;
};

const MotionTables kPcMotion = {0x1876, 0x18ce, 0x1a5e, 0x215c, 0x1b55, 0x1df7, 0x1d52, 0x2bd7};
const MotionTables kSharpMotion = {0x0826, 0x087e, 0x0a1f, 0x111d, 0x0b16, 0x0db8, 0x0d13, 0x1b34};

uint cameraAt(uint16 x) {
	return MIN<uint>(x / kWindowStep * kWindowStep, kLastWindow);
}

bool step(Actor &a) {
	if (!a.frame())
		return false;
	const byte key = a.direction;
	if (key == 1 || key == 4 || key == 7) {
		if (--a.x >= kFieldWidth)
			return false;
	} else if (key == 3 || key == 6 || key == 9) {
		++a.x;
		if ((uint16)(a.x + a.frame()->width - 1) >= kFieldWidth)
			return false;
	}
	if (key >= 1 && key <= 3)
		return --a.line < 0x80;
	if (key >= 7 && key <= 9)
		++a.line;
	return true;
}

} // namespace

Movement::Movement(ScriptState &state, SceneData &data, Field &field, Common::Platform platform)
	: _state(state), _data(data), _field(field), _player(field._actors[0]), _sharp(platform == Common::kPlatformSharpX1) {
}

bool Movement::enter() {
	if (!_state.scene || _state.scene >= kSceneCount || _data.map.size() < kTerrainStart + kLayerBytes ||
		_data.program.size() < (_sharp ? kSharpMotion.pitExit : kPcMotion.pitExit) - kComBase + kSceneCount * 2)
		return false;
	for (uint i = kFirstMonster; i < kActorCount; ++i) {
		Actor &actor = _field._actors[i];
		actor.art = nullptr;
		actor.slot = i;
		actor.status = actor.code = kInactive;
	}
	_transition = kNoChange;
	_recenter = false;
	_alternate = _state.scene == kOtherPlayer;
	if (_alternate)
		_state.v[kAlternateCount] = 6;
	if (_state.scene == kDoors)
		_state.v[kDoorSide] = _state.rollRange(2) == 1 ? 0 : 0xff;
	if (_state.scene == kPatchedRoom) {
		const byte *patch = &_data.program[kPatchTable];
		for (uint i = 0; i < 10; ++i, patch += 3)
			if (_state.v[kPatchFlags] & (i < 2 ? 1 : 2))
				_field.paint(0, patch[1], kViewHeight - 1 - patch[2], patch[0]);
	}
	return restorePlayer();
}

bool Movement::selectScene(byte scene) {
	if (!scene || scene > kSceneCount)
		return false;
	const MotionTables &tables = _sharp ? kSharpMotion : kPcMotion;
	const uint pos = tables.pitExit - kComBase + (scene - 1) * 2;
	if (pos + 2 > _data.program.size())
		return false;
	_transition = kChangeScene;
	_state.scene = scene;
	_state.layer = _data.program[pos];
	_state.x = _data.program[pos + 1] * kCellSize;
	_state.camera = cameraAt(_state.x - kCellSize);
	_state.line = 1;
	_state.depth = 0;
	return true;
}

bool Movement::restorePlayer() {
	Actor &p = _player;
	p.status = p.code = p.behavior = p.kind = p.direction = p.flags = 0;
	p.speed = p.lineHeight = 1;
	p.layer = _state.layer;
	p.x = _state.x;
	p.line = _state.line;
	p.depth = _state.depth;
	p.art = &_data.characters[_alternate];
	p.facing = kDown;
	if (!setMotion(p, _state.motion < kFalling ? (byte)kStanding : _state.motion, _state.motion < kFalling ? 0 : _state.timer))
		return false;
	p.resetBounds();
	if (_state.scene >= 1 && _state.scene < kSceneCount) {
		const MotionTables &tables = _sharp ? kSharpMotion : kPcMotion;
		const byte y = _data.program[tables.clipRows - kComBase + _state.scene - 1];
		clip(_state.camera, y, kViewWidth, kViewHeight - y);
	}
	return true;
}

bool Movement::selectPose(Actor &actor) {
	const MotionTables &tables = _sharp ? kSharpMotion : kPcMotion;
	const uint base = actor.kind ? tables.monsterPose : tables.playerPose;
	const uint pos = base - kComBase + (byte)(8 * actor.motion) + (byte)(actor.facing - 2);
	return pos + 1 < _data.program.size() && actor.selectPose(_data.program[pos], _data.program[pos + 1]);
}

bool Movement::setMotion(Actor &actor, byte motion, byte timer) {
	actor.motion = motion;
	actor.timer = timer;
	if (!actor.kind) {
		_state.motion = motion;
		_state.timer = timer;
	}
	return selectPose(actor);
}

void Movement::turn(Actor &actor) {
	const MotionTables &tables = _sharp ? kSharpMotion : kPcMotion;
	const uint base = actor.kind ? tables.monsterTurn : tables.playerTurn;
	actor.lastFacing = actor.facing;
	uint row = 3;
	if (actor.facing == kDown)
		row = 0;
	else if (actor.facing == kLeft)
		row = 1;
	else if (actor.facing == kRight)
		row = 2;
	const uint pos = base - kComBase + row * 10 + actor.direction;
	if (pos < _data.program.size())
		actor.facing = _data.program[pos];
}

void Movement::stop() {
	if (_player.facing != kUp)
		_player.facing = kDown;
	setMotion(_player, kStanding, 0);
}

void Movement::walk() {
	Actor &p = _player;
	const bool horizontal = p.direction == kLeft || p.direction == kRight;
	switch (p.motion) {
	case kStanding:
		if (p.direction) {
			p.latched = p.direction;
			setMotion(p, kWalking, kWalkTicks);
		}
		break;
	case kWalking:
		if (!p.direction) {
			p.latched = 0;
			stop();
		} else if (!horizontal || p.latched != p.direction) {
			p.latched = horizontal ? p.direction : 0;
			p.timer = kWalkTicks;
		} else if (!--p.timer && !_alternate) {
			setMotion(p, kAccelerating, kRunTicks);
		}
		break;
	case kAccelerating:
	case kRunning:
		if (!p.direction) {
			setMotion(p, kCoasting, kCoastTicks);
		} else {
			p.latched = p.direction;
			if (!horizontal)
				setMotion(p, kWalking, kWalkTicks);
			else if (p.motion == kAccelerating && !--p.timer)
				setMotion(p, kRunning, 0);
		}
		break;
	case kCoasting:
		if (p.direction) {
			p.latched = p.direction;
			setMotion(p, kWalking, kWalkTicks);
		} else {
			p.direction = p.latched;
			if (!--p.timer)
				stop();
		}
		break;
	}
}

bool Movement::probe(const Actor &actor) const {
	Actor candidate = actor;
	return step(candidate) && _field.test(candidate) != kBlocked;
}

bool Movement::move(Actor &actor) {
	actor.previousX = actor.x;
	const byte line = actor.line;
	const StepResult result = step(actor) ? _field.test(actor) : kBlocked;
	Actor *hit = result == kBlocked ? nullptr : _field.collision(actor);
	if (hit && actor.code == kActivator && hit->code == kDormant) {
		setMotion(*hit, 1, 0);
		hit->code = kActivated;
	}
	if (result == kBlocked || hit) {
		actor.x = actor.previousX;
		actor.line = line;
		return false;
	}
	if (result == kTunnel)
		tunnel(actor);
	return true;
}

void Movement::tunnel(Actor &actor) {
	if (_state.scene == kDoors) {
		const byte side = actor.x < kDoorSplit ? 0 : 0xff;
		_door = _state.v[kDoorSide] == side ? kThroughDoor : kFallThrough;
		return;
	}
	const Contact *entry = _field.contact(actor);
	if (!entry)
		return;
	actor.layer = entry->nextLayer;
	actor.x = entry->nextColumn * kCellSize;
	actor.line = 1;
	if (_state.scene == kReversedRoom) {
		actor.line = 0;
		actor.flags = (actor.flags & ~kInverted) | entry->flags;
	}
	if (actor.code)
		return;

	_state.x = actor.x;
	_state.line = 1;
	_state.depth = 0;
	_state.motion = actor.motion;
	_state.timer = actor.timer;
	for (uint i = 0; i < 3 && _field.collision(actor); ++i)
		++actor.line;
	_state.layer = actor.layer;
	_state.camera = cameraAt(actor.x ? actor.x - kCellSize : 0);
	_transition = kChangeLayer;
	if (_state.scene != entry->scene) {
		if (_state.scene == kPatchedRoom && entry->scene == kTunnelExit && (byte)actor.x == 40)
			_state.v[kPatchFlags] |= 1;
		_state.scene = entry->scene;
		_transition = kChangeScene;
	}
}

void Movement::clip(uint16 x, byte y, byte width, byte height) {
	_player.clipX = x - _state.camera + 1;
	_player.clipY = y;
	_player.clipWidth = width;
	_player.clipHeight = height;
}

void Movement::adjustBounds() {
	const Actor &p = _player;
	if (_state.scene == kEntrance && p.layer) {
		if (p.line >= 4)
			clip(87, 0, 8, kViewHeight);
		else
			clip(_state.camera - 1, 0, kViewWidth, kViewHeight);
	} else if (_state.scene >= kFirstArch && _state.scene <= kLastArch && p.line >= 4) {
		const MotionTables &tables = _sharp ? kSharpMotion : kPcMotion;
		const byte *arch = &_data.program[tables.archLayers - kComBase];
		const uint index = _state.scene - kFirstArch;
		if (arch[index] == _state.layer) {
			const uint16 x = READ_LE_UINT16(arch + 3 + index * 2);
			const byte top = (uint16)(p.x - x) < 9 ? 10 : 0;
			clip(_state.camera, top, kViewWidth, kViewHeight - top);
		}
	}
}

void Movement::testFall() {
	const Actor &p = _player;
	if (!_captureEnabled || p.motion == kFalling || !p.frame())
		return;
	for (uint i = kFirstMonster; i < kFirstObject; ++i) {
		const Actor &a = _field._actors[i];
		if (a.status == kInactive || p.layer != a.layer || a.kind != 3 || !a.frame())
			continue;
		if (inRange(p.x, p.frame()->width + 1, a.x, a.frame()->width + 1, 3) &&
			(byte)(ABS(p.line - a.line) - a.lineHeight - 2) >= 0x80) {
			fall();
			return;
		}
	}
}

void Movement::fall() {
	Actor &p = _player;
	setMotion(p, kFalling, 0);
	p.facing = p.lastFacing = kDown;
	if (p.frame()) {
		const byte top = (p.flags & kInverted) ? p.line : kViewHeight - p.line - p.frame()->height;
		clip(p.x - 1, top, 6, 11);
	}
	Actor &marker = _field._actors[kMarkerSlot];
	marker.status = marker.flags = 0;
	marker.kind = 5;
	marker.layer = p.layer;
	marker.x = p.x;
	marker.line = p.line - 2;
	marker.depth = p.depth;
	marker.art = &_data.marker;
	marker.facing = kDown;
	setMotion(marker, 0, 0);
	_heightIndex = 0;
	_sound = 0;
}

void Movement::buildPit() {
	byte *map = &_data.map[kTerrainStart];
	memset(map, 0, kPitColumns * kTileStride);
	memset(map + 5 * kTileStride, 1, 8 * kTileStride);
	for (uint col = 5; col < 13; ++col)
		map[col * kTileStride + 5] = 2;
	if (!_sharp)
		map[6 * kTileStride + 3] = 3;

	const MotionTables &tables = _sharp ? kSharpMotion : kPcMotion;
	const byte roll = _state.rollRange(2);
	_data.contacts.clear();
	for (uint i = 0; i < 2; ++i) {
		byte scene = _state.scene - (i ? 3 - roll : roll);
		if (scene == kDescent)
			scene = kDoors;
		if (!scene || scene >= 0x80)
			scene = kEntrance;
		const byte *dest = &_data.program[tables.pitExit - kComBase + (scene - 1) * 2];
		Contact entry = {0, (byte)(i ? 13 : 3), scene, dest[0], dest[1], 0};
		_data.contacts.push_back(entry);
	}
	memset(_data.spawnPoints.data(), 0xff, _data.spawnPoints.size());

	const byte patterns[][2] = {{0, 0}, {0xaa, 0x55}, {0x88, 0x22}, {0xaa, 0x55}};
	byte *pixels = &_data.map[kTileData];
	for (uint tile = 0; tile < (_sharp ? 3u : 4u); ++tile)
		for (uint i = 0; i < kTileBytes; ++i)
			pixels[tile * kTileBytes + i] = patterns[tile][(_sharp ? i : i / 6) & 1];
	if (_sharp) {
		const uint decoration = 0x1a28 - kComBase;
		for (uint i = 0; i < 48; ++i)
			pixels[3 * kTileBytes + i] = i < 24 ? _data.program[decoration + i % 8] : patterns[3][i & 1];
	} else {
		const uint decoration = 0x2aa7 - kComBase;
		for (uint i = 0; i < 48; ++i)
			pixels[3 * kTileBytes + i] = _data.program[decoration + i / 6 * 2 + i % 2];
	}
}

void Movement::enterPit(bool pit) {
	_field._fallPending = _sharp;
	_field._actors[kMarkerSlot].status = kInactive;
	if (pit)
		buildPit();
	for (uint i = kFirstMonster; i < kMarkerSlot; ++i)
		_field._actors[i].status = kInactive;
	_state.layer = _state.camera = 0;
	_state.x = kPitX;
	_state.depth = kPitDepth;
	_state.line = 0;
	_state.scene = _state.v[kPitFlag] = kPit;
	restorePlayer();
	setMotion(_player, pit ? kLanding : kArriving, 0);
	_transition = pit ? kChangeLayer : kChangeScene;
	if (!pit)
		_state.scene = kDescent;
}

void Movement::finishPit() {
	byte *map = &_data.map[kTerrainStart];
	for (uint i = 0; i < kPitColumns; ++i)
		map[kTileStride * i + 4] |= kWallLow | kWallHigh;
	for (uint column : {3, 4, 13, 14})
		map[kTileStride * column + 5] = kTunnelFlag;
	_player.depth = 0;
	setMotion(_player, kStanding, 0);
	clip(19, 0, 32, kViewHeight);
}

void Movement::vertical() {
	Actor &p = _player;
	if (p.motion == kTimedPose) {
		if (!--p.timer) {
			p.facing = kUp;
			setMotion(p, kStanding, 0);
		}
		return;
	}
	if (p.motion == kSuspended) {
		if (!_state.v[kLift])
			return;
		if (_state.v[kLift] != 2) {
			if (++p.depth >= 30) {
				_state.layer = 0;
				_state.camera = 168;
				_state.x = 180;
				_state.line = 2;
				_state.depth = _state.motion = _state.timer = 0;
				restorePlayer();
				_transition = kChangeScene;
				_state.scene = kAscent;
			}
			return;
		}
	}
	const MotionTables &tables = _sharp ? kSharpMotion : kPcMotion;
	const byte delta = _data.program[tables.heightSteps - kComBase + _heightIndex];
	if (delta != 0xff)
		++_heightIndex;
	p.depth -= delta == 0xff ? 3 : delta;
	switch (p.motion) {
	case kFalling:
	case kSuspended:
		if (p.depth >= 0x80 && p.depth < kFloorLimit)
			enterPit(true);
		break;
	case kLanding:
		if (p.depth >= 0x80)
			finishPit();
		break;
	case kDescending:
		if (p.depth < kFloorLimit)
			enterPit(false);
		break;
	case kArriving:
		if (p.depth < 6)
			setMotion(p, kSuspended, 0);
		break;
	}
}

void Movement::updatePlayer(byte key) {
	Actor &p = _player;
	p.direction = 0;
	if (p.motion < kFalling && key && key != 5 && key < 10) {
		_state.chargeMove();
		p.direction = (p.flags & kInverted) && (key == kUp || key == kDown) ? 10 - key : key;
	}
	turn(p);
	if (p.motion < kFalling)
		walk();
	else
		vertical();
	if (_transition != kNoChange)
		return;
	_door = 0;
	const uint walkSteps = p.motion == kAccelerating ? 2 : 1;
	const uint steps = p.motion == kRunning ? 3 : walkSteps;
	for (uint i = 0; i < steps; ++i) {
		const bool moved = move(p);
		_field.updateMarker(p, _state.layer);
		if (!moved || _transition != kNoChange)
			break;
	}
	if (_door) {
		fall();
		_field._actors[kMarkerSlot].status = kInactive;
		if (_door != kFallThrough)
			setMotion(p, kDescending, 0);
	} else if (_transition == kNoChange) {
		_recenter = p.x < _state.camera + 3 || p.x >= _state.camera + 63;
	}
	adjustBounds();
	if (p.facing != p.lastFacing)
		selectPose(p);
	else
		p.advance();
	if (p.motion >= kWalking && p.motion <= kCoasting && !(p.image & 1))
		_sound = kStepSound;
}

void Movement::scroll() {
	if (!_recenter)
		return;
	_recenter = false;
	_transition = kScroll;
	_state.camera = cameraAt(_player.x - kCellSize);
}

} // namespace Scripts

} // namespace Labyrinth
