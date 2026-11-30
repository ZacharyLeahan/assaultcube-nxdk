XODK_TITLE := AssaultCube
XODK_DIR ?= $(CURDIR)/../../xodk/build/sdk/xodk
XODK_SDL_OPENGL := yes
XODK_SOURCES := platform_xodk.c ambience.c controllers.c map_rotation.c map_data.c level_assets.c match.cpp bot_route.cpp grenade.cpp navigation.c shot_light.c prop_depth.c gpu_render.c assets.s lan/lan.cpp lan/enet_socket.c
ENET_DIR := ../source/enet
ENET_SOURCES := $(addprefix generated/lan/,callbacks.c host.c list.c packet.c peer.c protocol.c)
XODK_SOURCES += $(ENET_SOURCES)
XODK_CFLAGS_EXTRA := -I. -I$(ENET_DIR)/include
XODK_CXXFLAGS_EXTRA := $(XODK_CFLAGS_EXTRA) -fno-rtti
include $(XODK_DIR)/xodk.mk

$(call xodk_objects,$(ENET_SOURCES)): EXTRA_FLAGS += -UWIN32 -include lan/enet_platform.h
generated/lan/%.c: $(ENET_DIR)/%.c
	@mkdir -p $(@D)
	cp $< $@

$(call xodk_objects,assets.s): $(wildcard generated/*.bin)
$(XBOX_DIR)/default.xbe: generated/rotation/map_data.bin pack_xbe.py
$(XBOX_DIR)/default.xbe: private override CXBE := python3 $(CURDIR)/pack_xbe.py $(CXBE)
