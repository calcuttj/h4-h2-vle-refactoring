#include <TTree.h>
#include <TFile.h>
#include <ROOT/RNTupleModel.hxx>
#include <ROOT/RNTupleWriter.hxx>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <limits>
#include <map>
#include <memory>
#include "SimpleBeamParticle.h"
bool verbose = false;

// class DetectorHolder {

// public:
//     float x{0};
//     float y{0};
//     float z{0};
//     float Px{0};
//     float Py{0};
//     float Pz{0};
//     float t{0};
//     float PDGid{0};
//     float EventID{0};
//     float TrackID{0};
//     float ParentID{0};
//     int current_event{0};
//     bool done{false};
//     std::map<std::string, float *> branches{
//         {"x", &x},
//         {"y", &y},
//         {"z", &z},
//         {"Px", &Px},
//         {"Py", &Py},
//         {"Pz", &Pz},
//         {"t", &t},
//         {"PDGid", &PDGid},
//         {"EventID", &EventID},
//         {"TrackID", &TrackID},
//         {"ParentID", &ParentID}
//     };
//     // TTree * fTree = 0x0;
//     void SetTree(TTree * tree) {
//         // fTree = tree;
//         for (auto & [key, ptr] : branches) {
//             tree->SetBranchAddress(key.c_str(), ptr);
//         }
//     };

//     friend std::ostream& operator<<(std::ostream& os, const DetectorHolder& obj) {
//         os << "TrackID: " << obj.TrackID << "\n" <<
//               "PDGid: " << obj.PDGid << "\n" <<
//               "EventID: " << obj.EventID << "\n" <<
//               "ParentID: " << obj.ParentID << "\n" <<
//               "x: " << obj.x << "\n" <<
//               "y: " << obj.y << "\n" <<
//               "z: " << obj.z << "\n" <<
//               "t: " << obj.t << "\n" <<
//               "Px: " << obj.Px << "\n" <<
//               "Py: " << obj.Py << "\n" <<
//               "Pz: " << obj.Pz << "\n";
//         return os;
//     }
// };

// struct SimpleBeamParticle {


//     std::vector<float> x, y, z, Px, Py, Pz, t;
//     std::vector<std::string> detectors;
//     int PDGid{0}, EventID{0}, TrackID{0}, ParentID{0};

//     SimpleBeamParticle(DetectorHolder * holder, std::string name) {
//         TrackID = static_cast<int>(holder->TrackID);
//         PDGid = static_cast<int>(holder->PDGid);
//         EventID = static_cast<int>(holder->EventID);
//         ParentID = static_cast<int>(holder->ParentID);

//         detectors.push_back(name);
//         x.push_back(holder->x);
//         y.push_back(holder->y);
//         z.push_back(holder->z);
//         t.push_back(holder->t);
//         Px.push_back(holder->Px);
//         Py.push_back(holder->Py);
//         Pz.push_back(holder->Pz);
//     }

//     void merge(DetectorHolder * holder, std::string name, int overall_event) {
//         if (PDGid != 22 &&
//             ((TrackID != static_cast<int>(holder->TrackID)) ||
//             (PDGid != static_cast<int>(holder->PDGid)) ||
//             (EventID != static_cast<int>(holder->EventID)) || 
//             (ParentID != static_cast<int>(holder->ParentID)))
//             /*std::find(detectors.begin(), detectors.end(), name) != detectors.end()*/) {
//                 std::cerr << "(" << overall_event << ") This part: " << *this << "\nInput: (" << name << ") " << (*holder) << std::endl; 
//                 throw std::runtime_error("ATTEMPTING TO MERGE INVALID PARTS");
//             }
//         detectors.push_back(name);
//         x.push_back(holder->x);
//         y.push_back(holder->y);
//         z.push_back(holder->z);
//         t.push_back(holder->t);
//         Px.push_back(holder->Px);
//         Py.push_back(holder->Py);
//         Pz.push_back(holder->Pz);
//     }

