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

#include "labyrinth/shared/game/character.h"

#include "common/endian.h"
#include "labyrinth/shared/loader.h"

namespace Labyrinth {

bool CharacterResource::setPayload(Bytes &data) {
	if (data.size() < kActionStateEnd || READ_LE_UINT16(data.data()) != data.size())
		return false;
	_payload.swap(data);
	return true;
}

bool CharacterResource::resolveFrame(byte component, byte graphicState, ComponentTransition &out) const {
	const uint entry = kComponentFrames + component * 32 + graphicState;
	if (component > 6 || entry >= _payload.size())
		return false;
	const byte frame = _payload[entry];
	ComponentTransition result = out;
	result.graphicState = graphicState;
	result.frameId = frame;
	result.visible = frame != 0 && frame < kFrameHidden;

	const uint index = frame + kFrameTableOffset;
	const byte pointerLowIndex = byte(index);
	const byte pointerHighIndex = byte(pointerLowIndex + kFrameTableStride + (index >> 8));
	uint offset = _payload[pointerLowIndex] | (_payload[pointerHighIndex] << 8);

	if (offset + 4 > _payload.size())
		return false;
	result.frameOffset = offset;
	out = result;
	return true;
}

bool CharacterResource::transition(byte component, byte action, byte previousState, ComponentTransition &out) const {
	if (component < 1 || component > 6 || action < 1 || action > 10 || previousState > 7 || _payload.size() < kActionStateEnd)
		return false;
	byte packed = _payload[kActionStates + (component - 1) * kActionTableSize + (action - 1) * 8 + previousState];
	ComponentTransition result = {};
	result.nextState = packed & 7;
	if (!resolveFrame(component, packed >> 3, result))
		return false;
	out = result;
	return true;
}

bool SceneLoader::loadSceneAvatar(ResidentImage &image, byte suffix, CharacterResource &avatar) const {
	if (image.program.size() <= kAvatarFileSuffix - kResidentBase)
		return false;
	const char name[] = {char(image.at(kAvatarFileSuffix - 1)), char(suffix), 0};
	if (!avatar.payload().empty() && image.at(kAvatarFileSuffix) == suffix)
		return true;
	if (!loadCharacter(name, avatar, kRoomLoadBase - kAvatarLoadBase))
		return false;
	image.at(kAvatarFileSuffix) = suffix;
	return true;
}

bool SceneLoader::loadSceneNpc(ResidentImage &image, byte npc, CharacterResource &body) const {
	if (!npc)
		return true;
	if (npc >= kActorCount)
		return false;
	const uint address = kActorNames + npc * kMemberNameSize;
	if (image.program.size() < address - kResidentBase + kMemberNameSize)
		return false;
	const byte *pair = &image.at(address);
	if (!body.payload().empty() && pair[0] == image.at(kNpcFileSuffix - 1) && pair[1] == image.at(kNpcFileSuffix))
		return true;
	const char name[] = {char(pair[0]), char(pair[1]), 0};
	if (!loadCharacter(name, body, kNpcEnd - kNpcLoadBase))
		return false;
	image.at(kNpcFileSuffix - 1) = pair[0];
	image.at(kNpcFileSuffix) = pair[1];
	return true;
}

} // namespace Labyrinth
