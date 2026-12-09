#ifdef __CLING__
#pragma link off all globals;
#pragma link off all classes;
#pragma link off all functions;

// Persistent data class. DetectorHolder is a transient reading helper and is
// intentionally not given a dictionary.
#pragma link C++ class SimpleBeamParticle+;
#pragma link C++ class std::vector<SimpleBeamParticle>+;
#pragma link C++ class std::pair<int,SimpleBeamParticle>+;
#pragma link C++ class std::map<int,SimpleBeamParticle>+;
#endif
