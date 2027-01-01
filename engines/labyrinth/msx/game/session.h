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

#ifndef LABYRINTH_MSX_SESSION_H
#define LABYRINTH_MSX_SESSION_H

#include "labyrinth/msx/game/opening.h"
#include "labyrinth/msx/game/room.h"

namespace Labyrinth {

namespace MSX2 {

class SessionHost : public RefreshSource {
public:
	virtual void chooseSlot(bool saving) = 0;
	virtual bool nextFrame(byte &second) = 0;
};

class Session : private SceneRunner {
public:
	Session(const Cartridge &cart, RoomServices &room, SessionHost &host, OpeningEvents &events);

	void start(bool hasFm);
	void resume() { _stopped = false; }
	void jumpToScene(Scene scene);
	bool advance(bool restored = false);
	bool stopped() const { return _stopped; }

private:
	template<class Room> bool play(Room &&room, const SceneData &data);
	void resetServices() override;
	void runScene(Scene scene, const SceneData &data) override;
	void runDefeat(Bytes opening, bool timedOut) override;
	void runSlotMenu(byte request) override;
	bool playScene(Scene scene, const SceneData &data);
	bool poll(byte &second, ControlSample &input);

	const Cartridge &_cart;
	RoomServices &_room;
	SessionHost &_host;
	Opening _opening;
	bool _stopped = false;
	bool _valid = true;
};

} // namespace MSX2

} // namespace Labyrinth

#endif
