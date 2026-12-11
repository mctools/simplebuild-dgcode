#include "G4StepLimitHelper/G4StepLimitHelper.hh"
#include "G4LogicalVolume.hh"
#include "G4UserLimits.hh"
#include "G4ParticleDefinition.hh"
#include "G4ParticleTable.hh"
#include "G4StepLimiter.hh"
#include "G4LogicalVolumeStore.hh"
#include "G4LogicalVolume.hh"
#include "G4RegionStore.hh"

#include "G4Region.hh"
#include "G4ProcessVector.hh"
#include "G4ProcessManager.hh"
#include "G4VPhysicsConstructor.hh"
#include "G4VModularPhysicsList.hh"
#include "G4RunManagerKernel.hh"
#include "G4StateManager.hh"
#include "G4Launcher/Launcher.hh"
#include <functional>
#include <memory>
#include <set>

namespace {
  bool hasStepLimiter(G4ProcessManager* pmanager)
  {
    const G4ProcessVector* pl = pmanager->GetProcessList();
    for (std::size_t i=0;i<pl->size();++i) {
      if (pmanager->GetProcessActivation(i) && dynamic_cast<G4StepLimiter*>((*pl)[i]))
        return true;
    }
    return false;
  }

  //Physics constructor adding a G4StepLimiter process to the given particles
  //when the physics list constructs the processes:
  class StepLimiterPhysics : public G4VPhysicsConstructor {
  public:
    StepLimiterPhysics(const std::set<G4int>& pgdCodes)
      : G4VPhysicsConstructor("G4StepLimitHelper"), m_pgdCodes(pgdCodes) {}
    void ConstructParticle() override {}
    void ConstructProcess() override
    {
      G4StepLimiter *limiter = new G4StepLimiter();
      for (G4int pgdCode : m_pgdCodes) {
        const G4ParticleDefinition * particle = G4ParticleTable::GetParticleTable()->FindParticle(pgdCode);
        if (!particle)
          G4Exception("G4StepLimitHelper::install","",FatalException,"invalid pdg code");
        else if (!particle->GetProcessManager())
          G4Exception("G4StepLimitHelper::install","",FatalException,"undefined particle manager");
        else if (!hasStepLimiter(particle->GetProcessManager()))//e.g. from G4StepLimiterPhysics, or another helper
          particle->GetProcessManager()->AddDiscreteProcess(limiter);
      }
    }
  private:
    std::set<G4int> m_pgdCodes;
  };

  class Hook : public G4Interfaces::HookFct {
  public:
    Hook(std::function<void()> f) : m_f(std::move(f)) {}
    void operator()() override { m_f(); }
  private:
    std::function<void()> m_f;
  };
}

G4StepLimitHelper::G4StepLimitHelper()  {
}

G4StepLimitHelper::~G4StepLimitHelper()  {
}

void G4StepLimitHelper::setWorldLimit()  {

  G4Region* deafultRegion = G4RegionStore::GetInstance()->GetRegion("DefaultRegionForTheWorld");
  if(!deafultRegion)
    G4Exception("G4StepLimitHelper::setWorldLimit:","",FatalException,"the world volume is not in its default name DefaultRegionForTheWorld.");

  printf( "G4StepLimitHelper::setWorldLimit Setting step limits for the world. If the volume limits conflict with the world limits, the volume limits win. \n") ;
  for(unsigned idx=0;idx<m_world_pgdCode.size();idx++)  {
    G4int pgdCode=m_world_pgdCode.at(idx);
    G4double uStepMax = m_world_uStepMax.at(idx);
    set(deafultRegion,pgdCode,uStepMax);
  }
}

void G4StepLimitHelper::addWorldLimit(G4int pgdCode, G4double uStepMax )  {
  if (m_installed)
    G4Exception("G4StepLimitHelper::addWorldLimit","",FatalException,"limits can not be added after install()");
  m_world_pgdCode.push_back(pgdCode);
  m_world_uStepMax.push_back(uStepMax);
}

void G4StepLimitHelper::install()  {
  if (m_installed)
    G4Exception("G4StepLimitHelper::install","",FatalException,"install() was already called");
  G4Launcher::Launcher * launcher = G4Launcher::Launcher::getTheLauncher();
  if (!launcher)
    G4Exception("G4StepLimitHelper::install","",FatalException,"no G4Launcher was created");
  if (launcher->rmIsInit() || G4StateManager::GetStateManager()->GetCurrentState() != G4State_PreInit)
    G4Exception("G4StepLimitHelper::install","",FatalException,"must be called before the initialisation");
  //The hooks use a copy of the helper, so later changes of this object (or its
  //deletion) do not matter:
  auto helper = std::make_shared<G4StepLimitHelper>(*this);
  launcher->addPreInitHook(std::make_shared<Hook>([helper]() { helper->registerStepLimiters(); }));
  launcher->addPostInitHook(std::make_shared<Hook>([helper]() { helper->setLimits(); }));
  m_installed = true;
}

