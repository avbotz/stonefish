.. _sensors:

=======
Sensors
=======

A rich set of sensor simulations is available in the *Stonefish* library, including the ones specific for the marine robotics. The implemented sensors can be divided into three groups: the :ref:`joint sensors <joint-sensors>`, the :ref:`link sensors <link-sensors>` and the :ref:`vision sensors <vision-sensors>`. Each sensor type is described below to understand its operation and the way to include it in the simulation scenario. Most of the sensors include appropriate noise models which can be optionally enabled. 

.. warning:: 

    Depending on the group that the sensor belongs to, it can be attached to different kind of bodies. 
    :ref:`joint-sensors` can only be attached to robotic joints. :ref:`link-sensors` can be attached to robotic links as well as dynamic and animated bodies. :ref:`vision-sensors` can be attached to all kinds of bodies, including the static ones, as well as directly to the world frame.

.. warning::

    When creating sensors in the XML syntax, their definitions have to always be located inside the definition of the robot/body that the sensor is to be attached to. In case of vision sensors attached to the world, the definitions should be located at the root level.

.. warning::

    Attributes defining a separate value for each axis (e.g., ``angular_velocity`` or ``linear_acceleration``) have to be given as three values ``"x y z"``, even if all values are the same. A single value is not accepted: a required attribute causes a parsing error and an optional one is ignored.

Common properties
=================

All of the sensors share a few common properties. Each sensor has a **name**, a refresh **rate** and a **type**. Moreover, all sensors include some type of visual representation of the sensor location and basic properties, e.g., field of view. 

Optionally, the user can specify a mesh file, which is used to render a visualisation of a particular device. This can be achieved by using the following syntax:

.. code-block:: xml
    
    <sensor name="Profiler" rate="10.0" type="profiler">
       <!-- profiler definitions here -->
       <visual filename="profiler_vis.obj" scale="1.0" look="black"/>
    </sensor>

.. code-block:: cpp

    std::unique_ptr<sf::Profiler> prof = std::make_unique<sf::Profiler>(...);  
    prof->SetVisual(sf::GetDataPath() + "profiler_vis.obj", 1.0, "black");

.. warning::

    It is important to export the visualisation geometry already aligned with the frame of the sensor, i.e., with the same location of the origin and with properly defined axes. When rendering the model, the simulator will transform it automatically to the current sensor frame. 

.. note::

    In the following sections, description of each specific sensor implementation is accompanied with an example of sensor instantiation through the XML syntax and the C++ code. It is assumed that the XML snippets are located inside the definition of a robot. In case of C++ code, it is assumed that an object ``sf::Robot* robot = new sf::Robot(...);`` was created before the sensor definition. 

Measurement errors
==================

Besides the white noise defined separately for each type of sensor, all sensors that return scalar measurements (the joint and the link sensors) share a set of optional error models, representing the behaviour of real devices that matters most for state estimation and control:

1) **Latency** - a measurement becomes available some time after it was taken. The timestamp of the measurement remains the time when it was taken. An optional ``jitter`` is the standard deviation of the latency.

2) **Dropouts** - periods of time, starting at random, in which the sensor delivers no measurements. They are defined by the mean number of dropouts per second (``rate``) and the mean ``duration`` of a dropout (exponential distribution), or the duration of every dropout if ``exponential`` is ``false``. This element can be repeated, for dropouts of different causes.

3) **Bias** - a sum of a constant offset, drawn from a normal distribution with the standard deviation ``initial`` every time the sensor is reset (turn-on bias), and an offset that changes slowly: a random walk driven by a white noise of intensity ``random_walk`` [unit s\ :sup:`-1/2`], or a first-order Gauss-Markov process if a ``correlation_time`` [s] is defined.

4) **Resolution** - the measurement is rounded to a multiple of the defined ``value`` (quantization).

5) **Scale** - a constant share ``error`` of the measured value is added to it.

The bias, the resolution and the scale are defined for all channels of the sensor that measure a ``quantity`` of the same type (``length``, ``angle``, ``velocity``, ``angular_velocity``, ``acceleration``, ``force``, ``torque``, ``current``, ``pressure`` or ``unitless``), or for a single ``channel`` selected by its index. These elements can be repeated.

.. code-block:: xml
    
    <sensor name="IMU" rate="50.0" type="imu">
       <!-- IMU definitions here -->
       <latency value="0.02" jitter="0.002"/>
       <dropouts rate="0.01" duration="0.5"/>
       <dropouts rate="0.001" duration="3.0" exponential="false"/>
       <bias quantity="angular_velocity" initial="0.002" random_walk="0.00002" correlation_time="300.0"/>
       <bias channel="2" random_walk="0.0001"/> <!-- yaw angle -->
       <resolution quantity="acceleration" value="0.001"/>
       <scale quantity="acceleration" error="0.002"/>
    </sensor>

.. code-block:: cpp

    std::unique_ptr<sf::IMU> imu = std::make_unique<sf::IMU>(...);
    imu->SetLatency(0.02, 0.002);
    imu->AddDropouts(0.01, 0.5);
    imu->AddDropouts(0.001, 3.0, false);
    imu->SetBias(sf::QuantityType::ANGULAR_VELOCITY, 0.002, 0.00002, 300.0);
    imu->SetChannelBias(2, 0.0, 0.0001);
    imu->SetResolution(sf::QuantityType::ACCELERATION, 0.001);
    imu->SetScaleError(sf::QuantityType::ACCELERATION, 0.002);

Plugins
=======

Available sensors can be extended by creating a plugin (see :ref:`Plugin interface <plugin_interface>`). When loading these plugins using the XML syntax, the type of the sensor has to be defined as ``plugin`` and a path to the plugin library has to be provided, through a ``plugin`` attribute.

