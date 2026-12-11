#!/usr/bin/env bash
# Open G4beamline's interactive 3D viewer (Qt/OpenGL) on the H4 beamline model.
#
# Usage:
#   g4bl/view_h4.sh [EVENTS_PER_RUN] [param=value ...]
#
#   EVENTS_PER_RUN  events drawn per "Start Run" in the viewer (default 10)
#   param=value     extra G4beamline parameters, e.g. momentumVLE=1 mbpsDef=-27.7
#
# In the window: press "Start Run" to simulate and draw a run of events; each run
# is a separate picture. See the "useful tips" tab for mouse controls.
#
# Defaults match the H4_v34b_0.5GeV_-27.7 sample (momentumVLE=0.5). The deck
# generates pi+ for the first 70% of events, then protons, then kaons, so the
# first runs show only pi+ primaries.
#
# Environment overrides:
#   G4BL_DIR  G4beamline installation         (default ~/g4bl)
#   H4_DECK   directory containing H4.in       (default ~/DUNE_G4BL_H4_H2)
#   RUN_DIR   working directory for the run    (default <project>/build/g4bl_view)
#
# Why the LD_PRELOAD: this G4beamline 3.06 build is self-contained for CentOS 7.
# Its RPATH loads its own glibc 2.17, libstdc++, X11 libraries, etc. These clash
# with this system's libraries and GPU drivers. Preloading the system copies
# (list below) takes precedence over the bundled ones. Nothing in the
# G4beamline installation is modified.

set -euo pipefail

G4BL_DIR=${G4BL_DIR:-$HOME/g4bl}
H4_DECK=${H4_DECK:-$HOME/DUNE_G4BL_H4_H2}
here=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
RUN_DIR=${RUN_DIR:-$here/../build/g4bl_view}

events_per_run=10
if [[ $# -gt 0 && $1 =~ ^[0-9]+$ ]]; then
    events_per_run=$1
    shift
fi

[[ -x $G4BL_DIR/bin/g4bl ]] || { echo "view_h4.sh: no G4beamline at $G4BL_DIR (set G4BL_DIR)" >&2; exit 1; }
[[ -f $H4_DECK/H4.in ]]     || { echo "view_h4.sh: no H4.in in $H4_DECK (set H4_DECK)" >&2; exit 1; }
[[ -n ${DISPLAY:-} ]]       || { echo "view_h4.sh: DISPLAY is not set; the viewer needs an X display" >&2; exit 1; }
[[ -d $HOME/Geant4Data ]]   || echo "view_h4.sh: warning: ~/Geant4Data not found; Geant4 will fail to initialise" >&2

# Run from a scratch directory: the deck includes files and field maps by
# relative path, and G4beamline writes its output .root file to the cwd.
mkdir -p "$RUN_DIR"
RUN_DIR=$(cd "$RUN_DIR" && pwd)
for f in "$H4_DECK"/*.in "$H4_DECK"/*.map; do
    [[ -e $f ]] && ln -sfn "$f" "$RUN_DIR/"
done

# System copies of libraries that G4beamline also bundles. Each group:
#   glibc       - the bundled 2.17 clashes with system libraries
#   C++ runtime - Mesa's driver (libgallium/LLVM) needs a modern libstdc++;
#                 with the bundled GCC 4.8 one it can't load, and Qt aborts
#                 with "Could not initialize GLX"
#   X11/xcb, libdrm, compression, ... - shared by Qt and the system GL drivers
#   GL dispatch - libglvnd, which picks the Mesa or NVIDIA driver
# All are backward compatible with the old binary.
sys=/lib/x86_64-linux-gnu
preload=""
for lib in libc.so.6 libm.so.6 libpthread.so.0 libdl.so.2 librt.so.1 libresolv.so.2 \
           libstdc++.so.6 libgcc_s.so.1 \
           libz.so.1 liblzma.so.5 libelf.so.1 libexpat.so.1 libdrm.so.2 \
           libXau.so.6 libxcb.so.1 libxcb-glx.so.0 libxcb-randr.so.0 libxcb-shm.so.0 \
           libxcb-sync.so.1 libxcb-xfixes.so.0 libX11.so.6 libX11-xcb.so.1 libXext.so.6 \
           libGLdispatch.so.0 libGLX.so.0 libGL.so.1 libEGL.so.1; do
    [[ -e $sys/$lib ]] && preload+="${preload:+ }$sys/$lib"
done

cd "$RUN_DIR"
echo "view_h4.sh: running in $RUN_DIR ($events_per_run events per run)" >&2

# totNumEv bounds the total events available across all runs; it must be a
# multiple of 50 so the 70/24/6 % pi/p/K split gives whole numbers of events.
exec env -u LD_LIBRARY_PATH -u ROOTSYS LD_PRELOAD="$preload" \
    "$G4BL_DIR/bin/g4bl" H4.in "viewer=best,$events_per_run" \
    momentumVLE=0.5 totNumEv=1000 "$@"
