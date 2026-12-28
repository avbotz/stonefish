==========
Changelog
==========

The changelog of the library code is presented below. **Breaking changes** were marked with *italics*.

1.6
===

.. warning::
    
    In this version the code was **deeply refactored** to improve code style and introduce modern C++ techniques: manual memory management was limitted to the minimum to avoid memory leaks, standard library algorithms were used across the code, all class members were renamed with a final underscore, etc. These changes severly affected the API, e.g., the way to instantiate simulation objects.
  
- Implemented plugin interface for actuators, sensors, and communication devices
- Implemented soft body cables
- Implemented a LiDAR sensor
- Significantly improved the speed of loading OBJ files
- Replaced OpenMP parallelization with a proper implementation of a thread pool
- Added support for glueing dynamic bodies to robot links
- Added glue which is released by a joint of a robot, pushes with a spring or is a grip of jaws
- *Fixed the pose of a robot whose base link has a mesh with an origin of its own (the mesh was placed there instead of the link)*
- *Contacts of the second body of a glue act on the first one, so that a light body held by a heavy one no longer gives way or destabilizes the solver*
- Added an option to define the output data format for all sonar types
- Disabled selection of static planes in the 3D view
- Fixed memory leaks mainly caused by contact processing
- Fixed segmentation fault on exit caused by particle systems
- *Renamed XML sensor types:* ``gyro`` → ``gyroscope``, ``forcetorque`` → ``force_torque``, ``depthcamera`` → ``depth_camera``, ``thermalcamera`` → ``thermal_camera``, ``opticalflow`` → ``optical_flow``, ``eventbasedcamera``/``ebc`` → ``event_based_camera``, ``multibeam2d`` → ``lidar``
- *Changed XML USBL types:* ``usbl`` now selects the realistic model (previously ``usbl2``), the simple model is ``simple_usbl``
- *Moved force/thrust limits of the push and simple thruster actuators to a* ``limits`` *element, defined as absolute values for each direction*
- *Renamed XML attributes:* ``minimum_layer_size`` → ``minimum_layer_thickness`` (DVL), ``thrust_coeff_backward`` → ``thrust_coeff_reverse`` (propeller)
- *Per-axis sensor attributes have to be defined as three values in XML*
- Added reduction of thruster force close to the water surface (partial immersion and ventilation of the propeller)
- Added optional reaction torque (``torque_ratio``) to the quadratic, deadband and linear interpolation thrust models, including parser support
- Added optional motor torque limit (``max_torque``) to the mechanical PI rotor dynamics model, including parser support
- Added optional dependence of the linear interpolation thrust model on the supply voltage of the thruster (``voltage``, ``supply_voltage``, ``Thruster::SetSupplyVoltage()``), including parser support
- *Fixed thrust of left-hand propellers for the quadratic, deadband and linear interpolation thrust models (forward and reverse characteristics were swapped)*
- *Fixed numerical instability of the first order, Yoerger, Bessa and mechanical PI rotor dynamics models for large time steps*
- Fixed limiting of the propeller angular velocity for the rotor dynamics models with torque or voltage input
- Fixed handling of unsorted and repeated data points in the linear interpolation thrust model
- Fixed crashes of the rudder and the fluid dynamics thrust model parser when the ocean is not enabled, and uninitialized setpoints of the simple thruster
- *Fixed joints between rigid bodies behaving like undamped springs (joint velocity correction of the solver was disabled); the global damping of bodies is now a separate setting (``SimulationManager::SetBodyDamping()``)*
- Fixed spinning friction torque at contacts, which was computed from the sum instead of the difference of the body spins
- Fixed contact slip velocity computed for rotated bodies (friction model)
- Fixed real-time simulation freezing when the system clock went backwards or the realtime factor was changed
- Limited the amount of simulation time advanced in one real-time update, to avoid a spiral of death when physics cannot keep up
- Fixed crash on exit caused by detached threads of the physics thread pool, and by OpenGL resources released after the graphics context was destroyed
- Fixed crash on exit caused by the shader of the text printer released after the graphics context was destroyed
- Fixed friction coefficients used for undefined material pairs
- Fixed inertia of meshes with wall thickness (shells) and made the computation of principal axes of inertia robust
- Reimplemented hydrodynamic drag of cables (Morison equation) and fixed excess buoyancy of cable end nodes
- *Fixed form drag growing with the cube of velocity instead of the square*
- *Reimplemented skin friction as turbulent friction with the coefficient estimated from the Reynolds number (ITTC-1957), unless defined by the user*
- *Fixed weighting of directional drag coefficients (drag was overestimated for oblique flow)*
- *Reimplemented the added mass: exact potential flow solution for ellipsoids with the same second moments of volume as the body (previously an enclosing ellipsoid and incorrect formulas were used, overestimating the added mass many times), and anisotropic added mass including the Munk moment*
- Added an option to override the added mass and the added inertia of bodies (``added_mass``, ``added_inertia``), including compound bodies, with parser support
- Added hydrodynamic damping defined by lumped coefficients of a manoeuvring model (``linear_damping``, ``quadratic_damping``), replacing the drag computed from the geometry, including compound bodies, with parser support
- Added an option to override the displaced volume and the center of buoyancy of bodies (``displaced_volume``, ``center_of_buoyancy``), and the mass, moments of inertia and CG of compound bodies, with parser support
- Fixed buoyancy of compound body parts crossing the surface (stale values of other parts) and of shell bodies at the surface
- Fixed added mass and added inertia of bodies with a user-defined CG frame rotated with respect to the principal axes (they were kept in the old frame)
- Fixed velocities of links of branched robots (Featherstone), used to compute their hydrodynamic forces
- *The segmentation camera labels pixels per named object (entity, sensor, actuator or communication device) instead of per internal mesh; the names of the pixel values are available from* ``SimulationManager::GetSegmentationLabels()``
- Added computation of the bounding boxes of objects from the image of the segmentation camera (``SegmentationCamera::ComputeBoundingBoxes()``)
- Added pairing of a segmentation camera with another camera (``paired_camera``), which makes it render in the same frames as that camera and from its viewpoint, so that it labels that camera's images exactly
- Fixed transforms of free rigid bodies lagging behind their velocities (interpolated motion state)
- Fixed aerodynamic drag (linear instead of quadratic)
- Water viscosity computed from the water temperature
- *Fixed lighting: inverse square law of point and spot lights, sun light applied with a double cosine factor and sky light too strong compared to the sun*
- *Fixed tone mapping (filmic curve applied to the gamma-corrected image)*
- Sun light under water is refracted and attenuated according to Fresnel equations, including the direction of the cast shadows
- Implemented capillary ripples on the water surface and caustics under water, with parser support (``ripples``)
- Implemented the view of the water surface from below: Snell's window, total internal reflection and the mirror image of the underwater scene
- Implemented the diffuse light under water, reflected by a bottom (e.g. the floor of a pool) and by the surface, which lights shadows and surfaces facing sideways and down and scatters in the water, with parser support (``<bottom>``)
- *In-scattering of the sun light is no longer multiplied by 10 (the in-scattering of the diffuse light replaces it)*
- Added exposure compensation of the color camera to the parser (``exposure_compensation``)
- *The auto exposure follows the brightness with a time constant in simulation time instead of by a share per frame, and starts at the metered value: images were white for the first 75 frames*
- Added a model of the lens and the image sensor of the color camera: lens distortion and vignetting (``lens``), fixed or automatic white balance (``white_balance``), read and shot noise (``noise``) and motion blur (``exposure_time``), with parser support; a paired segmentation camera follows the distortion of the lens
- Added an option to define the absorption and scattering coefficients of the water directly, instead of through the water type (``absorption``, ``scattering``, ``Ocean::SetWaterOptics()``), with parser support
- Fixed the index count of the drawn meshes (four times too many indices were drawn, read beyond the index buffers)
- *Reimplemented the bottom tracking of the DVL: the velocity is computed from the velocities measured along the beams, relative to the surfaces they hit, and requires at least three valid beams (previously one beam hitting anything was enough); the altitude is the mean of the beams instead of the shortest one; the velocity noise is added to the beams, which makes the vertical velocity less noisy than the horizontal one*
- Added an optional maximum incidence angle of the DVL beams (``max_incidence_angle``) and access to the state of each beam (``DVL::IsBeamValid()``, ``GetBeamRange()``, ``GetBeamVelocity()``) and to the level of the velocity noise (``GetVelocityStdDev()``), with parser support
- Fixed water velocity of the DVL not being relative to the sensor when there was no bottom lock
- Added error models common to all scalar sensors: latency with jitter, random dropouts, bias (turn-on bias, random walk or first-order Gauss-Markov process), resolution and scale (``latency``, ``dropouts``, ``bias``, ``resolution``, ``scale``), with parser support
- *The yaw drift of the IMU is also measured as an angular velocity around the vertical*, and a share of every turn can be added to the yaw angle (``yaw_scale``)
- Added pausing of the simulation and stepping of a paused simulation by a requested number of steps, as fast as possible (``SimulationManager::SetPaused()``, ``RequestSteps()``)
- Added a seed for all random number generators of the library (``SimulationManager::SetRandomSeed()``), to make the noise of sensors and communication devices repeatable
- Added lock-stepped rendering of the vision sensors (``GraphicalSimulationApp::SetLockStep()``): the simulation waits for the renderer, so that each frame shows the state of the simulation at the step in which it was due and no frame is skipped, independently of the speed of the computer
- Added rendering without a window (``RenderSettings::offscreen``), using the offscreen video driver of SDL2: vision sensors can be simulated without a display, also with software rendering
- The graphical app can render on demand (``renderOnDemand_``): a frame is drawn only when a view is due or there was input
- Sensor cameras are rendered as they become due, paced by the fastest one: slower cameras and the window are rendered right after its frames, and the window at most every 50 ms while cameras run
- Caustics computed only for the frames rendering cameras, at most 30 times per second, down to the bottom, on a coarser grid
- Flat ocean no longer simulates the waves; screen-space reflections under a flat surface only for reflective looks; mirror image of the scene in the surface rendered without sun shadows; fewer samples in soft shadows
- The window is rendered at most every 33 ms when no camera runs, not at all while minimized, and without screen-space reflections above the surface; caustics maps of 512x512 texels
- Fixed shaders of the ocean surface failing to link with some drivers (transparent surface)
- Fixed crash at start-up with waves enabled on recent Mesa drivers: the wave displacement code, shared by shaders of several stages, was compiled for the compute and tessellation stages with a GLSL version that does not have them
- Fixed GPU hang at start-up with the ocean enabled: a frame rendered before the first simulation step simulated the suspended particles with an uninitialized number of velocity fields, which could make the compute shader loop for ever
- Fixed crashes on exit when the application finished while the simulation was running (``Quit()``, e.g., with the ESC key, or ``CleanUp()`` called directly): the scenario was destroyed, and the drawing queue updated, while the simulation thread was still stepping; the simulation thread is now always stopped first, also in console applications
- Added transparent looks, defined by the opacity (``opacity``) and by the alpha channel of the albedo texture, with parser support: in the color cameras their surfaces are blended with what is behind them, while the other cameras see them, and they cast shadows, where their opacity is at least 0.5
- *The alpha channel of albedo textures is no longer ignored: textures with texels that are not opaque make the surfaces transparent*

