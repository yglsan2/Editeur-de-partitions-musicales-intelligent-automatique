cmake_minimum_required(VERSION 3.16)
project(ScoreEditor VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Svg)

# FluidSynth pour support SF2 (banques sonores)
find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
  pkg_check_modules(FluidSynth QUIET fluidsynth)
endif()
if(FluidSynth_FOUND)
  set(HAVE_FLUIDSYNTH 1)
endif()

qt_standard_project_setup()

# Bibliothèque cœur : modèle de partition
add_library(score_core
  src/core/score.cpp
  src/core/measure.cpp
  src/core/staff.cpp
  src/core/duration.cpp
  src/core/pitch.cpp
)
target_include_directories(score_core PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_link_libraries(score_core PUBLIC Qt6::Core)

# Moteur de rendu notation
add_library(notation_renderer
  src/renderer/notationrenderer.cpp
  src/renderer/notationpainter.cpp
)
target_include_directories(notation_renderer PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_link_libraries(notation_renderer PUBLIC score_core Qt6::Core Qt6::Gui Qt6::Widgets)

# Module audio : banques sonores (SF2) + FluidSynth (optionnel)
if(HAVE_FLUIDSYNTH)
  add_compile_definitions(HAVE_FLUIDSYNTH)
endif()
add_library(score_audio
  src/audio/soundbank.cpp
  src/audio/synth_engine.cpp
  src/audio/playback_clock.cpp
)
target_include_directories(score_audio PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(score_audio PUBLIC Qt6::Core score_core)
if(HAVE_FLUIDSYNTH)
  target_include_directories(score_audio PRIVATE ${FluidSynth_INCLUDE_DIRS})
  target_link_libraries(score_audio PRIVATE ${FluidSynth_LIBRARIES})
  target_compile_options(score_audio PRIVATE ${FluidSynth_CFLAGS_OTHER})
endif()

# Application éditeur
add_executable(score_editor
  src/editor/main.cpp
  src/editor/mainwindow.cpp
  src/editor/scoreview.cpp
  src/editor/shortcuts.cpp
  src/editor/undocommands.cpp
  src/editor/score_json.cpp
  src/audio/playback_engine.cpp
  include/score/editor/mainwindow.hpp
  include/score/editor/scoreview.hpp
  include/score/audio/playback_engine.hpp
)
target_include_directories(score_editor PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_link_libraries(score_editor PRIVATE
  notation_renderer score_core score_audio Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Svg
)
