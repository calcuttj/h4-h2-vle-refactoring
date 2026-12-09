# protodune_beam_particle

`reformat_g4bl` converts G4beamline virtual-detector output into one entry per
beam event. Each entry holds every particle in that event and every detector the
particle crossed. The output is a ROOT **RNTuple**, and each particle is stored
as a `SimpleBeamParticle`.

## Contents

| File | Purpose |
|---|---|
| `reformat_g4bl.c++` | The converter executable |
| `SimpleBeamParticle.h/.c++` | `SimpleBeamParticle` (persistent) and `DetectorHolder` (input-reading helper) |
| `SimpleBeamParticleLinkDef.h` | Selects which classes get a ROOT dictionary |
| `CMakeLists.txt` | Builds `libSimpleBeamParticle.so` (with dictionary) and `reformat_g4bl` |
| `CMakePresets.json` | Shared `default` preset (uses the ROOT in your environment) |
| `CMakeUserPresets.json` | Machine-specific presets, e.g. `pixi` (git-ignored) |
| `cmake/setup.sh.in` | Template for `build/<preset>/setup.sh`, the runtime environment script |
| `examples/` | Example readers in C++ and in Python (uproot) |

## Building

Requirements: CMake ≥ 3.21 and ROOT ≥ 6.34, where RNTuple is a stable API.
Build with the same compiler that was used to build your ROOT.

### With the pixi ROOT (`~/.pixi/envs/root`)

```bash
cmake --preset pixi
cmake --build --preset pixi -j
```

Outputs go to `build/pixi/`: `reformat_g4bl`, `libSimpleBeamParticle.so`,
`libSimpleBeamParticle_rdict.pcm`, and `libSimpleBeamParticle.rootmap`. The
executable finds the library through its RPATH, so you don't need to set
`LD_LIBRARY_PATH` to run it.

The `pixi` preset is defined in `CMakeUserPresets.json`. It sets
`CMAKE_PREFIX_PATH` to the pixi environment and selects the conda compiler
(`x86_64-conda-linux-gnu-c++`) that pixi's ROOT was built with.

### With any other ROOT

Set up that ROOT, then use the `default` preset:

```bash
source /path/to/root/bin/thisroot.sh
cmake --preset default
cmake --build --preset default -j
```

You can also choose a ROOT explicitly, without sourcing anything:

```bash
cmake -S . -B build/other -DROOT_DIR=/path/to/root/cmake -DCMAKE_CXX_COMPILER=$(/path/to/root/bin/root-config --cxx)
cmake --build build/other -j
```

Use a separate build directory for each ROOT installation. CMake fixes the
compiler and ROOT location when a build directory is first configured.

To add your own preset, add an entry to `CMakeUserPresets.json` that
`"inherits": "default"` and sets `CMAKE_PREFIX_PATH` and `CMAKE_CXX_COMPILER`.

## Setting up the environment

Each build directory contains a generated `setup.sh`. Source it once per
terminal before running anything:

```bash
source build/pixi/setup.sh
```

It does the following:
- Puts the ROOT this build uses first on `PATH`, so `root`, `root-config`,
  and the compiler that ACLiC needs (for `.C+` macros) all match the build.
- Puts the build directory on `LD_LIBRARY_PATH`, so ROOT loads the
  `SimpleBeamParticle` dictionary automatically.
- Puts the source directory on `ROOT_INCLUDE_PATH`, so macros can
  `#include "SimpleBeamParticle.h"`.
- Removes any other ROOT installation from `PATH` and `LD_LIBRARY_PATH`, and
  unsets `ROOTSYS` if it points to a different ROOT. It prints what it removed.

Sourcing it more than once is harmless. It has been tested in bash.

> **Why the cleanup matters.** If another ROOT is set up in your shell (for
> example by sourcing its `thisroot.sh`), ROOT 6.40 can load that version's
> libraries and segfault in `TGenericClassInfo::AdoptAlternate`. Sourcing
> `setup.sh` prevents this. To return to the other ROOT, open a new terminal.

> **Python.** With the pixi build, `setup.sh` also puts the pixi
> environment's `python`/`python3` first on `PATH`. That Python includes
> PyROOT 6.40, but it doesn't have uproot unless you add it (see below).

## Running

```bash
source build/pixi/setup.sh
build/pixi/reformat_g4bl -i H4_v34b_0.5GeV_-27.7_10M_496.root -o out.root [-n N] [--start EVENT] [--skip-empty] [-v]
```