1.5
===

-  Implemented an event-based camera
-  Implemented an optical flow sensor
-  Implemented a segmentation camera
-  Implemented a thermal camera
-  *Implemented an optical modem*
-  *Improved processing of messages of all communication devices*
-  Extended look definition to support temperature maps
-  Added water temperature
-  Added air temperature, pressure, and humidity
-  Added a test application for all camera types
-  Updated marine snow rendering to use the same particle system for vision sensors attached to the same body
-  Removed failing framerate limitting and added option to enable vertical synchronisation
-  Fixed application of hydrodynamic drag coefficients to compound bodies
-  Fixed problems with vision sensor framerate not consistent with settings
-  Fixed switching on/off lights

1.4
===

-  *Reimplemented the thruster actuator to support combinations of different mathematical models*
-  *Rewritten computation of hydrodynamic drag*
-  *Simple thruster is now a new actuator class and displays a rotating propeller*
-  Implemented new trajectory generator for animated bodies utilising B-splines (now default)
-  Extended glue to support joining links of two Featherstone robots together
-  Extended fixed joint class to support updates of joint definition (dynamic activation/deactivation)
-  Added a watchdog timer to the actuators, including parser support
-  Added access to the viscous and quadratic hydrodynamic drag coefficients, including parser support
-  Added an option to set internal parts of a compound body as always visible
-  Added access to the computed wetted surface area and submerged volume
-  Added maximum angular rate of change of the rudder actuator angle, to represent the actuator's dynamics
-  Added an option to specify fluid dynamics computation prescaler, including parser support
-  *Fixed loading sRGB and linear textures (fixes normal map issues)*
-  Fixed ocean rendering error when switching between different views 
-  Fixed calculation and rendering of the ellipsoidal approximation used for added mass estimation
-  Fixed buoyancy force calculation for flat ocean (floating bodies are not rotating or moving anymore!)
-  Fixed IMU readings, adding the missing gravitational and centrifugal accelerations
-  Fixed rendering of vision sensor outputs for debug purposes
-  Fixed getting robot transform
-  Fixed acoustic modem implementation eliminating problem with modems not seeing each other
-  Fixed sonar update frequency implementation to allow for slow updates
-  Fixed Stonefish logo and icon

