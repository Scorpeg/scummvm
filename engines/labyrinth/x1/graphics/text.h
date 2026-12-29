#ifndef LABYRINTH_X1_TEXT_H
#define LABYRINTH_X1_TEXT_H

#include "labyrinth/shared/graphics/scene_text.h"

namespace Labyrinth {
namespace X1 {

struct SoundService;

class Text : public Scripts::SceneText {
public:
	Text(Scripts::PlanarScreen &screen, const Scripts::SceneData &data, const Scripts::ScriptState &state,
	     SoundService *sound = nullptr) : SceneText(screen, data, state), _sound(sound) {}

private:
	SoundService *_sound;
	void paintGlyph(const byte *glyph, byte column, byte row, byte ink) override;
	byte lineStart() const override;
};

}
}

#endif