//     friend std::ostream& operator<<(std::ostream& os, const SimpleBeamParticle& obj) {
//         os << "\tTrackID: " << obj.TrackID << "\n" <<
//               "\tPDGid: " << obj.PDGid << "\n" <<
//               "\tEventID: " << obj.EventID << "\n" <<
//               "\tParentID: " << obj.ParentID << "\n";
//               for (size_t i = 0; i < obj.detectors.size(); ++i) {
//                 os << "\t\t" << obj.detectors[i] << " " << obj.x[i] << " " << obj.y[i] << " " << obj.z[i] << " " << obj.t[i] << " " << obj.Px[i] << " " << obj.Py[i] << " " << obj.Pz[i] << "\n";
//               }
//         return os;
//     }

//     SimpleBeamParticle(){}
// };

// Index of the first entry with EventID >= event, or GetEntries() if there is
// none. Binary search: requires the tree to be sorted by EventID, which the
// merge in ProcessDetector already assumes.
int FirstEntryAtOrAfter(TTree * tree, DetectorHolder * holder, int event) {
    Long64_t lo = 0, hi = tree->GetEntries();
    while (lo < hi) {
        Long64_t mid = lo + (hi - lo) / 2;
        tree->GetEntry(mid);
        if (holder->EventID < event) lo = mid + 1;
        else hi = mid;
    }
    return static_cast<int>(lo);
}

bool ProcessDetector(TTree * tree, std::map<int, SimpleBeamParticle> & particle_map, DetectorHolder * holder, int overall_event, std::string name) {

    if (holder->done) {
        // std::cout << "Past " << name << std::endl;
        return true;
    }

    int i = holder->current_event;
    for (; i < tree->GetEntries(); ++i) {
        tree->GetEntry(i);
        if (verbose)
            std::cout << "Got event " << i << " in " << name << std::endl;
        
        if (holder->EventID > overall_event) {
            if (verbose) std::cout << "\t" << holder->EventID << " Past current event " << overall_event << std::endl;
            holder->current_event = i;
            break;
        }
        
        if (verbose) std::cout << *holder << std::endl;
        if (particle_map.find(holder->TrackID) == particle_map.end()) {
            particle_map.insert({holder->TrackID, SimpleBeamParticle(holder, name)});
        }
        else {
            particle_map[holder->TrackID].merge(holder, name, overall_event);
        }
    }
    if (i >= tree->GetEntries()) {
        holder->done = true;
    }


    if (holder->done) {
        // std::cout << "Past " << name << std::endl;
        return true;
    }

    return false;

}

// The 'detectors' (aka devices) through which particles may travel, in
// beamline order: the G4beamline ntuples read from the input file.
const std::vector<std::string> kH4Detectors = {
    "VirtualDetector/BeforeTarget",
    "VirtualDetector/AfterTarget",
    "VirtualDetector/TOF1",
    "VirtualDetector/COLL1",
    "VirtualDetector/BPROF1",
    "VirtualDetector/BPROF2",
    "VirtualDetector/BPROF3",
    "VirtualDetector/TRIG1",
    "VirtualDetector/BPROFEXT",
    "VirtualDetector/BPROF4",
    "VirtualDetector/TRIG2",
    "Detector/NP04front"
};

// H2 has no BPROFEXT, and ends at NP02 instead of NP04
const std::vector<std::string> kH2Detectors = {
    "VirtualDetector/BeforeTarget",
    "VirtualDetector/AfterTarget",
    "VirtualDetector/TOF1",
    "VirtualDetector/COLL1",
    "VirtualDetector/BPROF1",
    "VirtualDetector/BPROF2",
    "VirtualDetector/BPROF3",
    "VirtualDetector/TRIG1",
    "VirtualDetector/BPROF4",
    "VirtualDetector/TRIG2",
    "Detector/NP02front"
};