.. code-block:: xml

    <sensor name="SensorPlugin" rate="10.0" type="plugin" plugin="path/to/plugin/library">
        <!-- specific definitions here -->
    </sensor>

When developing plugins you are required to specify the ``sf::ConstructInfo`` structure which will be used to automatically load the required and optional parameters from the XML file. Moreover, as the plugin has to be defined as a subclass of one of the sensor types, it will automatically behave like a joint or a link sensor, and will requires the same parameters, as described in the following sections. The plugin can be loaded using the C++ code as well.


.. _joint-sensors:

Joint sensors
=============

The joint sensors are attached to the robotic joints and measure their internal states. All of them share the following properties:

1) **Name:** unique string

2) **Rate:** sensor update frequency [Hz] (optional)

3) **Type:** type of the sensor

4) **History length**: the size of the measurement buffer

5) **Joint name**: the name of the robot joint that the sensor is attached to

.. code-block:: xml
    
    <sensor name="{1}" rate="{2}" type="{3}">
       <!-- specific definitions here -->
       <history samples="{4}"/>
       <joint name="{5}"/>
    </sensor>

Rotary encoder
--------------

The rotary encoder measures the rotation angle of a specified joint. It does not have any specific properties.

.. code-block:: xml

    <sensor name="Encoder" rate="10.0" type="encoder">
        <history samples="100"/>
        <joint name="Joint1"/>
    </sensor>

.. code-block:: cpp

    #include <Stonefish/sensors/scalar/RotaryEncoder.h>
    
    robot->AddJointSensor(std::make_unique<sf::RotaryEncoder>("Encoder", 10.0, 100), "Joint1");

Torque (1-axis)
---------------

The torque sensor measures the torque excerted on a specified joint. The measurement range and the standard deviation of the measured torque can be optionally defined.

.. code-block:: xml

    <sensor name="Torque" rate="100.0" type="torque">
        <range torque="10.0"/>
        <noise torque="0.05"/>
        <history samples="100"/>
        <joint name="Joint1"/>
    </sensor>

.. code-block:: cpp

    #include <Stonefish/sensors/scalar/Torque.h>
    
    std::unique_ptr<sf::Torque> torque = std::make_unique<sf::Torque>("Torque", 100.0, 100);
    torque->SetRange(10.0);
    torque->SetNoise(0.05);
    robot->AddJointSensor(std::move(torque), "Joint1");

Force-torque (6-axis)
---------------------

The force-torque sensor is a 6-axis sensor located in a specified joint. It measures force and torque in all three directions of a Cartesian reference frame, attached to the child link of the joint. The measurement range for each of the sensor channels and the standard deviation of measurements can be optionally defined.

.. code-block:: xml

    <sensor name="FT" rate="100.0" type="force_torque">
        <range force="10.0 10.0 100.0" torque="1.0 1.0 2.0"/>
        <noise force="0.5" torque="0.05"/>
        <origin xyz="0.0 0.0 0.0" rpy="0.0 0.0 0.0"/>
        <history samples="1"/>
        <joint name="Joint1"/>
    </sensor>

.. code-block:: cpp

    #include <Stonefish/sensors/scalar/ForceTorque.h>

    std::unique_ptr<sf::ForceTorque> ft = std::make_unique<sf::ForceTorque>("FT", sf::I4(), 100.0, 1);
    ft->SetRange(sf::Vector3(10.0, 10.0, 100.0), sf::Vector3(1.0, 1.0, 2.0));
    ft->SetNoise(0.5, 0.05);
    robot->AddJointSensor(std::move(ft), "Joint1");

.. _link-sensors:

Link sensors
============

The link sensors measure motion related or environment related quantities. They can be attached to the robotic links or any dynamic or animated body. All of them share the following properties:

1) **Name:** unique string

2) **Rate:** sensor update frequency [Hz] (optional)

3) **Type:** type of the sensor

4) **History length**: the size of the measurement buffer

5) **Origin:** the transformation from the link (body) frame to the sensor frame

6) (For robots) **Link name**: the name of the robot link that the sensor is attached to

.. code-block:: xml
    
    <sensor name="{1}" rate="{2}" type="{3}">
       <!-- specific definitions here -->
       <history samples="{4}"/>
       <origin xyz="{5a}" rpy="{5b}"/>
       <link name="{6}"/>
    </sensor>

Accelerometer
-------------

The accelerometer measures the linear acceleration of the link, along three perpendicular axes. The linear acceleration measurement range, as well as the standard deviation of the measurements, can be optionally defined for each axis.

.. code-block:: xml

    <sensor name="Acc" rate="10.0" type="accelerometer">
        <range linear_acceleration="1000.0 1000.0 2000.0"/>
        <noise linear_acceleration="0.1 0.1 0.1"/>
        <history samples="1"/>
        <origin xyz="0.1 0.0 0.0" rpy="0.0 0.0 0.0"/>
        <link name="Link1"/>
    </sensor>

.. code-block:: cpp

    #include <Stonefish/sensors/scalar/Accelerometer.h>

    std::unique_ptr<sf::Accelerometer> acc = std::make_unique<sf::Accelerometer>("Acc", 10.0, 1);
    acc->SetRange(sf::Vector3(1000.0, 1000.0, 2000.0));
    acc->SetNoise(sf::Vector3(0.1, 0.1, 0.1));
    robot->AddLinkSensor(std::move(acc), "Link1", sf::Transform(sf::Quaternion(0.0, 0.0, 0.0), sf::Vector3(0.1, 0.0, 0.0)));

