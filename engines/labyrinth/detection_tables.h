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

#ifndef LABYRINTH_DETECTION_TABLES_H
#define LABYRINTH_DETECTION_TABLES_H

#include "engines/advancedDetector.h"
#include "labyrinth/msx/loaders/media.h"

namespace Labyrinth {

const PlainGameDescriptor labyrinthGames[] = {
	{"labyrinth", "Labyrinth: The Computer Game"},
	{nullptr, nullptr}
};

const ADGameDescription gameDescriptions[] = {
	{"labyrinth",
		nullptr,
		AD_ENTRY5s("ACTIVISION", "700d318d58592286360952b4aefabdd8", 33944,
		           "M0", "0768204458d21e595e6886211ae20949", 87,
		           "M1", "5c0e181b3effed8371882e83c80921d7", 86,
		           "M8", "bcc84b717f8389356039e06de9c3a614", 94,
		           "P8", "30e9dbac0975a65fb31a39b90877cafd", 1051),
		Common::EN_ANY,
		Common::kPlatformC64,
		ADGF_UNSTABLE,
		GUIO0()
	},

	{"labyrinth",
		nullptr,
		AD_ENTRY5s("BOOT", "f078e1d217c4bf5865f19b8487ab8159", 8320,
		           "BOOT2", "5c3c04457c47ca83159f2e3add7a4c2f", 633,
		           "LB", "800b566b2bbd0b510991355745a63cf1", 19024,
		           "M8", "14617a678c85828a967da44cdf13cfb1", 2297,
		           "UQ", "d4cf9ad666429a9557c25259964a8943", 2011),
		Common::EN_ANY,
		Common::kPlatformApple2,
		ADGF_UNSTABLE,
		GUIO0()
	},

	{"labyrinth",
		nullptr,
		AD_ENTRY1s("Labyrinth.rom", kCartridgeHash, kCartridgeSize),
		Common::JA_JPN,
		Common::kPlatformMSX,
		ADGF_UNSTABLE,
		GUIO1(GUIO_GAMEOPTIONS1)
	},

	{"labyrinth",
		"English fan translation",
		AD_ENTRY1s("Labyrinth.rom", kEnglishCartHash, kCartridgeSize),
		Common::EN_ANY,
		Common::kPlatformMSX,
		ADGF_UNSTABLE,
		GUIO1(GUIO_GAMEOPTIONS1)
	},

	{"labyrinth",
		nullptr,
		AD_ENTRY4s("LMAIN.COM", "b87e25eb0d982ab825ad9341790d1211", 18688,
		           "LMAIN20.COM", "44604c7cf04c16b8f6abea883b402855", 7424,
		           "B.COM", "01988328444a519f93df0d144c7a8d6f", 2560,
		           "MONSTERA.DAT", "1e7891f75f7b039379275ef700507511", 7168),
		Common::JA_JPN,
		Common::kPlatformPC88,
		ADGF_UNSTABLE,
		GUIO0()
	},

	{"labyrinth",
		nullptr,
		AD_ENTRY4s("LMAIN.COM", "c5d05c4f51b38acde6cc0311057d4604", 19456,
		           "LMAIN20.COM", "dd1c703ac2eb6751b368143a35d2b7d9", 7808,
		           "B.COM", "61437de9bfd41572fe69e595b60c5697", 2560,
		           "MONSTERA.DAT", "e3115f4f476afaa4fb8ca9aab75d3ec3", 7168),
		Common::JA_JPN,
		Common::kPlatformSharpX1,
		ADGF_UNSTABLE,
		GUIO1(GUIO_GAMEOPTIONS2)
	},

	AD_TABLE_END_MARKER
};

}

#endif