void PrintUsage(std::ostream & os, const char * prog) {
    os << "Usage: " << prog << " -i INPUT -o OUTPUT [options]\n"
          "\n"
          "Merge G4beamline virtual-detector ntuples into one RNTuple entry per event\n"
          "(field \"particle_map\": TrackID -> SimpleBeamParticle).\n"
          "\n"
          "Required:\n"
          "  -i FILE         G4beamline output file\n"
          "  -o FILE         Output file (recreated)\n"
          "\n"
          "Beamline (default: --h4):\n"
          "  --h4            H4 beamline to NP04 (includes BPROFEXT, ends at Detector/NP04front)\n"
          "  --h2            H2 beamline to NP02 (no BPROFEXT, ends at Detector/NP02front)\n"
          "\n"
          "Options:\n"
          "  -n N            Stop after N non-empty events\n"
          "  --start EVENT   Start at G4beamline EventID EVENT instead of the earliest in the file\n"
          "  --skip-empty    Don't write entries for events with no particles\n"
          "  -v              Verbose printout\n"
          "  -h, --help      Show this help and exit\n";
}

int main(int argc, char ** argv) {
// int reformat_g4bl(std::string input_file, std::string output_file, int n=-1) {
    std::string input_file{""}, output_file{""};
    int start = std::numeric_limits<int>::max();
    int max_events{std::numeric_limits<int>::max()};
    bool skip_empty = false;
    std::string beamline{""};

    auto usage_error = [&](const std::string & msg) {
        std::cerr << argv[0] << ": " << msg << "\n\n";
        PrintUsage(std::cerr, argv[0]);
        std::exit(1);
    };
    // Value following a flag, e.g. the FILE in "-i FILE"
    auto next_value = [&](int & iarg) -> const char * {
        if (iarg + 1 >= argc) usage_error(std::string("missing value after ") + argv[iarg]);
        return argv[++iarg];
    };
    auto set_beamline = [&](const std::string & name) {
        if (!beamline.empty() && beamline != name) usage_error("--h4 and --h2 are mutually exclusive");
        beamline = name;
    };

    for (int iarg = 1; iarg < argc; ++iarg) {
        if (strcmp(argv[iarg], "-h") == 0 || strcmp(argv[iarg], "--help") == 0) {
            PrintUsage(std::cout, argv[0]);
            return 0;
        }
        else if (strcmp(argv[iarg], "-i") == 0) {
            input_file = next_value(iarg);
            std::cout << "INPUT FILE " << input_file << std::endl;
        }
        else if (strcmp(argv[iarg], "-o") == 0) {
            output_file = next_value(iarg);
            std::cout << "OUTPUT FILE " << output_file << std::endl;
        }
        else if (strcmp(argv[iarg], "-n") == 0) {
            int these_max_events = std::atoi(next_value(iarg));
            if (these_max_events > 0) max_events = these_max_events;
            std::cout << "Max events: " << max_events << std::endl;
        }
        else if (strcmp(argv[iarg], "-v") == 0) {
            std::cout << "RUNNING VERBOSELY" << std::endl;
            verbose = true;
        }
        else if (strcmp(argv[iarg], "--start") == 0) {
            start = std::atoi(next_value(iarg));
            std::cout << "START AT " << start << std::endl;
        }
        else if (strcmp(argv[iarg], "--skip-empty") == 0) {
            skip_empty = true;
            std::cout << "NOT WRITING EMPTY EVENTS" << std::endl;
        }
        else if (strcmp(argv[iarg], "--h4") == 0) {
            set_beamline("H4");
        }
        else if (strcmp(argv[iarg], "--h2") == 0) {
            set_beamline("H2");
        }
        else {
            usage_error(std::string("unknown argument '") + argv[iarg] + "'");
        }
    }
    if (input_file.empty()) usage_error("no input file (-i)");
    if (output_file.empty()) usage_error("no output file (-o)");
    if (beamline.empty()) beamline = "H4";

    const std::vector<std::string> & next_detector_list = (beamline == "H2") ? kH2Detectors : kH4Detectors;

    std::cout << "Beamline " << beamline << ". Will process\n";
    for (const auto & s : next_detector_list) std::cout << "\t" << s << std::endl;

    //Open the input file and grab the first detector
    TFile * f = TFile::Open(input_file.c_str());
    if (!f || f->IsZombie()) {
        std::cerr << "Could not open input file " << input_file << std::endl;
        return 1;
    }
    // Every detector of the chosen beamline must be present; a missing one
    // usually means the file is from the other beamline.
    for (const auto & s : next_detector_list) {
        if (!f->Get<TTree>(s.c_str())) {
            std::cerr << "Input file has no tree " << s << " required for " << beamline << ".";
            if (beamline == "H4" && f->Get<TTree>("Detector/NP02front")) std::cerr << " It looks like an H2 file: try --h2.";
            if (beamline == "H2" && f->Get<TTree>("Detector/NP04front")) std::cerr << " It looks like an H4 file: try --h4.";
            std::cerr << std::endl;
            return 1;
        }
    }
    //TTree * first_tree = (TTree*)f->Get(first_detector.c_str());

    //Make a representation of it and set the branches
    //DetectorHolder before_target;
    //before_target.SetTree(first_tree);
    //first_tree->GetEntry(0);

    //Also make reps for each other tree
    std::map<std::string, TTree*> next_trees;
    std::map<std::string, DetectorHolder*> next_holders;
    
    int overall_event = std::numeric_limits<int>::max();
    int max_tree_count = 0;
    for (const auto & s : next_detector_list) {
        next_trees.insert({s, (TTree*)f->Get(s.c_str())});
        DetectorHolder * holder = new DetectorHolder();
        holder->SetTree(next_trees[s]);
        next_holders.insert({s, holder});
        next_holders[s]->SetTree(next_trees[s]);
        int entries = next_trees[s]->GetEntries();
        if (entries == 0) {
            // Nothing to read; GetEntry(0) would leave EventID at 0
            std::cout << "No entries in " << s << std::endl;
            continue;
        }
        next_trees[s]->GetEntry(0);

        //Get the earliest event
        std::cout << "First event in " << s << " " << next_holders[s]->EventID << std::endl;
        if (next_holders[s]->EventID < overall_event) {
            overall_event = next_holders[s]->EventID;
        }
        max_tree_count = (max_tree_count < entries) ? entries : max_tree_count;
    }
    // std::cout << "Max count " << max_tree_count << std::endl;
    max_events = (max_events > max_tree_count) ? max_tree_count : max_events;
    std::cout << "Max events: " << max_events << std::endl;

    if (start != std::numeric_limits<int>::max()) {
        overall_event = start;
        // Move each detector's cursor past the events before `start`, so they
        // are not merged into the first processed event.
        for (const auto & s : next_detector_list) {
            next_holders[s]->current_event = FirstEntryAtOrAfter(next_trees[s], next_holders[s], start);
            std::cout << "First entry at/after event " << start << " in " << s << ": "
                      << next_holders[s]->current_event << " / " << next_trees[s]->GetEntries() << std::endl;
        }
    }

    int bt_count = -1;
    // bool first_ibt = true;

    // Output: an RNTuple named "tree" with a single field, "particle_map".
    // The writer owns the map; particle_map refers to the object that
    // writer->Fill() serializes on every call.
    auto model = ROOT::RNTupleModel::Create();
    auto particle_map_ptr = model->MakeField<std::map<int, SimpleBeamParticle>>("particle_map");
    auto & particle_map = *particle_map_ptr;
    auto writer = ROOT::RNTupleWriter::Recreate(std::move(model), "tree", output_file);

    // // Loop over the entries in before target
    // for (int ibt = 0; ibt < first_tree->GetEntries(); ++ibt) {
    //     first_tree->GetEntry(ibt);
    //     int this_event = before_target.EventID;

    //     //We're in a new event in the overall simulation -- go through the current 
    //     if (this_event != overall_event) {
    //         if (!first_ibt) {
    //             if (verbose) {

    //                 std::cout << "!!!!!!!!!!!!!!!!!!!!New event" << std::endl;
                    
    //                 std::cout << "Parts:" << std::endl;
    //                 for (const auto & [id, part] : particle_map) {
    //                     // std::cout << "\t" << id << " " << part.TrackID << " " << part.PDGid << std::endl;
    //                     std::cout << part << std::endl;
    //                 }
    //             }

    //             for (auto & name : next_detector_list) {
    //                 if (verbose)
    //                     std::cout << "Processing " << name << "------------------------------" << std::endl;
    //                 ProcessDetector(next_trees[name], particle_map, next_holders[name], overall_event, name);
    //             }

    //             if (verbose) {
    //                 std::cout << "Parts:" << std::endl;
    //                 for (const auto & [id, part] : particle_map) {
    //                     // std::cout << "\t" << id << " " << part.TrackID << " " << part.PDGid << std::endl;
    //                     std::cout << part << std::endl;
    //                 }
    //             }
    //         }
    //         first_ibt = false;

    //         particle_map.clear();
    //         bt_count++;
    //         if (bt_count >= max_events) {
    //             std::cout << "Hit max events" << std::endl;
    //             break;
    //         }
    //     }
    //     overall_event = this_event;

    //     //Check if track id in particle_map keys
    //     if (particle_map.find(before_target.TrackID) != particle_map.end()) {
    //         throw std::runtime_error("Duplicate track ID in overall event");
    //     }

    //     SimpleBeamParticle this_particle(&before_target, first_detector);       
    //     particle_map.insert({before_target.TrackID, this_particle});
    // }

    // Loop over the entries in before target
    
    std::vector<SimpleBeamParticle> output_vector;
    std::vector<int> output_TrackID, output_EventID, output_PDGid, output_ParentID;
    std::vector<std::vector<std::string>> output_detectors;
    std::vector<std::vector<float>> output_xs, output_ys, output_zs, output_ts,
                                         output_Pxs, output_Pys, output_Pzs;
    // out_tree.Branch("TrackIDs", &output_TrackID);
    // out_tree.Branch("EventIDs", &output_EventID);
    // out_tree.Branch("PDGids", &output_PDGid);
    // out_tree.Branch("ParentIDs", &output_ParentID);
    // out_tree.Branch("detectors", &output_detectors);
    // out_tree.Branch("xs", &output_xs);
    // out_tree.Branch("ys", &output_ys);
    // out_tree.Branch("zs", &output_zs);
    // out_tree.Branch("Pxs", &output_Pxs);
    // out_tree.Branch("Pys", &output_Pys);
    // out_tree.Branch("Pzs", &output_Pzs);
    // out_tree.Branch("ts", &output_ts);
    // out_tree.Branch("particles", &output_vector);
    while (bt_count < (max_events-1)) {
                if (verbose) {

                    std::cout << "New event " << bt_count << " " << overall_event << "!!!!!!!!!!!!" << std::endl;
                    
                    // std::cout << "Parts:" << std::endl;
                    // for (const auto & [id, part] : particle_map) {
                    //     // std::cout << "\t" << id << " " << part.TrackID << " " << part.PDGid << std::endl;
                    //     std::cout << part << std::endl;
                    // }
                }

                bool all_done = true;
                for (auto & name : next_detector_list) {
                    if (verbose)
                        std::cout << "Processing " << name << "------------------------------" << std::endl;
                    all_done &= ProcessDetector(next_trees[name], particle_map, next_holders[name], overall_event, name);
                }

                if (verbose) {
                    std::cout << "Parts:" << std::endl;
                    for (const auto & [id, part] : particle_map) {
                        // std::cout << "\t" << id << " " << part.TrackID << " " << part.PDGid << std::endl;
                        std::cout << part << std::endl;
                    }
                }


            //Fill output

            if (particle_map.size() > 0) {
                ++bt_count;
                std::cout << bt_count << " " << particle_map.size() << std::endl;
            }
            else {
                std::cout << overall_event << " Empty event. Moving on and not counting for limit%%%%%%%%%%%%%%%%%%%%%%%%%%%%%" << std::endl;  
            }

            output_vector.clear();
            for (auto & [id, part] : particle_map) {
                output_vector.push_back(part);
                if (verbose) std::cout << "Writing part " << part << std::endl;
            }
            if (!skip_empty || !particle_map.empty())
                writer->Fill();
            particle_map.clear();
            ++overall_event;
            if (all_done) {
                std::cout << "Hit limit on all trees" << std::endl;
                break;
            }
    }
    
    // Destroying the writer flushes the remaining clusters, writes the
    // RNTuple anchor, and closes the output file.
    writer.reset();
    f->Close();

    return 0;
}
