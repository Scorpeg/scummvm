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
#include "common/ptr.h"
#include "common/stream.h"
#include "labyrinth/shared/graphics/presentation.h"

namespace Labyrinth {

namespace Scripts {

namespace {

enum {
	kKanjiOffset = 4096,
	kKanjiSize = 131072,
	kPcCredits = 0x209,
	kSharpCredits = 0x1fe,
	kPcText = 0xf300,
	kSharpText = 0x3000,
	kPcDriver = 0x2400,
	kSharpDriver = 0x100,
	kDriverEnd = 0x3000,
	kCreditEnd = 0xff,
	kWhite = 7,
	kBlue = 1,
	kHidden = 3
};

} // namespace

bool Presentation::load(const SceneMedia &media, Common::Platform platform) {
	if (!media.sideA() || !SceneData().loadRecord(media.files(), "L-TTL.DAT", _title))
		return false;
	Common::ScopedPtr<Common::SeekableReadStream> stream(media.sideA()->openSystem());
	Data system;
	system.resize(kDriverEnd);
	if (!stream || stream->read(system.data(), system.size()) != system.size())
		return false;
	const bool sharp = platform == Common::kPlatformSharpX1;
	const uint offset = sharp ? kSharpDriver : kPcDriver;
	_driver = Data(system.data() + offset, kDriverEnd - offset);
	_credits.resize(PlanarScreen::kPlaneSize / kGlyphHeight);
	memset(_credits.data(), 0, _credits.size());
	uint pos = sharp ? kSharpCredits : kPcCredits;
	while (pos + 2 < system.size()) {
		uint cell = READ_LE_UINT16(&system[pos]) - (sharp ? kSharpText : kPcText);
		pos += 2;
		while (pos < system.size()) {
			const byte code = system[pos++];
			if (code == kCreditEnd)
				return true;
			if (!code)
				break;
			if (cell >= _credits.size())
				return false;
			_credits[cell++] = code;
		}
	}
	return false;
}

bool Presentation::loadFont(const Common::Archive &files, Common::Platform platform, Data &font) {
	const bool sharp = platform == Common::kPlatformSharpX1;
	Common::ScopedPtr<Common::SeekableReadStream> stream(files.createReadStreamForMember(
		Common::Path(sharp ? "fnt0808.x1" : "FONT.ROM")));
	if (!sharp && (!stream || stream->size() != kFontSize)) {
		stream.reset(files.createReadStreamForMember(Common::Path("N88KNJ1.ROM")));
		if (!stream)
			stream.reset(files.createReadStreamForMember(Common::Path("KANJI1.ROM")));
		if (!stream || stream->size() != kKanjiSize || !stream->seek(kKanjiOffset))
			return false;
	} else if (!stream || stream->size() != kFontSize) {
		return false;
	}
	font.resize(kFontSize);
	return stream->read(font.data(), font.size()) == font.size();
}

bool Presentation::drawTitle(PlanarScreen &screen, const Data &font) const {
	if (font.size() != kFontSize || !screen.drawPicture(_title, 0, 0))
		return false;
	for (uint cell = 0; cell < _credits.size(); ++cell) {
		const byte code = _credits[cell];
		if (!code)
			continue;
		const uint x = cell % PlanarScreen::kColumns;
		const uint y = cell / PlanarScreen::kColumns * kGlyphHeight;
		for (uint i = 0; i < kGlyphHeight; ++i)
			screen.writeSpan(x, y + i, font[code * kGlyphHeight + i], kWhite, 0xff);
	}
	return true;
}

bool Presentation::loadSequence(const SceneMedia &media, Sequence sequence, PictureSequence &player) const {
	Data data;
	const Common::String path = Common::String::format("CHRDATA%d.DAT", sequence);
	return SceneData().loadRecord(media.files(), path, data) && player.load(data);
}

void Presentation::palette(Mode mode, byte *rgb) {
	for (byte index = 0; index < kColors; ++index) {
		byte color = index == PlanarScreen::kTileMagenta ? (byte)kHidden : index;
		if (mode == kIntro && (index == kBlue || index == kWhite))
			color = index == kBlue ? kWhite : kBlue;
		if (mode == kBlank || (mode == kGame && index == kHidden))
			color = 0;
		*rgb++ = color & 2 ? 255 : 0;
		*rgb++ = color & 4 ? 255 : 0;
		*rgb++ = color & 1 ? 255 : 0;
	}
}

} // namespace Scripts

} // namespace Labyrinth
