#ifndef G4StepLimitHelper_h
#define G4StepLimitHelper_h 1
#include "globals.hh"
#include <vector>

//Helper for setting maximum step lengths (G4UserLimits enforced by G4StepLimiter
//processes) for given particles, in given logical volumes or in the whole
//world. Add the limits, then call install() once, before the initialisation
//(e.g. in the sim-script before launcher.go()). This adds the G4StepLimiter
//processes to the physics list, so that they are constructed along with the
//other processes, and sets the limits after the initialisation (via hooks of
//the G4Launcher). Limits can not be added after install().

class G4StepLimitHelper
{
public:
  G4StepLimitHelper();
  ~G4StepLimitHelper();
  void addLimit(G4int pgdCode,
      const char* volName,
      G4double uStepMax );
  void addWorldLimit(G4int pgdCode,
      G4double uStepMax );
  void install();

protected:
  void registerStepLimiters();//pre-init
  void setLimits();//post-init
  void setLimit();
  void setWorldLimit();
  template <typename volume>
  void set(volume *v, G4int pgdCode, G4double uStepMax);


  std::vector<G4int> m_pgdCode;
  std::vector<G4String> m_volName;
  std::vector<G4double> m_uStepMax;

  std::vector<G4int> m_world_pgdCode;
  std::vector<G4double> m_world_uStepMax;

  bool m_installed = false;//install() was called
  bool m_registered = false;//step limiters registered with the physics list
};


#endif
