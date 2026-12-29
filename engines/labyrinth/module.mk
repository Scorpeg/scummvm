MODULE := engines/labyrinth

MODULE_OBJS := \
	metaengine.o \
	msx/loaders/media.o \
	shared/game_console.o \
	shared/loaders/d88.o \
	shared/loaders/media.o \
	shared/loaders/media_detection.o

ifdef ENABLE_LABYRINTH_MAIN
MODULE_OBJS += \
	apple2/graphics/display.o \
	apple2/graphics/intro.o \
	apple2/graphics/slots.o \
	apple2/graphics/title.o \
	apple2/loaders/apple2.o \
	apple2/loaders/apple_rooms.o \
	apple2/loaders/apple_scenes.o \
	apple2/loaders/apple_town.o \
	apple2/sound/speaker.o \
	c64/graphics/intro.o \
	c64/graphics/playfield.o \
	c64/graphics/renderer.o \
	c64/graphics/screen.o \
	c64/graphics/startup_clock.o \
	c64/loaders/c64.o \
	c64/sound/logo_audio.o \
	c64/sound/logo_score.o \
	c64/sound/score.o \
	c64/sound/sid.o \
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
	shared/graphics/raster.o \
	shared/graphics/renderer.o \
	shared/graphics/resident_video.o \
	shared/graphics/room_display.o \
	shared/input.o \
	shared/labyrinth.o \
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
	shared/town/town_printer.o
endif

ifdef ENABLE_LABYRINTH_MSX
MODULE_OBJS += \
	msx/engine.o \
	msx/game/clock.o \
	msx/game/commands.o \
	msx/game/dispatch.o \
	msx/game/input.o \
	msx/game/motion.o \
	msx/game/opening.o \
	msx/game/runtime.o \
	msx/game/saves.o \
	msx/game/session.o \
	msx/game/wheels.o \
	msx/graphics/drawing.o \
	msx/graphics/intro.o \
	msx/graphics/messages.o \
	msx/graphics/pages.o \
	msx/graphics/palette.o \
	msx/graphics/sprites.o \
	msx/graphics/wheel_strip.o \
	msx/loaders/cartridge.o \
	msx/rooms/bog.o \
	msx/rooms/capture.o \
	msx/rooms/corridors.o \
	msx/rooms/door_knockers.o \
	msx/rooms/finale.o \
	msx/rooms/first_hedge.o \
	msx/rooms/forest.o \
	msx/rooms/goblin_castle.o \
	msx/rooms/guards.o \
	msx/rooms/hedge_map.o \
	msx/rooms/helping_hands.o \
	msx/rooms/long_hedge.o \
	msx/rooms/ludo.o \
	msx/rooms/outer_wall.o \
	msx/rooms/passage.o \
	msx/rooms/patrol.o \
	msx/rooms/pursuer.o \
	msx/rooms/rescue.o \
	msx/rooms/secret_corridor.o \
	msx/rooms/stone_corridor.o \
	msx/rooms/stone_faces.o \
	msx/rooms/underground.o \
	msx/rooms/upside_down.o \
	msx/rooms/village.o \
	msx/rooms/wise_garden.o \
	msx/sound/fm.o \
	msx/sound/output.o \
	msx/sound/psg.o
endif

ifdef ENABLE_LABYRINTH_SCRIPTS
MODULE_OBJS += \
	pc88/graphics/text.o \
	pc88/sound/output.o \
	pc88/sound/track.o \
	shared/game/field.o \
	shared/game/field_actions.o \
	shared/game/field_actors.o \
	shared/game/field_motion.o \
	shared/game/interpreter.o \
	shared/game/scene_session.o \
	shared/game/script_engine.o \
	shared/game/script_input.o \
	shared/game/script_keymaps.o \
	shared/game/script_save.o \
	shared/game/word_wheels.o \
	shared/graphics/field_view.o \
	shared/graphics/planar.o \
	shared/graphics/presentation.o \
	shared/graphics/scene_text.o \
	shared/loaders/scene_data.o \
	shared/sound/scene_sound.o \
	shared/sound/track_player.o \
	x1/graphics/text.o \
	x1/sound/draw_clock.o \
	x1/sound/output.o \
	x1/sound/track.o
endif

ifeq ($(ENABLE_LABYRINTH), DYNAMIC_PLUGIN)
PLUGIN := 1
endif
include $(srcdir)/rules.mk
DETECT_OBJS += $(MODULE)/detection.o

ifneq ($(ENABLE_LABYRINTH), STATIC_PLUGIN)
DETECT_OBJS += $(MODULE)/msx/loaders/media.o
DETECT_OBJS += $(MODULE)/shared/loaders/d88.o
DETECT_OBJS += $(MODULE)/shared/loaders/media.o
DETECT_OBJS += $(MODULE)/shared/loaders/media_detection.o
endif
