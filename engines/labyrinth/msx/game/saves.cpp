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

#include "common/serializer.h"
#include "labyrinth/msx/game/room.h"
#include "labyrinth/msx/game/saves.h"

namespace Labyrinth {

namespace MSX2 {

namespace {

const char kSaveTag[] = "LABMSX";
enum { kSaveVersion = 3, kLastWindowStep = 30 };

bool validPosition(const Adventure &game) {
	const MapPosition &map = game.map;
	if (map.player >= kPageSize || map.log.address >= kPageSize || map.stone.address >= kPageSize)
		return false;
	switch (game.selector) {
	case kOuterWall:
		return map.section < MapPosition::kWallSections;
	case kBrickHallway:
	case kFirstHedge:
	case kUnderground:
		return map.section < MapPosition::kHallSections;
	case kStoneCorridor:
		return map.section < MapPosition::kStoneSections;
	case kForest:
		return map.section < MapPosition::kForestSections;
	case kLongHedge:
		return map.section < MapPosition::kHedgeSections;
	case kStoneFaces:
		return game.faces.section < MapPosition::kHallSections;
	case kSecretCorridor:
		return game.secret.section < MapPosition::kHallSections;
	default:
		return true;
	}
}

bool validState(const Adventure &game, const MotionState &actor) {
	if (game.selector < kOuterWall || game.selector > kCapture || game.stairs.segment >= StairState::kSegments ||
			game.corridors.hall >= kHallCount || !validPosition(game) ||
			game.tunnelWood > kPlankTaken || game.secret.hall >= kHallCount)
		return false;
	const CommandState &command = game.command;
	if (command.verb < kFirstVerb || command.verb > kLastVerb ||
			command.target < kFirstTarget || command.target > kLastTarget ||
			command.item < kFirstItem || command.item > kLastItem)
		return false;
	for (byte digit : game.clock.digits)
		if (digit > 9)
			return false;
	for (const CastleWindow &window : game.castle.windows)
		if (window.stage > kLastWindowStep || (window.stage & 1))
			return false;
	const byte lastSlot = Sprites::kSlots - Sprites::kParts;
	return actor.slot <= lastSlot && actor.otherSlot <= lastSlot && actor.rowSlot <= lastSlot;
}

bool syncState(Common::Serializer &s, Adventure &game, MotionState &actor, Controls &controls, byte &pose, SpritePart *parts) {
	if (!s.matchBytes(kSaveTag, sizeof(kSaveTag) - 1) || !s.syncVersion(kSaveVersion) || s.getVersion() != kSaveVersion)
		return false;
	CommandState &command = game.command;
	s.syncAsByte(game.selector);
	s.syncAsByte(game.map.section);
	s.syncAsUint16LE(game.map.player);
	s.syncAsUint16LE(game.map.log.address);
	s.syncAsSint16LE(game.map.log.offset);
	s.syncAsUint16LE(game.map.stone.address);
	s.syncAsSint16LE(game.map.stone.offset);
	s.syncAsUint16LE(game.randomSeed);
	s.syncAsByte(actor.blockRight);
	s.syncAsByte(actor.blockLeft);
	s.syncAsByte(game.captureScene);
	s.syncBytes(game.clock.digits, sizeof(game.clock.digits));
	s.syncAsByte(game.clock.overrideCode);
	s.syncAsByte(game.clock.lastSecond);
	s.syncAsByte(game.logTaken);
	s.syncAsByte(game.stoneTaken);
	s.syncAsByte(game.hasInventory);
	s.syncAsByte(game.corridors.hall);
	s.syncAsByte(game.corridors.crystal);
	s.syncAsByte(game.corridors.peach);
	s.syncAsByte(game.corridors.stoneReady);
	s.syncAsByte(game.corridors.cologneReady);
	s.syncAsByte(game.corridors.signs);
	s.syncBytes(game.corridors.doors, sizeof(game.corridors.doors));
	s.syncAsByte(game.corridors.guards);
	s.syncAsByte(game.guards.sawSigns);
	s.syncBytes(game.stone.doors, sizeof(game.stone.doors));
	s.syncAsByte(game.stone.inner);
	s.syncBytes(game.stone.pickup, sizeof(game.stone.pickup));
	s.syncAsByte(game.hedge.cut);
	s.syncAsByte(game.hedge.braceletPath);
	s.syncAsByte(game.hedge.bracelet);
	s.syncAsByte(game.hedge.crystal);
	s.syncAsByte(game.maze.firstCut);
	s.syncAsByte(game.maze.secondCut);
	s.syncAsByte(game.maze.entry);
	s.syncAsByte(game.doorKeyPresent);
	s.syncAsByte(game.ringRemoved);
	s.syncAsByte(game.bog.bubble);
	s.syncAsByte(game.bog.stones);
	s.syncAsByte(game.bog.bubbleX);
	s.syncAsByte(game.bog.bubbleY);
	s.syncAsByte(game.bog.visited);
	s.syncAsByte(game.tunnelWood);
	s.syncAsByte(game.secret.hall);
	s.syncAsByte(game.secret.revealed);
	s.syncAsByte(game.secret.boardStep);
	s.syncAsByte(game.captureReturn);
	s.syncBytes(controls.held, sizeof(controls.held));
	s.syncBytes(controls.pressed, sizeof(controls.pressed));
	s.syncAsByte(command.repeats);
	s.syncAsUint16LE(command.lastCommand);
	s.syncAsByte(command.verb);
	s.syncAsByte(command.target);
	s.syncAsByte(command.item);
	s.syncBytes(command.inventory, sizeof(command.inventory));
	s.syncAsByte(game.wearingCologne);
	s.syncAsByte(game.stone.hasHelmet);
	s.syncAsByte(game.jarethCalls);
	s.syncAsByte(game.hedge.photo);
	s.syncAsByte(game.forest.called);
	s.syncAsByte(game.guards.visits);
	for (CastleWindow &window : game.castle.windows) {
		s.syncAsByte(window.stage);
		s.syncAsByte(window.left);
		s.syncAsByte(window.defeated);
		s.syncAsByte(window.active);
		s.syncAsByte(window.delay);
	}
	s.syncAsByte(game.castle.guard.x);
	s.syncAsByte(game.castle.guard.left);
	s.syncAsByte(game.castle.guard.defeated);
	s.syncAsByte(game.castle.guard.pause);
	s.syncAsByte(game.castle.guard.hits);
	s.syncAsByte(game.hoggleReply);
	s.syncAsByte(game.greetedHoggle);
	s.syncAsByte(game.corridors.stoneJammed);
	s.syncAsByte(game.corridors.cologneJammed);
	s.syncAsByte(game.guards.anger);
	s.syncAsByte(game.stone.sleeping);
	s.syncAsByte(game.hedge.subject);
	s.syncAsByte(game.garden.asked);
	s.syncAsByte(game.garden.visits);
	s.syncAsByte(game.garden.bookTaken);
	s.syncAsByte(game.garden.bookReady);
	s.syncAsByte(game.garden.change);
	s.syncAsByte(game.forest.parts);
	s.syncAsByte(game.forest.trade);
	s.syncAsByte(game.forest.alternate);
	s.syncAsByte(game.knockers.speaking);
	s.syncAsByte(game.knockers.delay);
	s.syncAsByte(game.knockers.line);
	s.syncAsByte(game.faces.reply);
	s.syncAsByte(game.faces.delay);
	s.syncAsByte(game.castle.thrown);
	s.syncAsByte(game.stairs.clockStarted);
	s.syncAsByte(game.stairs.minute);
	s.syncAsByte(game.coinSlotJammed);
	s.syncAsByte(game.rescuedLudo);
	s.syncAsByte(actor.playing);
	s.syncAsByte(actor.idlePlaced);
	s.syncAsByte(actor.waitForInput);
	s.syncAsByte(actor.prepared);
	s.syncAsByte(actor.passageDone);
	s.syncAsByte(actor.targetY);
	s.syncAsByte(actor.climbing);
	s.syncAsByte(actor.crossed);
	s.syncAsByte(actor.drift);
	s.syncAsByte(actor.walkFrame);
	s.syncAsByte(actor.tick);
	s.syncAsByte(actor.descending);
	s.syncAsByte(actor.ascending);
	s.syncAsByte(actor.passage);
	s.syncAsByte(actor.otherSlot);
	s.syncAsByte(actor.x);
	s.syncAsByte(actor.y);
	s.syncAsByte(actor.wrappedLeft);
	s.syncAsByte(actor.wrappedRight);
	s.syncAsByte(game.hitHoggle);
	s.syncAsByte(actor.slot);
	s.syncAsByte(actor.canClimb);
	s.syncAsByte(actor.atPeak);
	s.syncAsByte(actor.arrived);
	s.syncAsByte(actor.requestSequence);
	s.syncAsByte(actor.useRowSlot);
	s.syncAsByte(actor.compact);
	s.syncAsByte(actor.bridge);
	s.syncAsByte(actor.pathReady);
	s.syncAsByte(actor.leftEdge);
	s.syncAsByte(actor.odor);
	s.syncAsByte(actor.extraLeg);
	s.syncAsByte(actor.rowSlot);
	s.syncAsByte(pose);
	s.syncAsByte(actor.top);
	s.syncAsByte(actor.bottom);
	s.syncAsByte(actor.left);
	s.syncAsByte(actor.right);
	s.syncAsByte(game.hedge.skipCutMessage);
	for (uint i = 0; i < Sprites::kSlots; ++i) {
		s.syncAsByte(parts[i].y);
		s.syncAsByte(parts[i].x);
		s.syncAsByte(parts[i].pattern);
		s.syncAsByte(parts[i].flags);
	}
	s.syncAsByte(game.corridors.entrySide);
	s.syncAsByte(game.corridors.doorDepth);
	s.syncAsByte(game.stone.fromRight);
	s.syncAsByte(game.stone.doorOffset);
	s.syncAsByte(game.stone.nearGoblin);
	s.syncAsByte(game.stone.sleepPose);
	s.syncAsByte(game.stone.fallSound);
	s.syncAsByte(game.hedge.fromRight);
	s.syncAsByte(game.hedge.lastPursuer);
	s.syncAsByte(game.hedge.playerDepth);
	s.syncAsByte(game.hedge.upward);
	s.syncAsByte(game.garden.clue);
	s.syncAsByte(game.garden.previous);
	s.syncAsByte(game.garden.progress);
	s.syncAsByte(game.garden.seedLow);
	s.syncAsByte(game.garden.seedHigh);
	s.syncAsByte(game.maze.rocks);
	s.syncAsByte(game.forest.entry);
	s.syncAsByte(game.forest.exit);
	s.syncAsByte(game.forest.pursuing);
	s.syncAsByte(game.forest.nearby);
	s.syncAsByte(game.village.seedLow);
	s.syncAsByte(game.village.seedHigh);
	s.syncAsByte(game.village.sequence);
	s.syncAsByte(game.faces.seedLow);
	s.syncAsByte(game.faces.seedHigh);
	s.syncAsByte(game.faces.mouth);
	s.syncAsByte(game.faces.section);
	s.syncAsByte(game.faces.secondHall);
	s.syncAsByte(game.faces.fromRight);
	s.syncAsByte(game.faces.passageOpen);
	s.syncAsByte(game.castle.seedLow);
	s.syncAsByte(game.castle.seedHigh);
	s.syncAsByte(game.castle.shot.x);
	s.syncAsByte(game.castle.shot.y);
	s.syncAsByte(game.castle.shot.speed);
	s.syncAsByte(game.castle.shot.cutoff);
	s.syncAsByte(game.castle.shot.descending);
	s.syncAsByte(game.castle.shot.helmet);
	s.syncAsByte(game.castle.shot.active);
	s.syncAsByte(game.castle.shot.throwStone);
	s.syncAsByte(game.castle.shot.throwHelmet);
	s.syncAsByte(game.secret.section);
	s.syncAsByte(game.secret.fromRight);
	s.syncAsByte(game.secret.keyStep);
	s.syncAsByte(game.stairs.segment);
	s.syncAsByte(game.stairs.alternate);
	s.syncAsByte(game.stairs.switched);
	s.syncAsByte(game.stairs.target);
	s.syncAsByte(game.stairs.lastTarget);
	s.syncAsByte(game.finale.alternation);
	s.syncAsByte(game.finale.flash);
	s.syncAsUint16LE(game.forest.firey);
	for (bool &selected : game.finale.selected)
		s.syncAsByte(selected);
	for (auto &edge : game.rescueEdges.open)
		s.syncBytes(edge, sizeof(edge));
	return !s.err() && validState(game, actor);
}

} // namespace

bool writeSlot(RoomServices &room, Common::WriteStream &out) {
	Common::Serializer s(nullptr, &out);
	return syncState(s, room.game, room.motion, room.input._controls, room.sprites._pose, room.sprites._parts);
}

bool readSlot(RoomServices &room, Common::SeekableReadStream &in) {
	Common::Serializer s(&in, nullptr);
	Adventure game;
	game.extraMusic = room.game.extraMusic;
	MotionState actor;
	Controls controls;
	byte pose = 0;
	SpritePart parts[Sprites::kSlots] = {};
	if (!syncState(s, game, actor, controls, pose, parts) || in.eos())
		return false;
	game.slotRequest = 0;
	game.slotReturned = 0xff;
	game.command.repeats = 0;
	room.game = game;
	static_cast<MotionState &>(room.motion) = actor;
	room.input._controls = controls;
	room.sprites._pose = pose;
	memcpy(room.sprites._parts, parts, sizeof(parts));
	return true;
}

} // namespace MSX2

} // namespace Labyrinth