Gyroscope
---------

The gyroscope measures the angular velocities of the link, around three perpendicular axes. The angular velocity measurement range, as well as the standard deviation of the measurements and the measurement bias, can be optionally defined, for each axis.

.. code-block:: xml

    <sensor name="Gyro" rate="10.0" type="gyroscope">
        <range angular_velocity="100.0 100.0 200.0"/>
        <noise angular_velocity="0.05 0.05 0.05" bias="0.003 0.003 0.003"/>
        <history samples="1"/>
        <origin xyz="0.1 0.0 0.0" rpy="0.0 0.0 0.0"/>
        <link name="Link1"/>
    </sensor>

.. code-block:: cpp

    #include <Stonefish/sensors/scalar/Gyroscope.h>

    std::unique_ptr<sf::Gyroscope> gyro = std::make_unique<sf::Gyroscope>("Gyro", 10.0, 1);
    gyro->SetRange(sf::Vector3(100.0, 100.0, 200.0));
    gyro->SetNoise(sf::Vector3(0.05, 0.05, 0.05), sf::Vector3(0.003, 0.003, 0.003));
    robot->AddLinkSensor(std::move(gyro), "Link1", sf::Transform(sf::Quaternion(0.0, 0.0, 0.0), sf::Vector3(0.1, 0.0, 0.0)));
    
IMU
---

The inertial measurement unit (IMU) measures the orientation, angular velocities, and linear accelerations of the link. The angular velocity and linear acceleration measurement ranges and the standard deviation of angle, angular velocity, and linear acceleration measurements can be optionally defined, for each axis. Additionally, the errors of the gyroscope around the vertical, which add up in the yaw angle, can be specified: a drift rate (``yaw_drift``) and a share of every turn (``yaw_scale``).

.. code-block:: xml

    <sensor name="IMU" rate="10.0" type="imu">
        <range angular_velocity="10.0 10.0 5.0" linear_acceleration="10.0 10.0 10.0"/>
        <noise angle="0.1 0.1 0.5" angular_velocity="0.05 0.05 0.05" yaw_drift="0.001" yaw_scale="0.003" linear_acceleration="0.1 0.1 0.1"/>
        <history samples="1"/>
        <origin xyz="0.1 0.0 0.0" rpy="0.0 0.0 0.0"/>
        <link name="Link1"/>
    </sensor>

.. code-block:: cpp

    #include <Stonefish/sensors/scalar/IMU.h>

    std::unique_ptr<sf::IMU> imu = std::make_unique<sf::IMU>("IMU", 10.0, 1);
    imu->SetRange(sf::Vector3(10.0, 10.0, 5.0), sf::Vector3(10.0, 10.0, 10.0));
    imu->SetNoise(sf::Vector3(0.1, 0.1, 0.5), sf::Vector3(0.05, 0.05, 0.05), 0.001, sf::Vector3(0.1, 0.1, 0.1));
    imu->SetYawScaleError(0.003);
    robot->AddLinkSensor(std::move(imu), "Link1", sf::Transform(sf::Quaternion(0.0, 0.0, 0.0), sf::Vector3(0.1, 0.0, 0.0)));

Odometry
--------

The odometry sensor is a virtual sensor which can be used to obtain the navigation ground truth or emulate navigation system with errors.
It measures position, linear velocities, orientation and angular velocities. Standard deviation for each of the quantities can be optionally specified.

.. code-block:: xml

    <sensor name="Odometry" rate="10.0" type="odometry">
        <noise position="0.05" velocity="0.01" angle="0.1" angular_velocity="0.05"/>
        <history samples="1"/>
        <origin xyz="0.0 0.0 0.0" rpy="0.0 0.0 0.0"/>
        <link name="Link1"/>
    </sensor>

.. code-block:: cpp

    #include <Stonefish/sensors/scalar/Odometry.h>

    std::unique_ptr<sf::Odometry> odom = std::make_unique<sf::Odometry>("Odometry", 10.0, 1);
    odom->SetNoise(0.05, 0.01, 0.1, 0.05);
    robot->AddLinkSensor(std::move(odom), "Link1", sf::I4());

GPS
---

The global positioning system (GPS) sensor measures the position of the link in the world frame and converts it into the geographic coordinates and altitude. This sensor works only when above the water level. Optionally, it is possible to define the standard deviation of the position error in the NED frame. 

.. code-block:: xml

    <sensor name="GPS" rate="1.0" type="gps">
        <noise ned_position="0.5"/>
        <history samples="1"/>
        <origin xyz="0.0 0.0 0.0" rpy="0.0 0.0 0.0"/>
        <link name="Link1"/>
    </sensor>

.. code-block:: cpp

    #include <Stonefish/sensors/scalar/GPS.h>

    std::unique_ptr<sf::GPS> gps = std::make_unique<sf::GPS>("GPS", 1.0, 1);
    gps->SetNoise(0.5);
    robot->AddLinkSensor(std::move(gps), "Link1", sf::I4());

Compass
-------

The compass is measuring the heading of the robot. Optionally it is possible to define standard deviation of the measurement.

.. code-block:: xml

    <sensor name="Compass" rate="1.0" type="compass">
        <noise heading="0.1"/>
        <history samples="1"/>
        <origin xyz="0.0 0.0 0.0" rpy="0.0 0.0 0.0"/>
        <link name="Link1"/>
    </sensor>

.. code-block:: cpp

    #include <Stonefish/sensors/scalar/Compass.h>

    std::unique_ptr<sf::Compass> comp = std::make_unique<sf::Compass>("Compass", 1.0, 1);
    comp->SetNoise(0.1);
    robot->AddLinkSensor(std::move(comp), "Link1", sf::I4());