1.3
===

-  *Restructured the SimulationApp class and its children to support the new ROS2 interface*
-  *Reimplemented Robot definition to allow for two different algorithms: the Featherstone's algorithm and a general constraint solving algorithm; the general algorithm allows for kinematic loops in the robot structure*
-  *Added origin definition to standard obstacle solids to enable local transformations*
-  *Updated definition of accelerometer, gyroscope and IMU sensors, including parser support*
-  *Extended DVL model, with water layer velocity measurement and new noise models, including parser support*
-  Added easy access to the parameters of the constraint solver, including parser support
-  Implemented an INS combining internal gyroscopes and accelerometers with external sensors like DVL and GPS, including parser support
-  Implemented methods which enable live updates of sensor and actuator frames
-  Implemented magnetic interaction between materials to enable simulation of permanent magnets
-  Implemented parsing of mathematical expressions in scenario files
-  Improved support for console simulations
-  Improved support for non-realitime simulations
-  Separated underwater and above water rendering paths
-  Eliminated precomputation of atmospheric scattering (loaded from resources)
-  Improved ocean reflections
-  Reimplemented XML parser logging mechanism
-  Significantly improved XML parser error and warning messages (easier location of errors)
-  Extended implementation of velocity fields to facilitate online updates
-  Added optional functionality to embed internal resources in the library binary
-  Fixed spline interpolation of trajectories with subsequent overlapping points
-  Fixed measurement of accelerations
-  Fixed unstable multibody joint position control
-  Fixed computation of moments of inertia
-  Fixed trackball implementation - better zoom and translation of the main 3D view
-  Fixed mouse issues in the main 3D view

