"""Maximum step lengths for given particles, in given logical volumes or in the
whole world (see G4StepLimitHelper/G4StepLimitHelper.hh). Usage:

  import G4StepLimitHelper.helper as slh
  helper = slh.G4StepLimitHelper()
  helper.addWorldLimit( 2112, 10.0 )#neutrons, 10mm everywhere
  helper.addLimit( 2112, "Detector", 1.0 )#neutrons, 1mm in logical volume Detector
  helper.install()#once, before the initialisation (e.g. before launcher.go())
"""

__all__ = ['G4StepLimitHelper']

from G4StepLimitHelper import _helper

def _replaced( name ):
    return AttributeError( f'G4StepLimitHelper.{name}() no longer exists: add the limits with'
                           ' addLimit()/addWorldLimit(), then call install() once, before launcher.go()' )

class G4StepLimitHelper:
    """Maximum step lengths for given particles (by PDG code), in given logical
    volumes or in the whole world (lengths in mm). Add the limits, then call
    install() once, before the initialisation."""

    def __init__( self ):
        self.__impl = _helper.G4StepLimitHelper()

    def addLimit( self, pdgCode, volName, uStepMax ):
        """Maximum step length uStepMax (mm) for particles with the PDG code in
        the logical volume volName (not in its daughter volumes)."""
        self.__impl.addLimit( pdgCode, volName, uStepMax )

    def addWorldLimit( self, pdgCode, uStepMax ):
        """Maximum step length uStepMax (mm) for particles with the PDG code in
        the whole world (volume limits for the same particle take precedence)."""
        self.__impl.addWorldLimit( pdgCode, uStepMax )

    def install( self ):
        """Add the step limiters to the physics list and set the limits after the
        initialisation (via hooks of the launcher). Call it once, after adding
        the limits and before the initialisation."""
        self.__impl.install()

    #Removed: any access raises an error pointing to install()
    @property
    def setLimit( self ):
        raise _replaced( 'setLimit' )

    @property
    def setWorldLimit( self ):
        raise _replaced( 'setWorldLimit' )
