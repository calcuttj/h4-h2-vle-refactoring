"""Read the RNTuple written by reformat_g4bl with uproot (no ROOT needed).

Usage:
    python examples/read_particles.py out.root
"""

import sys

import awkward as ak
import uproot

filename = sys.argv[1] if len(sys.argv) > 1 else "out.root"

ntuple = uproot.open(filename)["tree"]  # a ROOT::RNTuple
print(f"{ntuple.num_entries} entries")
print(ntuple.keys())

events = ntuple.arrays()  # one record per output event

# std::map<int, SimpleBeamParticle> becomes a list of (key, value) pairs
pairs = events.particle_map
track_ids = pairs["0"]  # map keys (TrackID)
particles = pairs["1"]  # map values: SimpleBeamParticle records

# Drop empty events (reformat_g4bl also stores them)
particles = particles[ak.num(particles) > 0]

# Per-particle quantities: events * particles
print("PDGid:   ", particles.PDGid)
print("TrackID: ", particles.TrackID)

# Per-crossing quantities: events * particles * detectors
print("detectors:", particles.detectors)
print("Pz:       ", particles.Pz)

# Example: Pz of every particle at TOF1
at_tof1 = particles.detectors == "VirtualDetector/TOF1"
print("Pz at TOF1:", ak.flatten(particles.Pz[at_tof1], axis=None))

# Example: count particles that reached the NP04 front face
reached = ak.any(particles.detectors == "Detector/NP04front", axis=-1)
print(ak.sum(reached), "particles reached Detector/NP04front")

# First event as plain Python objects
print(events[0].tolist())

# For large files, read in chunks instead of all at once
for chunk in ntuple.iterate(step_size=100_000):
    print(f"chunk: {len(chunk)} events, {ak.sum(ak.num(chunk.particle_map))} particles")
