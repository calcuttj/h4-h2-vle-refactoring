cmake_minimum_required(VERSION 3.20)
project(protodune_beam_particle LANGUAGES CXX)

find_package(ROOT 6.34 REQUIRED COMPONENTS RIO Tree ROOTNTuple)

# Match the C++ standard ROOT was built with (C++23 for the pixi build)
set(CMAKE_CXX_STANDARD ${ROOT_CXX_STANDARD})
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()

# Find the dictionary library (and its .pcm/.rootmap) next to the executable
set(CMAKE_BUILD_RPATH_USE_ORIGIN ON)
set(CMAKE_INSTALL_RPATH "$ORIGIN/../lib;${ROOT_LIBRARY_DIR}")

# --- SimpleBeamParticle library + ROOT dictionary -----------------------------
add_library(SimpleBeamParticle SHARED SimpleBeamParticle.c++)
target_include_directories(SimpleBeamParticle PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
  $<INSTALL_INTERFACE:include>)
target_link_libraries(SimpleBeamParticle PUBLIC ROOT::Core ROOT::RIO ROOT::Tree)

# Generates G__SimpleBeamParticle.cxx, adds it to the target, and produces
# libSimpleBeamParticle_rdict.pcm + libSimpleBeamParticle.rootmap
root_generate_dictionary(G__SimpleBeamParticle SimpleBeamParticle.h
  MODULE SimpleBeamParticle
  LINKDEF SimpleBeamParticleLinkDef.h)

# --- reformat_g4bl -------------------------------------------------------------
add_executable(reformat_g4bl reformat_g4bl.c++)
target_link_libraries(reformat_g4bl PRIVATE SimpleBeamParticle ROOT::ROOTNTuple)

# --- Environment script for this build directory -------------------------------
# `source build/<preset>/setup.sh` sets PATH, LD_LIBRARY_PATH and
# ROOT_INCLUDE_PATH for this ROOT and build, and removes other ROOT installations.
configure_file(cmake/setup.sh.in ${CMAKE_CURRENT_BINARY_DIR}/setup.sh @ONLY)

install(TARGETS reformat_g4bl RUNTIME DESTINATION bin)
install(TARGETS SimpleBeamParticle LIBRARY DESTINATION lib)
install(FILES SimpleBeamParticle.h DESTINATION include)
install(FILES
  ${CMAKE_CURRENT_BINARY_DIR}/libSimpleBeamParticle_rdict.pcm
  ${CMAKE_CURRENT_BINARY_DIR}/libSimpleBeamParticle.rootmap
  DESTINATION lib)
