#include "labyrinth/x1/graphics/text.h"
#include "labyrinth/x1/sound/draw_clock.h"

namespace Labyrinth {
namespace X1 {

byte Text::lineStart() const {
	return _state.scene == Scripts::kSceneCount ? _margin : 2;
}

void Text::paintGlyph(const byte *glyph, byte column, byte row, byte ink) {
	if (_sound)
		_sound->serviceSound(1);
	for (uint y = 0; y < 8; ++y) {
		for (uint x = 0; x < 2; ++x) {
			const byte bits = *glyph++;
			for (uint plane = 0; plane < Scripts::PlanarScreen::kPlanes; ++plane) {
				const bool set = ink & (1 << plane);
				const byte value = plane == 2 ? (set ? bits : 0) : (set ? 0xff : (byte)~bits);
				_screen.writePlane(plane, column + x, row * Scripts::PlanarScreen::kRowStep + y, value);
			}
		}
	}
}

}
}