Pressure
--------

The pressure sensor measures the gauge pressure underwater. Pressure range as well as standard deviation of the measurement can be defined. 

.. code-block:: xml

    <sensor name="Pressure" rate="1.0" type="pressure">
        <range pressure="10000.0"/>
        <noise pressure="0.1"/>
        <history samples="1"/>
        <origin xyz="0.0 0.0 0.0" rpy="0.0 0.0 0.0"/>
        <link name="Link1"/>
    </sensor>

.. code-block:: cpp

    #include <Stonefish/sensors/scalar/Pressure.h>

    std::unique_ptr<sf::Pressure> press = std::make_unique<sf::Pressure>("Pressure", 1.0, 1);
    press->SetRange(10000.0);
    press->SetNoise(0.1);
    robot->AddLinkSensor(std::move(press), "Link1", sf::I4());

Doppler velocity log (DVL)
--------------------------

The Doppler velocity log (DVL) is a classic marine craft sensor, used for measuring vehicle velocity as well as water velocity. The implementation of DVL in the Stonefish library is using four acoustic beams (Janus configuration). Each beam that hits a surface within the operating range measures the distance to it and the velocity of the transducer along the beam, relative to that surface (which can be a moving body). The velocity of the robot along all three Cartesian axes is the least squares solution of the beam velocities, so it requires **at least three beams** with a usable echo (bottom lock). Otherwise, e.g., when the robot is too close to the bottom, too far from it or strongly tilted, the velocity is not measured and the status of the sensor reports no bottom ping. The altitude is the mean of the vertical distances measured by the beams. Optionally, a beam can be rejected when it grazes the surface: ``max_incidence_angle`` is the maximum angle between the beam and the normal of the surface (90 degrees by default, i.e., all echoes are accepted), which can be used to represent the loss of bottom lock next to steep slopes and walls. The state of each beam is available through the methods ``IsBeamValid()``, ``GetBeamRange()`` and ``GetBeamVelocity()``.

Additionally, the sensor model implements measurement of the water velocity across a specified layer. Water velocity is sampled in multiple points between layer boundaries and a weighted average is used to compute the result (center of the layer has the highest influence). It is possible to specify sensor operating range in terms of the altitude limits as well as the maximum measured velocity. Noise can be added to the measurements as well. The noise of the bottom velocity is added to the velocity measured along each beam. Its standard deviation, a sum of a percentage of the speed and a constant component, is defined for the horizontal velocity measured with all four beams; the noise of the vertical velocity is lower, as in a real device, and the noise grows when only three beams are available.

.. code-block:: xml

    <sensor name="DVL" rate="10.0" type="dvl">
        <specs beam_angle="30.0" beam_positive_z="false" max_incidence_angle="70.0"/>
        <range velocity="10.0 10.0 5.0" altitude_min="0.5" altitude_max="50.0"/>
        <water_layer minimum_layer_thickness="10.0" boundary_near="10.0" boundary_far="30.0"/>
        <noise velocity_percent= "0.3" velocity="0.1" altitude="0.03" water_velocity_percent="0.1" water_velocity="0.1"/>
        <history samples="1"/>
        <origin xyz="0.0 0.0 0.0" rpy="0.0 0.0 0.0"/>
        <link name="Link1"/>
    </sensor>

.. code-block:: cpp

    #include <Stonefish/sensors/scalar/DVL.h>

    std::unique_ptr<sf::DVL> dvl = std::make_unique<sf::DVL>("DVL", 30.0, false, 10.0, 1);
    dvl->SetMaxIncidenceAngle(70.0);
    dvl->SetRange(sf::Vector3(10.0, 10.0, 5.0), 0.5, 50.0);
    dvl->SetWaterLayer(10.0, 10.0, 30.0);
    dvl->SetNoise(0.3, 0.1, 0.03, 0.1, 0.1);
    robot->AddLinkSensor(std::move(dvl), "Link1", sf::I4());

Inertial Navigation System (INS)
--------------------------------

The inertial navigation system is an advanced navigation device combining readings from its high accuracy on-board gyroscopes and accelerometers with measurement from external sensors like DVL or GPS. Each measurement is a full set of naviation data, in the body frame, the NED frame, and the global frame. This is a preliminary implementation not including the EKF inside the device but only a simple constant acceleration prediction model.

The external sensors are optional and are referenced by their names inside the same robot, i.e., without the robot name prefix (``dvl="dvl"`` in robot ``Robot1`` connects to ``Robot1/dvl``). The output frame, defined relative to the sensor frame, is the frame in which the navigation data is reported. The range and the standard deviation of the inertial measurements can be defined for each axis separately (as three values ``"x y z"``). If the ``noise`` element is not defined, the measurements are noise-free.

.. code-block:: xml

    <sensor name="INS" rate="100.0" type="ins">
        <external_sensors dvl="dvl" gps="gps" pressure="pressure"/>
        <output_frame xyz="-0.2 -0.4 0.3" rpy="0.0 0.0 0.0"/>
        <range angular_velocity="10.0 10.0 5.0" linear_acceleration="10.0 10.0 10.0"/>
        <noise angular_velocity="0.00001745 0.00001745 0.00001745" linear_acceleration="0.00005 0.00005 0.00005"/>
        <history samples="1"/>
        <origin xyz="0.0 0.0 0.0" rpy="0.0 0.0 0.0"/>
        <link name="Link1"/>
    </sensor>

