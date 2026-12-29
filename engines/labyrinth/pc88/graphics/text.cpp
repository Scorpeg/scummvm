#include "labyrinth/pc88/graphics/text.h"

namespace Labyrinth {
namespace PC88 {

void Text::paintGlyph(const byte *glyph, byte column, byte row, byte ink) {
	for (uint y = 0; y < 8; ++y) {
		for (uint x = 0; x < 2; ++x) {
			byte bits = *glyph++;
			_screen.writeSpan(column + x, row * Scripts::PlanarScreen::kRowStep + y, bits, ink, _transparent ? ~bits : 0);
		}
	}
}

}
}
