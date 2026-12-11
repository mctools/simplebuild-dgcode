Gravity
================

A global gravity field for neutrons can be enabled using the G4GravityHelper
module in dgcode by adding two lines in your main Python script (the
"sim-script"):

.. code-block:: python

  #launcher is the G4Launcher object used in the sim-script
  import G4GravityHelper.NeutronGravity as ng
  ng.enableNeutronGravity(launcher)

This enables a standard strength (:math:`9.80665m/s^2`) gravity field, pointing
along the direction :math:`(x,y,z) = (0,-1,0)`. This follows the convention that
the y-axis points upwards. The field affects all particles with mass, neutral
ones like neutrons included (Geant4 only applies fields to neutral particles when
gravity is enabled in the transportation, which the helper does). The step limit
added by default (``steplim``, 10mm) is only applied to neutrons, and can be
disabled with ``steplim=0``.

To change the direction of the gravity field, specify the direction (should form
a unit vector!) in the call. For instance, if in your geometry the x-axis should
point upwards, do:

.. code-block:: python

  import G4GravityHelper.NeutronGravity as ng
  ng.enableNeutronGravity(launcher,-1,0,0)

The field strength can be changed with the ``g``-parameter (note that the provided
parameter will be assumed to be in units of :math:`m/s^2`):

.. code-block:: python

  import G4GravityHelper.NeutronGravity as ng
  ng.enableNeutronGravity(launcher,g=9.82)

Or change both direction and strength:

.. code-block:: python

  import G4GravityHelper.NeutronGravity as ng
  ng.enableNeutronGravity(launcher,-1,0,0,g=9.82)

The step limit improves the accuracy of the curved neutron trajectories near
volume boundaries. It is set with the G4StepLimitHelper module, which can also
be used on its own, to limit the step lengths of any particles in the whole
world or in given logical volumes (lengths in mm). Call ``install()`` once,
after adding the limits and before the initialisation:

.. code-block:: python

  import G4StepLimitHelper.helper as slh
  helper = slh.G4StepLimitHelper()
  helper.addWorldLimit(2112, 10.0)#neutrons, 10mm everywhere
  helper.addLimit(2112, "Detector", 1.0)#neutrons, 1mm in logical volume Detector
  helper.install()

The ``G4StepLimiter`` processes are then constructed by the physics list along
with the other processes (which works with any modular physics list, including
those with NCrystal materials), and the limits are set after the initialisation.
Note that a limit applies to the whole volume (or world), so limits for
different particles in the same volume overwrite each other.

Here is a example of the effect of gravity, showing the movement of a
:math:`10^{-6}` eV ultra-cold neutron in vacuum. The neutron is ultimately
captured by the floor.

.. image:: images/image2016-8-12_gravity.png
