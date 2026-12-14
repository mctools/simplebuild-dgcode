#ifndef G4StepLimitHelper_h
#define G4StepLimitHelper_h 1
#include "globals.hh"
#include <vector>

//Maximum step lengths for given particles, in given logical volumes or in the
//whole world (see the "Step limits" section of the gravity docs). Add the
//limits, then call install() once, before the initialisation.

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
  void ensureStepLimiter(G4int pgdCode);

  std::vector<G4int> m_pgdCode;
  std::vector<G4String> m_volName;
  std::vector<G4double> m_uStepMax;

  std::vector<G4int> m_world_pgdCode;
  std::vector<G4double> m_world_uStepMax;

  bool m_installed = false;//install() was called
  bool m_registered = false;//step limiters registered with the physics list
};


#endif
