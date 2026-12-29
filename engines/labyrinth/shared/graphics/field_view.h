#ifndef LABYRINTH_SCRIPT_VIEW_H
#define LABYRINTH_SCRIPT_VIEW_H

#include "labyrinth/shared/game/field.h"
#include "labyrinth/shared/graphics/planar.h"

namespace Labyrinth {
namespace X1 { class DrawClock; }
namespace Scripts {

class FieldView {
public:
	FieldView(PlanarScreen &screen, Common::Platform platform, X1::DrawClock *clock = nullptr);
	bool drawMap(const SceneData &data, const Field &field, byte layer, uint camera);
	bool beginGrid(Field &field);
	void removeFallMark();
	void clearMarkers();
	void drawMarkers(const SceneData &data, const Field &field, byte scene, byte layer);
	void drawActors(Field &field, byte layer, uint camera);
	void drawActor(Actor &actor, uint camera);

private:
	PlanarScreen &_screen;
	bool _sharp;
	X1::DrawClock *_clock;
	bool _fallVisible = false;
	byte _underlay[2][8][PlanarScreen::kPlanes] = {};
	void blend(uint x, uint y, const byte *source, byte flags);
};

}
}

#endif
