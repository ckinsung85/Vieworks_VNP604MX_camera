CXX ?= g++
EGRABBER_INCLUDE ?= /opt/euresys/egrabber/include
QT_HEADERS ?= $(shell qmake -query QT_INSTALL_HEADERS 2>/dev/null)
QT_LIBS ?= $(shell qmake -query QT_INSTALL_LIBS 2>/dev/null)
QT_HOST_BINS ?= $(shell qmake -query QT_HOST_BINS 2>/dev/null)
MOC ?= $(QT_HOST_BINS)/moc
BUILD_DIR := build

CPPFLAGS += -Iinclude -isystem $(EGRABBER_INCLUDE)
CXXFLAGS += -std=c++17 -O2 -Wall -Wextra -pthread -fPIC
LDLIBS += -ldl -pthread -lrt
QT_INCLUDES := -I$(QT_HEADERS) -I$(QT_HEADERS)/QtWidgets -I$(QT_HEADERS)/QtGui -I$(QT_HEADERS)/QtCore
QT_LDLIBS := -L$(QT_LIBS) -lQt5Widgets -lQt5Gui -lQt5Core

COMMON_SOURCES := src/config.cpp src/checked_math.cpp src/pixel_format.cpp src/camera.cpp src/camera_metadata.cpp src/image_io.cpp src/acquisition_result.cpp
NATIVE_SOURCES := $(COMMON_SOURCES) src/acquire_image.cpp
SHIFT_SOURCES := $(COMMON_SOURCES) src/pixel_shift.cpp src/acquire_pixel_shift.cpp
FLAT_FIELD_SOURCES := $(COMMON_SOURCES) src/flat_field.cpp src/flat_field_tool.cpp
GUI_MOC := $(BUILD_DIR)/moc_camera_worker.cpp $(BUILD_DIR)/moc_image_view.cpp $(BUILD_DIR)/moc_main_window.cpp $(BUILD_DIR)/moc_snapshot_worker.cpp
GUI_SOURCES := $(COMMON_SOURCES) src/focus_metric.cpp src/acquisition_process.cpp src/acquisition_settings_dialog.cpp src/camera_worker.cpp src/image_view.cpp src/main_window.cpp src/snapshot_worker.cpp src/live_view.cpp $(GUI_MOC)

objects = $(patsubst src/%.cpp,$(BUILD_DIR)/%.o,$(filter src/%.cpp,$1)) \
          $(patsubst $(BUILD_DIR)/%.cpp,$(BUILD_DIR)/%.o,$(filter $(BUILD_DIR)/%.cpp,$1))
NATIVE_OBJECTS := $(call objects,$(NATIVE_SOURCES))
SHIFT_OBJECTS := $(call objects,$(SHIFT_SOURCES))
FLAT_FIELD_OBJECTS := $(call objects,$(FLAT_FIELD_SOURCES))
GUI_OBJECTS := $(call objects,$(GUI_SOURCES))
DEPFILES := $(sort $(NATIVE_OBJECTS:.o=.d) $(SHIFT_OBJECTS:.o=.d) $(FLAT_FIELD_OBJECTS:.o=.d) $(GUI_OBJECTS:.o=.d))

.PHONY: all clean
all: $(BUILD_DIR)/acquire_image $(BUILD_DIR)/acquire_pixel_shift $(BUILD_DIR)/live_view $(BUILD_DIR)/flat_field_tool

$(BUILD_DIR)/acquire_image: $(NATIVE_OBJECTS)
	$(CXX) $^ -o $@ $(LDLIBS)

$(BUILD_DIR)/acquire_pixel_shift: $(SHIFT_OBJECTS)
	$(CXX) $^ -o $@ $(LDLIBS)

$(BUILD_DIR)/flat_field_tool: $(FLAT_FIELD_OBJECTS)
	$(CXX) $^ -o $@ $(LDLIBS)

$(BUILD_DIR)/live_view: $(GUI_OBJECTS)
	$(CXX) $^ -o $@ $(LDLIBS) $(QT_LDLIBS)

$(BUILD_DIR)/%.o: src/%.cpp
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(QT_INCLUDES) $(CXXFLAGS) -MMD -MP -c $< -o $@

$(BUILD_DIR)/%.o: $(BUILD_DIR)/%.cpp
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(QT_INCLUDES) $(CXXFLAGS) -MMD -MP -c $< -o $@

$(BUILD_DIR)/moc_%.cpp: include/vnp/%.h
	@mkdir -p $(BUILD_DIR)
	$(MOC) $< -o $@

-include $(DEPFILES)

clean:
	rm -rf $(BUILD_DIR)
