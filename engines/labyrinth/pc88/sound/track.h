#ifndef LABYRINTH_PC88_TRACK_H
#define LABYRINTH_PC88_TRACK_H

#include "labyrinth/shared/sound/track_player.h"

namespace Labyrinth {
namespace PC88 {

class FmPlayer : public Scripts::TrackPlayer {
public:
	explicit FmPlayer(Scripts::SoundPort &port) : TrackPlayer(port, false) {}

private:
	Scripts::SoundTables selectTables(Scripts::TrackBank bank) const override;
	void reset() override;
	void keyOff() override;
	void event(uint index, byte pitch) override;
	void voice(uint index, byte value) override;
	void volume(uint index) override;
	void finishTick() override {}
};

}
}

#endif
