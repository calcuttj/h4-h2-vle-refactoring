// Read the RNTuple written by reformat_g4bl.
//
// Usage (see README.md for the environment setup):
//   root -l -b -q 'examples/read_particles.C("out.root")'

#include <ROOT/RNTupleReader.hxx>
#include "SimpleBeamParticle.h"

#include <iostream>
#include <map>

void read_particles(const char *filename = "out.root", long long max_print = 5)
{
   auto reader = ROOT::RNTupleReader::Open("tree", filename);
   reader->PrintInfo();

   // Read-only view of the "particle_map" field: TrackID -> SimpleBeamParticle
   auto particle_map = reader->GetView<std::map<int, SimpleBeamParticle>>("particle_map");

   long long printed = 0;
   for (auto i : reader->GetEntryRange()) {
      const auto &particles = particle_map(i);
      if (particles.empty())
         continue; // reformat_g4bl also stores empty events

      std::cout << "=== Entry " << i << ": " << particles.size() << " particles\n";
      for (const auto &[trackID, p] : particles) {
         std::cout << "TrackID " << trackID << "  PDG " << p.PDGid << "  parent " << p.ParentID << "\n";
         // One element per detector the particle crossed
         for (size_t j = 0; j < p.detectors.size(); ++j) {
            std::cout << "    " << p.detectors[j] << "  x=" << p.x[j] << " y=" << p.y[j] << " z=" << p.z[j]
                      << "  P=(" << p.Px[j] << ", " << p.Py[j] << ", " << p.Pz[j] << ")  t=" << p.t[j] << "\n";
         }
      }
      std::cout << std::endl;
      if (++printed >= max_print)
         break;
   }
}
