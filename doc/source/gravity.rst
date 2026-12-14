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
the y-axis points upwards. The field affects all particles with mass, including
neutrons. The default step limit (``steplim``, 10mm) applies only to neutrons;
``steplim=0`` disables it.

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
volume boundaries. It is set with the G4StepLimitHelper module, which can also be
used on its own (see :ref:`below <sbsteplimits>`).

Here is a example of the effect of gravity, showing the movement of a
:math:`10^{-6}` eV ultra-cold neutron in vacuum. The neutron is ultimately
captured by the floor.

.. image:: images/image2016-8-12_gravity.png

.. _sbsteplimits:

Step limits
-----------

The maximum step length of given particles can be limited, either in the whole
world or in given logical volumes, using the :sbpkg:`G4StepLimitHelper` module
in the sim-script (lengths in mm, particles given by their PDG code):

.. code-block:: python

  import G4StepLimitHelper.helper as slh
  helper = slh.G4StepLimitHelper()
  helper.addWorldLimit(2112, 10.0)#neutrons, 10mm everywhere
  helper.addLimit(2112, "Detector", 1.0)#neutrons, 1mm in logical volume Detector
  helper.addLimit(2212, "Detector", 0.5)#protons, 0.5mm in logical volume Detector
  helper.install()

Call ``install()`` once, after creating the launcher and adding the limits, and
before the initialisation (e.g. before ``launcher.go()``). It adds
``G4StepLimiter`` processes for the given particles to the physics list
(``PL_Empty`` included) and sets the limits after the initialisation.

Each limit only applies to the given particle. A limit in a logical volume
applies in that volume (not in its daughter volumes) and takes precedence over a
world limit for the same particle; with several limits for the same particle in
the same volume (or the world), the smallest one applies. World limits apply in
all regions, except in volumes with their own ``G4UserLimits`` set by the
geometry, which are kept for the particles without a limit in that volume.
