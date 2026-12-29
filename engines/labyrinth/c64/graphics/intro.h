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

#ifndef LABYRINTH_C64_INTRO_H
#define LABYRINTH_C64_INTRO_H

class OSystem;

namespace Audio {

class Mixer;

} // namespace Audio

namespace Labyrinth {

struct StartupData;
class Debugger;

class C64Intro {
public:
	C64Intro(OSystem &system, Audio::Mixer &mixer, const StartupData &startup, const Debugger &debugger)
		: _system(system), _mixer(mixer), _startup(startup), _debugger(debugger) {}

	bool showLogo() const;
	bool showTitle() const;

private:
	OSystem &_system;
	Audio::Mixer &_mixer;
	const StartupData &_startup;
	const Debugger &_debugger;
};

} // namespace Labyrinth

#endif
