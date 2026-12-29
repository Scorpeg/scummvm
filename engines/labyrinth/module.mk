MODULE := engines/labyrinth

MODULE_OBJS := \
	apple2/loaders/apple2.o \
	apple2/loaders/apple_rooms.o \
	apple2/loaders/apple_scenes.o \
	apple2/loaders/apple_town.o \
	c64/loaders/c64.o \
	graphics/apple2/display.o \
	graphics/apple2/intro.o \
	graphics/apple2/slots.o \
	graphics/apple2/title.o \
	graphics/c64/intro.o \
	graphics/c64/playfield.o \
	graphics/c64/raster.o \
	graphics/c64/renderer.o \
	graphics/c64/resident_video.o \
	graphics/c64/room_display.o \
	graphics/c64/screen.o \
	graphics/c64/startup_clock.o \
	metaengine.o \
	shared/debugger.o \
	shared/game/actor_actions.o \
	shared/game/actor_motion.o \
	shared/game/actor_pose.o \
	shared/game/character.o \
	shared/game/goblin.o \
	shared/game/movement.o \
	shared/game/room.o \
	shared/game/room_script.o \
	shared/game/savegame.o \
	shared/game/scene_controller.o \
	shared/game/scene_entry.o \
	shared/game/scene_state.o \
	shared/game/state.o \
	shared/game/wheel.o \
	shared/input.o \
	shared/labyrinth.o \
	shared/loaders/media.o \
	shared/loaders/media_detection.o \
	shared/resources.o \
	shared/rooms/alph_and_ralph.o \
	shared/rooms/bog_of_eternal_stench.o \
	shared/rooms/brick_hallway.o \
	shared/rooms/door_knockers.o \
	shared/rooms/final_confrontation.o \
	shared/rooms/forest.o \
	shared/rooms/goblin_castle.o \
	shared/rooms/goblin_village.o \
	shared/rooms/hedge_maze.o \
	shared/rooms/labyrinth_entry.o \
	shared/rooms/movie_begins.o \
	shared/rooms/outer_hedge_maze.o \
	shared/rooms/persecution_of_ludo.o \
	shared/rooms/secret_corridor.o \
	shared/rooms/stone_corridor.o \
	shared/rooms/stone_faces.o \
	shared/rooms/underground.o \
	shared/rooms/upside_down_room.o \
	shared/rooms/wall_of_hands.o \
	shared/rooms/wise_mans_garden.o \
	shared/startup.o \
	shared/town/text.o \
	shared/town/town.o \
	shared/town/town_printer.o \
	sound/apple2/speaker.o \
	sound/c64/logo_audio.o \
	sound/c64/logo_score.o \
	sound/c64/score.o \
	sound/c64/sid.o

ifeq ($(ENABLE_LABYRINTH), DYNAMIC_PLUGIN)
PLUGIN := 1
endif
include $(srcdir)/rules.mk
DETECT_OBJS += $(MODULE)/detection.o

ifneq ($(ENABLE_LABYRINTH), STATIC_PLUGIN)
DETECT_OBJS += $(MODULE)/shared/loaders/media.o
DETECT_OBJS += $(MODULE)/shared/loaders/media_detection.o
endif
