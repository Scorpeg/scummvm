#ifndef LABYRINTH_PRESENTATION_H
#define LABYRINTH_PRESENTATION_H

#include "labyrinth/shared/graphics/planar.h"
#include "labyrinth/shared/loaders/d88.h"
#include "labyrinth/shared/loaders/scene_data.h"

namespace Labyrinth {
namespace Scripts {

class Presentation {
public:
	enum Mode { kTitle, kIntro, kGame, kBlank };
	enum Sequence { kOpening = 1, kEnding, kTimeout };
	enum { kColors = PlanarScreen::kTileMagenta + 1, kGlyphHeight = 8, kFontSize = 256 * kGlyphHeight };

	bool load(const SceneMedia &media, Common::Platform platform);
	static bool loadFont(const Common::Archive &files, Common::Platform platform, Data &font);
	bool drawTitle(PlanarScreen &screen, const Data &font) const;
	bool loadSequence(const SceneMedia &media, Sequence sequence, PictureSequence &player) const;
	static void palette(Mode mode, byte *rgb);
	const Data &driver() const { return _driver; }
	const Data &credits() const { return _credits; }

private:
	Data _driver;
	Data _title;
	Data _credits;
};

}
}

#endif
