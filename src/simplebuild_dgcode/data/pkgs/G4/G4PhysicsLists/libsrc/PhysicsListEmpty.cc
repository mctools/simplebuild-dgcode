#include "G4PhysicsLists/PhysicsListEmpty.hh"
#include "G4BaryonConstructor.hh"
#include "G4MesonConstructor.hh"
#include "G4LeptonConstructor.hh"
#include "G4IonConstructor.hh"
#include "G4Gamma.hh"
#include "G4Geantino.hh"
#include "G4ChargedGeantino.hh"
#include "G4ShortLivedConstructor.hh"

PhysicsListEmpty :: PhysicsListEmpty()
 : G4VModularPhysicsList()
{
}

PhysicsListEmpty::~PhysicsListEmpty()
{
}

void PhysicsListEmpty::ConstructParticle()
{
  G4BaryonConstructor::ConstructParticle();
  G4MesonConstructor::ConstructParticle();
  G4LeptonConstructor::ConstructParticle();
  G4IonConstructor::ConstructParticle();
  G4ShortLivedConstructor::ConstructParticle();
  G4Gamma::GammaDefinition();
  G4ChargedGeantino::ChargedGeantinoDefinition();
  G4Geantino::GeantinoDefinition();
  //Particles of physics registered with RegisterPhysics(..):
  G4VModularPhysicsList::ConstructParticle();
}

void PhysicsListEmpty::ConstructProcess()
{
  //Only transportation, and the processes of physics registered with
  //RegisterPhysics(..) (e.g. step limiters):
  G4VModularPhysicsList::ConstructProcess();
}



extern "C" {
  G4VUserPhysicsList * sbldplugindef_g4physlist_Empty()
  {
    return new PhysicsListEmpty;
  }
}
