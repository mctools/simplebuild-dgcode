#include "G4StepLimitHelper/G4StepLimitHelper.hh"
#include "G4LogicalVolume.hh"
#include "G4LogicalVolumeStore.hh"
#include "G4UserLimits.hh"
#include "G4ParticleDefinition.hh"
#include "G4ParticleTable.hh"
#include "G4StepLimiter.hh"
#include "G4RegionStore.hh"
#include "G4Region.hh"
#include "G4Track.hh"
#include "G4ProcessVector.hh"
#include "G4ProcessManager.hh"
#include "G4VPhysicsConstructor.hh"
#include "G4VModularPhysicsList.hh"
#include "G4RunManagerKernel.hh"
#include "G4StateManager.hh"
#include "G4Launcher/Launcher.hh"
#include <algorithm>
#include <cfloat>
#include <functional>
#include <map>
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

  //The G4UserLimits of a logical volume or a region, with maximum step lengths
  //for given particles. For other particles, and for the other quantities of
  //G4UserLimits, it uses the G4UserLimits which were there before (e.g. set by
  //the geometry). For a logical volume without such limits, it uses those of
  //the region of the volume (as Geant4 does for volumes without G4UserLimits),
  //so world limits still apply in volumes with limits for other particles.
  class ParticleStepLimits : public G4UserLimits {
  public:
    ParticleStepLimits(G4UserLimits* previous, G4LogicalVolume* volume)
      : G4UserLimits("G4StepLimitHelper"), m_previous(previous), m_volume(volume) {}
    void setMaxStep(G4int pgdCode, G4double uStepMax)
    {
      //With several limits for the same particle, the smallest one applies:
      auto it = m_maxStep.find(pgdCode);
      m_maxStep[pgdCode] = ( it == m_maxStep.end() ? uStepMax : std::min(it->second,uStepMax) );
    }
    G4double GetMaxAllowedStep(const G4Track& trk) override
    {
      auto it = m_maxStep.find(trk.GetDefinition()->GetPDGEncoding());
      if (it != m_maxStep.end())
        return it->second;
      G4UserLimits * fallback = this->fallback();
      return fallback ? fallback->GetMaxAllowedStep(trk) : DBL_MAX;
    }
    G4double GetUserMaxTrackLength(const G4Track& trk) override
    {
      G4UserLimits * fallback = this->fallback();
      return fallback ? fallback->GetUserMaxTrackLength(trk) : G4UserLimits::GetUserMaxTrackLength(trk);
    }
    G4double GetUserMaxTime(const G4Track& trk) override
    {
      G4UserLimits * fallback = this->fallback();
      return fallback ? fallback->GetUserMaxTime(trk) : G4UserLimits::GetUserMaxTime(trk);
    }
    G4double GetUserMinEkine(const G4Track& trk) override
    {
      G4UserLimits * fallback = this->fallback();
      return fallback ? fallback->GetUserMinEkine(trk) : G4UserLimits::GetUserMinEkine(trk);
    }
    G4double GetUserMinRange(const G4Track& trk) override
    {
      G4UserLimits * fallback = this->fallback();
      return fallback ? fallback->GetUserMinRange(trk) : G4UserLimits::GetUserMinRange(trk);
    }
  private:
    G4UserLimits * fallback() const
    {
      if (m_previous || !m_volume || !m_volume->GetRegion())
        return m_previous;
      return m_volume->GetRegion()->GetUserLimits();
    }
    std::map<G4int,G4double> m_maxStep;
    G4UserLimits * m_previous;
    G4LogicalVolume * m_volume;//null for the limits of a region
  };

  //The ParticleStepLimits of a region or logical volume, created if needed
  //(G4UserLimits are not owned by regions and volumes, and are never deleted):
  ParticleStepLimits * particleStepLimits(G4Region* region)
  {
    G4UserLimits * current = region->GetUserLimits();
    if (auto psl = dynamic_cast<ParticleStepLimits*>(current))
      return psl;
    auto psl = new ParticleStepLimits(current,nullptr);
    region->SetUserLimits(psl);
    return psl;
  }

  ParticleStepLimits * particleStepLimits(G4LogicalVolume* volume)
  {
    //G4LogicalVolume::GetUserLimits() returns those of the region when the
    //volume has none of its own:
    G4UserLimits * current = volume->GetUserLimits();
    if (volume->GetRegion() && current == volume->GetRegion()->GetUserLimits())
      current = nullptr;
    if (auto psl = dynamic_cast<ParticleStepLimits*>(current))
      return psl;
    auto psl = new ParticleStepLimits(current,volume);
    volume->SetUserLimits(psl);
    return psl;
  }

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