1.2
===

-  Animated bodies - bodies moving according to a predefined trajectory
-  Trajectory generators for animated bodies (piece-wise linear and spline interpolation)
-  Sensors can now be attached to all kinds of bodies, as well as the world frame
-  *New implementation of the 3-axis gyroscope, with a measurement bias*
-  *IMU implementation extended with yaw angle drift and per channel characteristics*
-  Noise definition for sonars and the depth camera
-  Sonar output reduced to 8 bit, to better reflect real sensors
-  *Lights can now be easily attached to any kind of body, as well as the world frame*
-  *New XML syntax for defining lights*
-  *Communication devices can now be attached to all kinds of bodies, as well as the world frame*
-  Fixed beam occlusion testing for acoustic comms and introduced option to disable it
-  *New implementation of the USBL, including measurement resolution*
-  Looks are now parsed from the included files
-  "Shift" key can be used to move the main window camera faster
-  Display of keymap in the GUI (press 'K')
-  Sun light shadows on ocean surface
-  Screen-space reflections quality settings
-  Fixed reflections on ocean surface
-  Fixed horizon rendering problems
-  Fixed particle motion
-  Fixed cascaded shadow mapping
-  Fixed depth camera minimum range

1.1
===

-  Removed external dependence on the Bullet Physics Library and included necessary parts in the source tree
-  Updated the mathematical models of the thruster and the propeller actuators
-  Optimised computation of the geometry-based hydrodynamics/aerodynamics
-  Implemented new visualisation of underwater currents (water velocity field)
-  Fixed crashes when trying to create marine actuators in a simulation without ocean
 