.. code-block:: cpp

    #include <Stonefish/sensors/scalar/INS.h>

    std::unique_ptr<sf::INS> ins = std::make_unique<sf::INS>("INS", 100.0, 1);
    ins->SetOutputFrame(sf::Transform(sf::Quaternion(0.0, 0.0, 0.0), sf::Vector3(-0.2, -0.4, 0.3)));
    ins->SetRange(sf::Vector3(10.0, 10.0, 5.0), sf::Vector3(10.0, 10.0, 10.0));
    ins->SetNoise(sf::Vector3(0.00001745, 0.00001745, 0.00001745), sf::Vector3(0.00005, 0.00005, 0.00005));
    ins->ConnectDVL(robot->GetName() + "/dvl");
    ins->ConnectGPS(robot->GetName() + "/gps");
    ins->ConnectPressure(robot->GetName() + "/pressure");
    robot->AddLinkSensor(std::move(ins), "Link1", sf::I4());

Profiler
--------

The profiler is a simple acoustic or laser-based device that measures distance to the obstacles by shooting a narrow beam, rotating around an axis, in one plane. Each measurement is a single distance, followed by a change in beam rotation. The specification of the profiler device requires two parameters: the field of view (FOV) and the number of rotation steps. It is also possible to define measured distance limits and measurement noise.

.. code-block:: xml

    <sensor name="Profiler" rate="10.0" type="profiler">
        <specs fov="120.0" steps="128"/>
        <range distance_min="0.5" distance_max="10.0"/>
        <noise distance="0.05"/>
        <history samples="1"/>
        <origin xyz="0.0 0.0 0.0" rpy="0.0 0.0 0.0"/>
        <link name="Link1"/>
    </sensor>

.. code-block:: cpp

    #include <Stonefish/sensors/scalar/Profiler.h>

    std::unique_ptr<sf::Profiler> prof = std::make_unique<sf::Profiler>("Profiler", 120.0, 128, 10.0, 1);
    prof->SetRange(0.5, 10.0);
    prof->SetNoise(0.05);
    robot->AddLinkSensor(std::move(prof), "Link1", sf::I4());

Multi-beam sonar
----------------

The multi-beam sonar is an acoustic device that measures distance to obstacles by sending acoustic pulses. It utilises multiple acoustic beams, arranged in a planar fan shape. This implementation neglects the beam parameters and resorts to tracing a single ray per beam. More advanced sonar simulations can be found under vision sensors.
The output of the multibeam is a planar distance map, in a cylindrical coordinate system. The specification of the multibeam device requires two parameters: the field of view (FOV) and the number of angle steps (beams). It is also possible to define measured distance limits and measurement noise.

.. code-block:: xml

    <sensor name="Multibeam" rate="1.0" type="multibeam">
        <specs fov="120.0" steps="128"/>
        <range distance_min="0.5" distance_max="50.0"/>
        <noise distance="0.1"/>
        <history samples="1"/>
        <origin xyz="0.0 0.0 0.0" rpy="0.0 0.0 0.0"/>
        <link name="Link1"/>
    </sensor>

.. code-block:: cpp

    #include <Stonefish/sensors/scalar/Multibeam.h>

    std::unique_ptr<sf::Multibeam> mb = std::make_unique<sf::Multibeam>("Multibeam", 120.0, 128, 1.0, 1);
    mb->SetRange(0.5, 50.0);
    mb->SetNoise(0.1);
    robot->AddLinkSensor(std::move(mb), "Link1", sf::I4());

.. _vision-sensors:

Vision sensors
==============

The simulation of the vision sensors is based on images generated by the GPU. In case of a typical color camera it means rendering the scene as usual and downloading the frame from the GPU. In case of a more sophisticated sensor like a forward-looking sonar (FLS) it means generating a special input image from the scene data, processing this image to account for the properties of the sensor, and generating an output display image. All processing is fully GPU-based for the ultimate performance. The vision sensors can be attached to the robotic links or any other bodies, as well as to the world frame directly. All of them share the following properties:

1) **Name:** unique string

2) **Rate:** sensor update frequency [Hz] (optional)

3) **Type:** type of the sensor

4) **Origin:** the transformation from the link/body/world frame to the sensor frame

5) **Link name**: the name of the robot link that the sensor is attached to (for robots)

.. code-block:: xml
    
    <sensor name="{1}" rate="{2}" type="{3}">
       <!-- specific definitions here -->
       <origin xyz="{4a}" rpy="{4b}"/>
       <link name="{5}"/>
    </sensor>

.. warning::

    When a vision sensor is attached directly to the world frame the ``<origin>`` tag changes name to ``<world_transform>``.

.. note::

    Sensor update frequency (rate) is not used in sonar simulations. The actual rate is determined by the maximum sonar range and the sound velocity in water.

Color camera
------------

The color camera is a virtual pinhole camera. The output image is rendered using the standard mode, the same as the visualisation in the main window. Its exposure is set automatically from the average luminance of the image, and can be shifted with the optional ``exposure_compensation`` [EV] to match a particular camera.

.. code-block:: xml

    <sensor name="Cam" rate="10.0" type="camera">
        <specs resolution_x="800" resolution_y="600" horizontal_fov="60.0"/>
        <rendering near="0.02" far="100.0" exposure_compensation="0.0"/>
        <origin xyz="0.0 0.0 0.0" rpy="0.0 0.0 0.0"/>
        <link name="Link1"/>
    </sensor>

.. code-block:: cpp

    #include <Stonefish/sensors/vision/ColorCamera.h>

    robot->AddVisionSensor(std::make_unique<sf::ColorCamera>("Cam", 800, 600, 60.0, 10.0), "Link1", sf::I4());

The image of a real camera differs from the ideal one in ways that matter when the images are used to develop or train vision algorithms. The following optional elements describe the lens and the image sensor of a particular camera. All of them are disabled by default.

