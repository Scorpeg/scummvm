MODULE := engines/labyrinth

MODULE_OBJS := labyrinth.o town.o town_printer.o gate.o hallway.o goblin.o guards.o hands.o score.o startup_clock.o game_audio.o wheel.o state.o logo_score.o logo_audio.o media.o media_detection.o metaengine.o resources.o startup.o resident_video.o room_display.o scene_entry.o raster.o text.o room.o character.o actor_pose.o actor_actions.o actor_motion.o input.o movement.o playfield.o

ifeq ($(ENABLE_LABYRINTH), DYNAMIC_PLUGIN)
PLUGIN := 1
endif
include $(srcdir)/rules.mk
DETECT_OBJS += $(MODULE)/detection.o

ifneq ($(ENABLE_LABYRINTH), STATIC_PLUGIN)
DETECT_OBJS += $(MODULE)/media.o
DETECT_OBJS += $(MODULE)/media_detection.o
endif
