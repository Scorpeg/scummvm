#ifndef LABYRINTH_PC88_TEXT_H
#define LABYRINTH_PC88_TEXT_H

#include "labyrinth/shared/graphics/scene_text.h"

namespace Labyrinth {
namespace PC88 {

class Text : public Scripts::SceneText {
public:
	using SceneText::SceneText;
	void setTransparent(bool enabled) { _transparent = enabled; }

private:
	void paintGlyph(const byte *glyph, byte column, byte row, byte ink) override;
	bool _transparent = false;
};

}
}

#endif