1) **Lens** - the distortion of the lens is defined with the coefficients of the plumb bob (Brown-Conrady) model, ``k1``, ``k2``, ``k3`` (radial) and ``p1``, ``p2`` (tangential), the same ones that are estimated by camera calibration tools. The horizontal field of view then defines the focal length of the camera, and the scene is rendered with a field of view that covers the whole distorted image. The ``vignetting`` attribute is the fraction of light lost in the corners of the image. A segmentation camera paired with the camera follows its distortion.

2) **White balance** - fixed ``gains`` of the red, green and blue channels, or automatic white balance (``auto="true"``), which drives the mean color of the image towards gray like consumer cameras do. The gains of the red and blue channels, relative to the green one, do not exceed the ``limit`` (2.0 by default), and they adapt with the ``time_constant`` [s] (1.0 by default). Under water the automatic white balance removes a part of the blue-green cast of the image, which is characteristic for the footage from such cameras.

3) **Noise** - the noise of the image sensor, as a fraction of the full signal: ``read`` is the standard deviation of the noise that does not depend on the signal, and ``shot`` is the standard deviation at full signal of the noise that grows with the square root of the signal. The noise is amplified by the white balance gains, so under water it is the strongest in the red channel.

4) **Motion blur** - when the ``exposure_time`` [s] of the ``rendering`` element is defined, the image is blurred according to the motion of the camera during the exposure. The scene is considered static.

.. code-block:: xml

    <sensor name="Cam" rate="24.0" type="camera">
        <specs resolution_x="1920" resolution_y="1080" horizontal_fov="70.0"/>
        <rendering exposure_compensation="-0.5" exposure_time="0.02"/>
        <lens k1="-0.25" k2="0.06" p1="0.0" p2="0.0" k3="0.0" vignetting="0.3"/>
        <white_balance auto="true" limit="2.0" time_constant="1.0"/>
        <noise read="0.004" shot="0.02"/>
        <origin xyz="0.0 0.0 0.0" rpy="0.0 0.0 0.0"/>
        <link name="Link1"/>
    </sensor>

.. code-block:: cpp

    std::unique_ptr<sf::ColorCamera> cam = std::make_unique<sf::ColorCamera>("Cam", 1920, 1080, 70.0, 24.0);
    cam->SetExposureCompensation(-0.5);
    cam->SetExposureTime(0.02);
    cam->SetDistortion(-0.25, 0.06, 0.0, 0.0, 0.0);
    cam->SetVignetting(0.3);
    cam->SetAutoWhiteBalance(2.0, 1.0); // or cam->SetWhiteBalance(sf::Vector3(1.6, 1.0, 0.8));
    cam->SetNoise(0.004, 0.02);
    robot->AddVisionSensor(std::move(cam), "Link1", sf::I4());

Depth camera
------------

The depth camera captures a linear depth image. The output image is a grayscale floating-point bitmap, where black and white colors representing the minimum and maximum captured depth respectively. It is possible to define standard deviation of the depth measurements. 

.. code-block:: xml

    <sensor name="Dcam" rate="5.0" type="depth_camera">
        <specs resolution_x="800" resolution_y="600" horizontal_fov="60.0" depth_min="0.2" depth_max="10.0"/>
        <noise depth="0.02"/>
        <origin xyz="0.0 0.0 0.0" rpy="0.0 0.0 0.0"/>
        <link name="Link1"/>
    </sensor>

.. code-block:: cpp

    #include <Stonefish/sensors/vision/DepthCamera.h>

    std::unique_ptr<sf::DepthCamera> cam = std::make_unique<sf::DepthCamera>("Dcam", 800, 600, 60.0, 0.2, 10.0, 5.0);
    cam->SetNoise(0.02);
    robot->AddVisionSensor(std::move(cam), "Link1", sf::I4());

Event-based camera
------------------

The event-based camera simulates a new imaging sensor type that can asynchronously capture changes of brightness per image pixel. The model is closely following the operation of an actual device and the parameters should be familiar to the users.  
The output of the sensor is an array of events, together with their polarity and timestamp.

.. code-block:: xml
    
    <sensor name="EBCCam" type="event_based_camera" rate="5.0">
        <specs resolution_x="800" resolution_y="600" horizontal_fov="60.0"
            contrast_threshold_pos="0.1" contrast_threshold_neg="0.15" refractory_period_ns="100"/>
        <noise contrast_threshold_pos="0.01" contrast_threshold_neg="0.01"/>
        <origin xyz="0.0 0.0 0.0" rpy="0.0 0.0 0.0"/>
        <link name="Link1"/>
    </sensor>

.. code-block:: cpp

    #include <Stonefish/sensors/vision/EventBasedCamera.h>

    std::unique_ptr<sf::EventBasedCamera> cam = std::make_unique<sf::EventBasedCamera>("EBCCam", 800, 600, sf::Scalar(60.0), 0.1f, 0.15f, 100, 5.0);
    cam->SetNoise(0.01, 0.01);
    robot->AddVisionSensor(std::move(cam), "Link1", sf::I4());

Thermal camera
------------------

The thermal camera simulates an imaging device capable of capturing images in the infrared band. The output of the sensor is a floating point bitmap, where the pixel values represent the temperature in Celsius. The sensor can be optionally equipped with a noise model.

.. code-block:: xml

    <sensor name="Tcam" rate="5.0" type="thermal_camera">
        <specs resolution_x="800" resolution_y="600" horizontal_fov="60.0" temperature_min="-10.0" temperature_max="100.0"/>
        <noise temperature="0.2"/>
        <display colormap="jet" temperature_min="5.0" temperature_max="50.0"/>
        <origin xyz="0.0 0.0 0.0" rpy="0.0 0.0 0.0"/>
        <link name="Link1"/>
    </sensor>