1.0
===

-  Fully GPU-based simulation of mechanical scanning imaging sonar (MSIS)
-  Improvements in all sonar simulations
-  Significant improvement to DVL performance when heightfield terrain is used
-  Heightfield terrain now supports 16 bit heightmaps
-  New syntax for loading ocean and atmosphere definitons using the XML parser
-  Support for arguments passed to the included files
-  New, complete, beautiful documentation generated with Sphinx

0.9
===

-  Moved to the OpenGL 4.3 functionality (compute shaders)
-  Complete rewrite of the ocean/underwater rendering pipeline
-  Light absorption and scattering in water based on Jerlov measurements
-  Full support of photo-reallistic sky and sunlight as well as point and spot lights
-  New, linear tree based, automatic LOD algorithm
-  New automatic exposure (histogram based) and anti-aliasing (FXAA) algorithms
-  Logarythmic depth buffer for planet scale rendering without precision issues
-  Fully GPU-based simulation of forward-looking sonar (FLS)
-  Fully GPU-based simulation of side-scan sonnar (SSS)
-  Normal mapping to enable high resolution surface details
-  Faster download of data from the GPU memory
-  Scheduling of the rendering of multiple views
-  Reallistic measurement of the drawing time
-  Interactive selection outline in 3D view
-  OpenGL function handlers provided through GLAD (dropped outdated GLEW)
-  General cleaning of code and refactoring
-  Dozens of bug fixes

Origins
=======

This project started when I was writing my PhD thesis and needed a realtime simulator for a balancing mono-wheel robot. The simulator not only had to be fast but also deliver high fidelity results. After investigating commercial solutions I have reached the conculsion that I need to implement my own tool becasue simulation times were prohibitively long and no direct interaction with the robot was possible. I decided to use Bullet Physics library and build a simulator capable of computing multi-body dynamics with an analytic tyre-ground collision model, in realitime.
Thanks to this simulator I was able to implement my whole control system in a virtual environment and simulate the robot in an interactive way, which allowed me to finish my PhD thesis.

During my PhD studies I had a brief adventure with underwater robotics and after I finished my PhD I started working in this field. 
Being mostly interested in control design, I have realised that a modern simulator for underwater robots is missing. That is how I started exteding *Stonefish* with marine robotics features and regularily using it in my research. 
I saw that this work can be of benefit for the whole marine robotics community and decided to release it as open-source software.