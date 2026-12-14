#include "sbldpy/sbldpy.hh"
#include "G4Region.hh"
#include "G4LogicalVolumeStore.hh"
#include "G4UserLimits.hh"
#include <stdexcept>
#include <string>

//For tests: put a logical volume (and its daughters) into a new region, or give
//it G4UserLimits with a maximum step length (in mm), as a geometry could.

SBLDPY_MODULE( testregions )
{
  m.def( "createRegion", []( const std::string& volName )
  {
    G4LogicalVolume * vol = G4LogicalVolumeStore::GetInstance()->GetVolume( volName, false );
    if ( !vol )
      throw std::runtime_error( "no logical volume named " + volName );
    auto region = new G4Region( volName + "Region" );
    region->AddRootLogicalVolume( vol );
  }, { "volName" } );
  m.def( "setUserLimits", []( const std::string& volName, double maxStep )
  {
    G4LogicalVolume * vol = G4LogicalVolumeStore::GetInstance()->GetVolume( volName, false );
    if ( !vol )
      throw std::runtime_error( "no logical volume named " + volName );
    vol->SetUserLimits( new G4UserLimits( maxStep ) );
  }, { "volName", "maxStep" } );
}