.. code-block:: cpp

    #include <Stonefish/sensors/vision/ThermalCamera.h>

    std::unique_ptr<sf::ThermalCamera> cam = std::make_unique<sf::ThermalCamera>("Tcam", 800, 600, sf::Scalar(60.0), -10.f, 100.f, 5.0); 
    cam->SetNoise(0.2);
    cam->SetDisplaySettings(sf::ColorMap::JET, 5.0, 50.0);
    robot->AddVisionSensor(std::move(cam), "Link1", sf::I4());

Optical-flow camera
-------------------

The optical-flow camera is a virutal imaging device that captures the velocities of the objects in the scene. The output is a floating point bitmap, where the pixel values represent the velocity in the image plane (2D). The sensor can be optionally equipped with a noise model.

.. code-block:: xml

    <sensor name="OfCam" rate="5.0" type="optical_flow">
        <specs resolution_x="800" resolution_y="600" horizontal_fov="60.0"/>
        <noise velocity_x="10.0" velocity_y="10.0"/>
        <display velocity_max="500.0"/>
        <origin xyz="0.0 0.0 0.0" rpy="0.0 0.0 0.0"/>
        <link name="Link1"/>
    </sensor>

.. code-block:: cpp

    #include <Stonefish/sensors/vision/OpticalFlowCamera.h>

    std::unique_ptr<sf::OpticalFlowCamera> cam = std::make_unique<sf::OpticalFlowCamera>("OfCam", 800, 600, sf::Scalar(60.0), 5.0);
    cam->SetNoise(10.0, 10.0);
    cam->SetDisplaySettings(500.0);
    robot->AddVisionSensor(std::move(cam), "Link1", sf::I4());

Segmentation camera
-------------------

The segmentation camera is a virtual imaging device that captures the ID of the objects in the scene. The output is an unsigned short integer bitmap, where the pixel values represent the object ID. Additionally, the sensor generates a color mapped image.

Each named object of the simulation (entity, sensor, actuator or communication device) is drawn with its own ID, shared by all of its parts and kept for the whole scenario. The value 0 is the background and ``SegmentationCamera::OCEAN_PARTICLES_ID`` marks ocean particles. The name of the object drawn with ID `i` is the element `i` of ``SimulationManager::GetSegmentationLabels()``; IDs are assigned when objects are first drawn, so the list grows during the first frame and ``SimulationManager::GetSegmentationLabelsRevision()`` changes whenever it does. A transparent surface is labelled where its opacity is at least 0.5, otherwise the pixel gets the ID of what is seen through it (see :ref:`looks <looks>`).

Cameras that are not updated every simulation step are rendered one per frame, so a segmentation camera does not see the same scene as any other camera. To label the images of another camera, e.g., to generate training data, the segmentation camera can be paired with it, using the optional ``paired_camera`` element (or ``SegmentationCamera::PairWith()``). The paired cameras must have the same resolution. The segmentation camera is then rendered in the same frames as the other camera, from its viewpoint and with its projection (its own origin and field of view are ignored), whenever it is due according to its own rate, and both report the same capture time for these frames.

.. code-block:: xml

    <sensor name="SCam" rate="5.0" type="segmentation">
        <specs resolution_x="800" resolution_y="600" horizontal_fov="60.0"/>
        <origin xyz="0.0 0.0 0.0" rpy="0.0 0.0 0.0"/>
        <link name="Link1"/>
        <!-- Optional -->
        <paired_camera name="Cam"/>
    </sensor>

.. code-block:: cpp
    
    #include <Stonefish/sensors/vision/SegmentationCamera.h>

    std::unique_ptr<sf::SegmentationCamera> cam = std::make_unique<sf::SegmentationCamera>("SCam", 800, 600, sf::Scalar(60.0), 5.0);
    robot->AddVisionSensor(std::move(cam), "Link1", sf::I4());

The bounding boxes of the visible parts of the objects can be computed from the segmentation image, with the method ``ComputeBoundingBoxes()``, e.g., to annotate the images of a paired camera for training of object detectors. Each box holds the pixel value of the object, its extents in pixels and the number of its visible pixels, which can be used to skip objects that are barely visible. The method has to be called from the new data handler, when the image is available.

.. code-block:: cpp

    scam->InstallNewDataHandler([&](sf::SegmentationCamera* cam)
    {
        std::vector<std::string> labels = simulationManager->GetSegmentationLabels();
        for(const sf::SegmentationBox& box : cam->ComputeBoundingBoxes(50)) // At least 50 visible pixels
            printf("%s: x %u-%u, y %u-%u\n", labels[box.id].c_str(), box.xMin, box.xMax, box.yMin, box.yMax);
    });

LiDAR
-----

The LiDAR measures distances to objects by measuring the time-of-flight of the laser pulses emitted from the device and reflected back by the surface of the objects. The output image is a greyscale floating-point bitmap, where pixel values represent measured ranges.

.. code-block:: xml

    <sensor name="Lidar" rate="5.0" type="lidar">
        <specs resolution_x="800" resolution_y="600" horizontal_fov="120.0" vertical_fov="20.0" range_min="0.2" range_max="10.0"/>
        <origin xyz="0.0 0.0 0.0" rpy="0.0 0.0 0.0"/>
        <link name="Link1"/>
    </sensor>

.. code-block:: cpp

    #include <Stonefish/sensors/vision/Lidar.h>

    std::unique_ptr<sf::Lidar> lidar = std::make_unique<sf::Lidar>("Lidar", 800, 600, 120.0, 60.0, 0.2, 10.0, 5.0);
    robot->AddVisionSensor(std::move(lidar), "Link1", sf::I4());