void G4StepLimitHelper::addWorldLimit(G4int pgdCode, G4double uStepMax )  {
  if (m_installed)
    G4Exception("G4StepLimitHelper::addWorldLimit","",FatalException,"limits can not be added after install()");
  m_world_pgdCode.push_back(pgdCode);
  m_world_uStepMax.push_back(uStepMax);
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
    return;
  }
  physicsList->RegisterPhysics(new StepLimiterPhysics(pgdCodes));
  m_registered = true;
}

void G4StepLimitHelper::setLimits()  {
  //World limits are set in all regions (not only in the default region of the
  //world), since volumes in other regions use the limits of those:
  for (std::size_t idx=0;idx<m_world_pgdCode.size();++idx) {
    printf( "G4StepLimitHelper: Step limit %g mm for particles with PDG code %i in the world\n",
            m_world_uStepMax.at(idx), m_world_pgdCode.at(idx) );
    ensureStepLimiter(m_world_pgdCode.at(idx));
    for (G4Region* region : *G4RegionStore::GetInstance())
      particleStepLimits(region)->setMaxStep(m_world_pgdCode.at(idx),m_world_uStepMax.at(idx));
  }
  for (std::size_t idx=0;idx<m_pgdCode.size();++idx) {
    G4LogicalVolume *vol = G4LogicalVolumeStore::GetInstance()->GetVolume(m_volName.at(idx),false);
    if (!vol)
      G4Exception("G4StepLimitHelper::setLimits","",FatalException,
                  ("no logical volume named \"" + m_volName.at(idx) + "\"").c_str());
    printf( "G4StepLimitHelper: Step limit %g mm for particles with PDG code %i in logical volume \"%s\"\n",
            m_uStepMax.at(idx), m_pgdCode.at(idx), m_volName.at(idx).c_str() );
    ensureStepLimiter(m_pgdCode.at(idx));
    particleStepLimits(vol)->setMaxStep(m_pgdCode.at(idx),m_uStepMax.at(idx));
  }
}

void G4StepLimitHelper::ensureStepLimiter(G4int pgdCode)
{
  const G4ParticleDefinition * particle = G4ParticleTable::GetParticleTable()->FindParticle(pgdCode);
  if (!particle)
    G4Exception("G4StepLimitHelper::setLimits","",FatalException,"invalid pdg code");
  G4ProcessManager* pmanager = particle->GetProcessManager();
  if (!pmanager)
    G4Exception("G4StepLimitHelper::setLimits","",FatalException,"undefined particle manager");
  if (hasStepLimiter(pmanager))
    return;
  if (m_registered)
    G4Exception("G4StepLimitHelper::setLimits","",FatalException,"the physics list did not construct the"
                " G4StepLimiter processes added to it");
  //Not a modular physics list, so the process must be added after the
  //initialisation. Geant4 crashes when adding a process after another process
  //of the particle was deactivated (G4ProcessManager::CreateGPILvectors does
  //not skip the null entries of deactivated processes):
  const G4ProcessVector* pl = pmanager->GetProcessList();
  for (std::size_t i=0;i<pl->size();++i) {
    if (!pmanager->GetProcessActivation(i)) {
      G4String msg = "can not add a G4StepLimiter process for particle \"" + particle->GetParticleName()
        + "\" after the initialisation, since the process \"" + (*pl)[i]->GetProcessName() + "\" has"
        " been deactivated (e.g. by G4NCrystal). Use a modular physics list, so that the G4StepLimiter"
        " processes can be constructed along with the other processes.";
      G4Exception("G4StepLimitHelper::setLimits","",FatalException,msg);
    }
  }
  pmanager->AddDiscreteProcess(new G4StepLimiter());
}