void G4StepLimitHelper::registerStepLimiters()  {
  std::set<G4int> pgdCodes(m_pgdCode.begin(),m_pgdCode.end());
  pgdCodes.insert(m_world_pgdCode.begin(),m_world_pgdCode.end());
  if (pgdCodes.empty())
    return;
  G4RunManagerKernel * kernel = G4RunManagerKernel::GetRunManagerKernel();
  G4VModularPhysicsList * physicsList = kernel ? dynamic_cast<G4VModularPhysicsList*>(kernel->GetPhysicsList()) : nullptr;
  if (!physicsList) {
    printf( "G4StepLimitHelper: The physics list is not modular, so the G4StepLimiter processes will be added after the initialisation.\n" );
    return;
  }
  printf( "G4StepLimitHelper: Adding G4StepLimiter processes to the physics list.\n" );
  physicsList->RegisterPhysics(new StepLimiterPhysics(pgdCodes));
  m_registered = true;
}

void G4StepLimitHelper::setLimits()  {
  if (!m_pgdCode.empty())
    setLimit();
  if (!m_world_pgdCode.empty())
    setWorldLimit();
}


template <typename volume>
void G4StepLimitHelper::set(volume *v, G4int pgdCode, G4double uStepMax)
{
  const G4ParticleDefinition * particle=  G4ParticleTable::GetParticleTable()->FindParticle(pgdCode);
  printf( "G4StepLimitHelper::set Setting limit for particle PDG code %i", pgdCode );
  if(particle) {
    printf(", particle name \"%s\", step limit %.02emm, volume name \"%s\"\n", particle->GetParticleName().c_str(), uStepMax,  v->GetName().c_str());
    G4ProcessManager* pmanager = particle->GetProcessManager();
    if (pmanager)  {

      G4UserLimits *limt=new G4UserLimits(uStepMax);
      v->SetUserLimits(limt);
      if(!hasStepLimiter(pmanager))   {
        if (m_registered)
          G4Exception("G4StepLimitHelper::set","",FatalException,"the physics list did not construct the"
                      " G4StepLimiter processes added to it");
        //Not a modular physics list, so the process must be added after the
        //initialisation. Geant4 crashes when adding a process after another
        //process of the particle was deactivated (G4ProcessManager::CreateGPILvectors
        //does not skip the null entries of deactivated processes):
        const G4ProcessVector* pl = pmanager->GetProcessList();
        for (std::size_t i=0;i<pl->size();++i) {
          if (!pmanager->GetProcessActivation(i)) {
            G4String msg = "can not add a G4StepLimiter process for particle \"" + particle->GetParticleName()
              + "\" after the initialisation, since the process \"" + (*pl)[i]->GetProcessName() + "\" has"
              " been deactivated (e.g. by G4NCrystal). Use a modular physics list, so that the G4StepLimiter"
              " processes can be constructed along with the other processes.";
            G4Exception("G4StepLimitHelper::set","",FatalException,msg);
          }
        }
        G4StepLimiter *limiter = new G4StepLimiter();
        pmanager->AddDiscreteProcess(limiter);
      }
    }
    else
      G4Exception("setLimit by user:","",FatalException,"undefined particle manager");

  }
  else
    G4Exception("setLimit by user:","",FatalException,"invalid pdg code");
}


void G4StepLimitHelper::setLimit()  {

  for(unsigned idx=0;idx<m_pgdCode.size();idx++)  {

    G4String volName_str = m_volName.at(idx);
    G4int pgdCode=m_pgdCode.at(idx);
    G4double uStepMax = m_uStepMax.at(idx);

    G4LogicalVolumeStore* volStore = G4LogicalVolumeStore::GetInstance();
    G4LogicalVolume *vol = volStore->GetVolume(volName_str);
    if(!vol)
      G4Exception("setLimit by user:","",FatalException,"invalid logical volume name");

    set(vol,pgdCode,uStepMax);
  }
}


void G4StepLimitHelper::addLimit(G4int pgdCode,
    const char* volName,
    G4double uStepMax )
{
  if (m_installed)
    G4Exception("G4StepLimitHelper::addLimit","",FatalException,"limits can not be added after install()");
  m_pgdCode.push_back(pgdCode);
  m_volName.push_back(G4String(volName));
  m_uStepMax.push_back(uStepMax);
}




