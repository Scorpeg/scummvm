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

#ifndef LABYRINTH_MSX_MOTION_H
#define LABYRINTH_MSX_MOTION_H

#include "labyrinth/msx/game/wheels.h"
#include "labyrinth/msx/graphics/sprites.h"

namespace Labyrinth {

namespace MSX2 {

enum { kClearedRowColors = 0xdc3b };

enum ActorBanks {
	kWalkingBanks, kBogBanks, kPromptBanks
};

struct MotionEvents {
	virtual ~MotionEvents() {}
	virtual void mapActor(ActorBanks banks) = 0;
	virtual void loadFrame(byte slot, byte frame, uint16 patterns, uint16 colors) = 0;
	virtual bool pollDirection() = 0;
};

class MotionRenderer : public MotionEvents {
public:
	MotionRenderer(BankMap &banks, Sprites &sprites, Polling &input, const Messages &messages)
		: _banks(banks), _sprites(sprites), _input(input), _messages(messages) {}

	void mapActor(ActorBanks banks) override;
	void loadFrame(byte slot, byte frame, uint16 patterns, uint16 colors) override;
	bool pollDirection() override;
	bool valid() const { return _valid; }

private:
	BankMap &_banks;
	Sprites &_sprites;
	Polling &_input;
	const Messages &_messages;
	bool _valid = true;
};

struct MotionState {
	byte x = 0;
	byte y = 0;
	byte tick = 0;
	byte slot = 0;
	byte otherSlot = 0;
	byte top = 0;
	byte bottom = 0;
	byte left = 0;
	byte right = 0;
	bool blockLeft = false;
	bool blockRight = false;
	bool wrappedLeft = false;
	bool wrappedRight = false;
	bool requestSequence = false;
	bool playing = false;
	bool idlePlaced = false;
	bool waitForInput = false;
	bool descending = false;
	bool ascending = false;
	bool passage = false;
	bool prepared = false;
	bool arrived = false;
	bool passageDone = false;
	byte targetY = 0;
	byte rowSlot = 0;
	bool useRowSlot = false;
	bool canClimb = false;
	bool climbing = false;
	bool atPeak = false;
	bool bridge = false;
	bool pathReady = false;
	bool extraLeg = false;
	bool compact = false;
	bool crossed = false;
	bool odor = false;
	bool leftEdge = false;
	byte drift = 0;
	byte walkFrame = 0;

	void stepUp();
	void stepDown();
	void stepLeft();
	void stepRight();
	void resetClimb();
};

class Motion : public MotionState {
public:
	Motion(Bytes fixed, Sprites &sprites, const Controls &input, MotionEvents &events)
		: _fixed(fixed), _sprites(sprites), _input(input), _events(events) {}

	void init(Scene scene);
	void beginStep();
	void update(Scene scene);
	void repeatRows(byte start);
	bool blocked(Scene scene) const;

private:
	bool moving() const;
	void walk(Scene scene);
	void waitForDirection();
	void stackGroups();
	void approach(int step);
	bool moveToTarget();
	bool climb();
	void applyDrift();
	void checkPath();
	byte heightFrame(byte frame);
	bool crossBog(Scene scene);

	Bytes _fixed;
	Sprites &_sprites;
	const Controls &_input;
	MotionEvents &_events;
};

} // namespace MSX2

} // namespace Labyrinth

#endif
