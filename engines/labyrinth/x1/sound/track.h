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

#ifndef LABYRINTH_X1_TRACK_H
#define LABYRINTH_X1_TRACK_H

#include "labyrinth/shared/sound/track_player.h"

namespace Labyrinth {

namespace X1 {

class PsgPlayer : public Scripts::TrackPlayer {
public:
	explicit PsgPlayer(Scripts::SoundPort &port) : TrackPlayer(port, true) {}

private:
	Scripts::SoundTables selectTables(Scripts::TrackBank bank) const override;
	void reset() override;
	void keyOff() override;
	void event(uint index, byte pitch) override;
	void voice(uint index, byte value) override;
	void volume(uint index) override {}
	void finishTick() override;
	void release(Channel &channel);
	void envelope(Channel &channel);
	byte ceiling(const Channel &channel) const;
};

} // namespace X1

} // namespace Labyrinth

#endif