| Option | Meaning |
|---|---|
| `-i FILE` | G4beamline input file (`VirtualDetector/*` and `Detector/NP04front` ntuples) |
| `-o FILE` | Output file (recreated) |
| `-n N` | Stop after N non-empty events |
| `--start EVENT` | Start at G4beamline `EventID` EVENT instead of the earliest one in the file |
| `--skip-empty` | Don't write entries for events with no particles (about 18% of events in the H4 10M sample) |
| `-v` | Verbose printout |

## Output format

The output file contains a single RNTuple named **`tree`** with one field:

```
particle_map : std::map<std::int32_t, SimpleBeamParticle>   // TrackID -> particle
```

By default there is one entry for each G4beamline `EventID`, from the starting
event onward. Events with no particles are written as entries with an empty map.
With `--skip-empty` they are left out, so the entry number no longer corresponds
to the `EventID`; use the particles' `EventID` member instead.

`SimpleBeamParticle` contains:

| Member | Type | Meaning |
|---|---|---|
| `TrackID`, `ParentID`, `PDGid`, `EventID` | `int` | Particle identity (one value per particle) |
| `detectors` | `std::vector<std::string>` | Detectors crossed, in processing order (e.g. `VirtualDetector/TOF1`) |
| `x`, `y`, `z` | `std::vector<float>` | Position at each crossing |
| `Px`, `Py`, `Pz` | `std::vector<float>` | Momentum at each crossing |
| `t` | `std::vector<float>` | Time at each crossing |

Index `j` of every vector refers to the same crossing, `detectors[j]`. Units are
G4beamline's: mm, MeV/c, and ns.

## Reading the output

### C++ / ROOT

Reading `SimpleBeamParticle` objects in C++ requires the dictionary and the
header. After `source build/pixi/setup.sh`, ROOT loads the dictionary
automatically through `libSimpleBeamParticle.rootmap`, and `#include
"SimpleBeamParticle.h"` resolves through `ROOT_INCLUDE_PATH`:

```bash
source build/pixi/setup.sh
root -l -b -q 'examples/read_particles.C("out.root")'     # interpreted
root -l -b -q 'examples/read_particles.C+("out.root")'    # compiled with ACLiC
```

If you see `'SimpleBeamParticle.h' file not found`, or a segfault on startup,
`setup.sh` hasn't been sourced in this terminal.

The core of [examples/read_particles.C](examples/read_particles.C):

```cpp
#include <ROOT/RNTupleReader.hxx>
#include "SimpleBeamParticle.h"

auto reader = ROOT::RNTupleReader::Open("tree", "out.root");
auto particle_map = reader->GetView<std::map<int, SimpleBeamParticle>>("particle_map");

for (auto i : reader->GetEntryRange()) {
   for (const auto &[trackID, p] : particle_map(i)) {
      for (size_t j = 0; j < p.detectors.size(); ++j) {
         // p.detectors[j], p.x[j], p.y[j], p.z[j], p.Px[j], p.Py[j], p.Pz[j], p.t[j]
      }
   }
}
```

Useful one-liners in an interactive `root` session:

```cpp
auto r = ROOT::RNTupleReader::Open("tree", "out.root");
r->PrintInfo();   // schema and entry count
r->Show(0);       // dump entry 0 as JSON
```

### Python with uproot

Recent uproot versions read RNTuples without a ROOT installation and without
the `SimpleBeamParticle` dictionary. This was tested with uproot 5.7.6 and
awkward 2.13.0. Install it in whichever Python you use:

```bash
pip install uproot awkward
# or add it to the pixi environment:
pixi global add --environment root uproot awkward
# or run once, without installing anything:
uv run --with uproot --with awkward python examples/read_particles.py out.root
```

The map becomes a list of `(key, value)` pairs per event. Field `"0"` holds the
`TrackID` keys and field `"1"` holds the `SimpleBeamParticle` records:

```python
import uproot
import awkward as ak

ntuple = uproot.open("out.root")["tree"]
events = ntuple.arrays()

particles = events.particle_map["1"]                # events * particles
particles = particles[ak.num(particles) > 0]        # drop empty events

particles.PDGid                                     # events * particles
particles.detectors                                 # events * particles * crossings
particles.Pz                                        # events * particles * crossings

# Pz of every particle at TOF1
at_tof1 = particles.detectors == "VirtualDetector/TOF1"
pz_tof1 = ak.flatten(particles.Pz[at_tof1], axis=None)

# Particles that reached the NP04 front face
reached = ak.any(particles.detectors == "Detector/NP04front", axis=-1)

# Large files: process in chunks
for chunk in ntuple.iterate(step_size=100_000):
    ...
```

A runnable version is in [examples/read_particles.py](examples/read_particles.py).