Forward-looking sonar (FLS)
---------------------------

The forward-looking sonar (FLS) is an acoustic device utilising multiple acoustic beams arranged in a planar fan pattern, to generate an acoustic echo intensity map in cylindrical coordinates. This image can be used to detect obstacles or map underwater structures. A characteristic property of this kind of sonar is that the beam width perpendicular to the fan plane is significant, leading to multiple echoes from different beam parts which get projected on the same line. The FLS suffers from significant mesurement noise, which can be simulated as a combination of a multiplicative component and an additive component corrupting the measured echo intensity, both possible to adjust by providing their standard deviations.

The output data format can be set to one of the following options: uint8, uint16, uint32 or float32. It will naturally affect the resolution of the echo intensity measurements. 
When the output format is missing the sensor defaults to 8-bit unsigned integer. 

.. code-block:: xml

    <sensor name="FLS" type="fls">
        <specs beams="512" bins="500" horizontal_fov="120.0" vertical_fov="30.0" output_format="uint16"/>
        <settings range_min="0.5" range_max="10.0" gain="1.1"/>
        <noise multiplicative="0.01" additive="0.02"/>
        <display colormap="hot"/>
        <origin xyz="0.0 0.0 0.0" rpy="0.0 0.0 0.0"/>
        <link name="Link1"/>
    </sensor>

.. code-block:: cpp

    #include <Stonefish/sensors/vision/FLS.h>

    std::unique_ptr<sf::FLS> fls = std::make_unique<sf::FLS>("FLS", 512, 500, 120.0, 30.0, 0.5, 10.0, sf::SonarOutputFormat::U16);
    fls->SetDisplaySettings(sf::ColorMap::HOT);
    fls->SetGain(1.1);
    fls->SetNoise(0.01, 0.02);
    robot->AddVisionSensor(std::move(fls), "Link1", sf::I4());

.. note::

    The color map defines how the measurements are converted into a simulated display image. A set of implemented color maps includes: "hot", "jet", "perula", "greenblue", "coldblue" and "orangecopper". Their names correspond to the ones used in most scientific software, for easy identification.

Mechanical scanning imaging sonar (MSIS)
----------------------------------------

The mechanical scanning imaging sonar (MSIS) is an acoustic device utilising a single rotating acoustic beam. The beam rotates in one plane and generates an acoustic echo intensity map in cylindrical coordinates. This map can be used to detect obstacles or map underwater structures. This kind of sonar produces images similar to the FLS, but due to the rotation of the beam the image is corrupted by the robot's motion. The MSIS suffers from significant mesurement noise, which can be simulated as a combination of a multiplicative component and an additive component corrupting the measured echo intensity, both possible to adjust by providing their standard deviations.

The output data format can be set in the same way as for the FLS.

.. code-block:: xml

    <sensor name="MSIS" type="msis">
        <specs step="0.25" bins="500" horizontal_beam_width="2.0" vertical_beam_width="30.0"/>
        <settings range_min="0.5" range_max="10.0" rotation_min="-50.0" rotation_max="50.0" gain="1.5"/>
        <noise multiplicative="0.02" additive="0.03"/>
        <display colormap="hot"/>
        <origin xyz="0.0 0.0 0.0" rpy="0.0 0.0 0.0"/>
        <link name="Link1"/>
    </sensor>

.. code-block:: cpp

    #include <Stonefish/sensors/vision/MSIS.h>

    std::unique_ptr<sf::MSIS> msis = std::make_unique<sf::MSIS>("MSIS", 0.25, 500, 2.0, 30.0, -50.0, 50.0, 0.5, 10.0);
    msis->SetDisplaySettings(sf::ColorMap::HOT);
    msis->SetGain(1.5);
    msis->SetNoise(0.02, 0.03);
    robot->AddVisionSensor(std::move(msis), "Link1", sf::I4());

Side-scan sonar (SSS)
---------------------

The side-scan sonar (SSS) is an acoutic device with two tranducers, located symmetrically on the robot's hull, with a specified angular separation. The transducers are commonly pointing to the seafloor and allow for fast and detailed mapping of large areas. Each of the transducers emits and receives one beam, creating one line of an acoustic image. The display of the acoustic map is done by adding subsequent lines in a "waterfall" fashion. The SSS suffers from significant mesurement noise, which can be simulated as a combination of a multiplicative component and an additive component corrupting the measured echo intensity, both possible to adjust by providing their standard deviations.

The output data format can be set in the same way as for the FLS.

.. code-block:: xml

    <sensor name="SSS" type="sss">
        <specs bins="500" lines="400" horizontal_beam_width="2.0" vertical_beam_width="50.0" vertical_tilt="60.0"/>
        <settings range_min="1.0" range_max="100.0" gain="1.2"/>
        <noise multiplicative="0.02" additive="0.04"/>
        <display colormap="hot"/>
        <origin xyz="0.0 0.0 0.0" rpy="0.0 0.0 0.0"/>
        <link name="Link1"/>
    </sensor>

.. code-block:: cpp

    #include <Stonefish/sensors/vision/SSS.h>

    std::unique_ptr<sf::SSS> sss = std::make_unique<sf::SSS>("SSS", 500, 400, 50.0, 2.0, 60.0, 1.0, 100.0);
    sss->SetDisplaySettings(sf::ColorMap::HOT);
    sss->SetGain(1.2);
    sss->SetNoise(0.02, 0.04);
    robot->AddVisionSensor(std::move(sss), "Link1", sf::I4());