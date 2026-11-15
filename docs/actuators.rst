.. _actuators:

=========
Actuators
=========

A set of common actuator models is available in the *Stonefish* library, including the ones specific for the marine robotics. The implemented actuators can be divided into two groups: the joint actuators and the link actuators. Each actuator type is described below to understand its operation and the way to include it in the simulation scenario.

.. warning:: 

    Actuators can only be created in connection with a definition of a :ref:`robot <robots>`, because they have to be attached to a robot's joint or link.

Common properties
=================

All of the actuators share a few common properties. Each actuator has a **name** and a **type**.

Optionally, the user can enable a watchdog timer that will reset the actuator if no new setpoint was received for a specified timeout time. This can be achieved by using the following syntax:

.. code-block:: xml
    
    <actuator name="Thruster" type="thruster">
       <!-- thruster definitions here -->
       <watchdog timeout="1.0"/>
    </actuator>

.. code-block:: cpp

    std::unique_ptr<sf::Thruster> th = std::make_unique<sf::Thruster>(...);  
    th->SetWatchdog(Scalar(1));

Not all of the actuators are going to use the watchdog as it is limited to the ones that have a clear zero state.

.. note::

    In the following sections, description of each specific actuator implementation is accompanied with an example of actuator instantiation through the XML syntax and the C++ code. It is assumed that the XML snippets are located inside the definition of a robot. In case of C++ code, it is assumed that an object ``sf::Robot* robot = new sf::Robot(...);`` was created before the actuator definition. 

Plugins
=======

Available actuators can be extended by creating a plugin (see :ref:`Plugin interface <plugin_interface>`). When loading these plugins using the XML syntax, the type of the actuator has to be defined as ``plugin`` and a path to the plugin library has to be provided, through a ``plugin`` attribute.

.. code-block:: xml

    <actuator name="ActuatorPlugin" type="plugin" plugin="path/to/plugin/library">
        <!-- specific definitions here -->
    </actuator>

When developing plugins you are required to specify the ``sf::ConstructInfo`` structure which will be used to automatically load the required and optional parameters from the XML file. Moreover, as the plugin has to be defined as a subclass of one of the actuator types, it will automatically behave like a joint or a link actuator, and will requires the same parameters, as described in the following sections. The plugin can be loaded using the C++ code as well.

.. _joint-actuators:

Joint actuators
===============

The joint actuators are attached to the robot's joints and they apply forces or torques between the links. They share a set of common properties:

1) **Name:** unique string

2) **Type:** type of the actuator

3) **Joint name**: the name of the robot joint that the actuator is attached to

.. code-block:: xml
    
    <actuator name="{1}" type="{2}">
       <!-- specific definitions here -->
       <joint name="{3}"/>
    </sensor>

Motor
-----

A motor is a simple actuator that applies desired torque to the joint.

.. code-block:: xml

    <actuator name="Motor" type="motor">
        <joint name="Joint1"/>
    </actuator>

.. code-block:: cpp

    #include <Stonefish/actuators/Motor.h>

    std::unique_ptr<sf::Motor> motor = std::make_unique<sf::Motor>("Motor");
    motor->SetTorque(1.0);
    robot->AddJointActuator(std::move(motor), "Joint1");

Servomotor
----------

A servomotor is an electric motor connected with control and power circuits that allow for controlling it in two modes: position or velocity.
It is possible to define an initial position of the joint that will be achieved at the beginning of the simulation.

.. code-block:: xml

    <actuator name="Servo" type="servo">
        <controller position_gain="1.0" velocity_gain="1.0" max_torque="10.0" max_velocity="0.1"/>
        <joint name="Joint1"/>
        <initial position="0.5"/>
    </actuator>

.. code-block:: cpp

    #include <Stonefish/actuators/Servo.h>

    std::unique_ptr<sf::Servo> srv = std::make_unique<sf::Servo>("Servo", 1.0, 0.5, 10.0);
    srv->SetControlMode(sf::ServoControlMode::POSITION);
    srv->SetMaxVelocity(0.1);
    srv->SetDesiredPosition(0.5);
    robot->AddJointActuator(std::move(srv), "Joint1");

Link actuators
==============

The link actuators are attached to the robot's links and they apply forces or torques to the links. They share a set of common properties:

1) **Name:** unique string

2) **Type:** type of the actuator

3) **Origin:** the transformation from the link frame to the actuator frame

4) **Link name**: the name of the robot link that the actuator is attached to

.. code-block:: xml
    
    <actuator name="{1}" type="{2}">
       <!-- specific definitions here -->
       <origin xyz="{3a}" rpy="{3b}"/>
       <link name="{4}"/>
    </sensor>

Push
----

A push actuator is a virtual actuator that applies a given force to the attached body. The force can be optionally limited, separately in the positive and negative direction. Both limits are given as absolute values.

.. code-block:: xml

    <actuator name="Push" type="push">
        <specs inverted="false"/>
        <limits max_positive_force="10.0" max_negative_force="10.0"/>
        <origin xyz="0.0 0.0 0.0" rpy="0.0 0.0 0.0"/>
        <link name="Link1"/>
    </actuator>

.. code-block:: cpp

    #include <Stonefish/actuators/Push.h>

    std::unique_ptr<sf::Push> push = std::make_unique<sf::Push>("Push", false);
    push->SetForceLimits(10.0, 10.0);
    robot->AddLinkActuator(std::move(push), "Link1", sf::I4()); 

Propeller
---------

A propeller is an actuator working in atmosphere, representing an airplane propeller driven by a motor. The thrust coefficient can be optionally defined separately for the reverse direction, using the ``thrust_coeff_reverse`` attribute (by default it is equal to ``thrust_coeff``).

.. code-block:: xml

    <actuator name="Prop" type="propeller">
        <specs thrust_coeff="0.45" torque_coeff="0.02" max_rpm="1000" inverted="false"/>
        <propeller diameter="0.5" right="true">
            <mesh filename="propeller.obj" scale="1.0"/>
            <material name="Steel"/>
            <look name="Red"/>
        </propeller>
        <origin xyz="0.0 0.0 0.0" rpy="0.0 0.0 0.0"/>
        <link name="Link1"/>
    </actuator>

.. code-block:: cpp

    #include <Stonefish/actuators/Propeller.h>

    sf::PhysicsSettings phy;
    phy.mode = sf::PhysicsMode::AERODYNAMIC;
    phy.collisions = false;
    phy.buoyancy = false;

    std::unique_ptr<sf::Propeller> propeller = std::make_unique<sf::Propeller>(
        "Prop", std::make_unique<sf::Polyhedron>("PropMesh", phy, sf::GetDataPath() + "propeller.obj", 1.0, sf::I4(), "Steel", "Red"),
        0.5, std::make_pair(0.45, 0.45), 0.02, 1000, true, false
    );
    robot->AddLinkActuator(std::move(propeller), "Link1", sf::I4()); 

Simple thruster
---------------

A simple thruster is an extension of the *push* actuator that functions only underwater. It can be used, for example, in development of control systems that use idealised actuators for preliminary implementation or when the thruster model is supplied externally. 

.. code-block:: xml

    <actuator name="SimpleThruster" type="simple_thruster">
        <specs inverted="false"/>
        <limits max_positive_thrust="10.0" max_negative_thrust="10.0"/>
        <propeller right="true">
            <mesh filename="propeller.obj" scale="1.0"/>
            <material name="Steel"/>
            <look name="Red"/>
        </propeller>
        <origin xyz="0.0 0.0 0.0" rpy="0.0 0.0 0.0"/>
        <link name="Link1"/>
    </actuator>

.. code-block:: cpp

    #include <Stonefish/actuators/SimpleThruster.h>

    sf::PhysicsSettings phy;
    phy.mode = sf::PhysicsMode::SUBMERGED;
    phy.collisions = false;
    phy.buoyancy = false;

    std::unique_ptr<sf::SimpleThruster> thruster = std::make_unique<sf::SimpleThruster>(
        "SimpleThruster", std::make_unique<sf::Polyhedron>("PropMesh", phy, sf::GetDataPath() + "propeller.obj", 1.0, sf::I4(), "Steel", "Red"),
        true, false);
    thruster->SetThrustLimits(10.0, 10.0);
    robot->AddLinkActuator(std::move(thruster), "Link1", sf::I4()); 

Thruster
--------

A thruster actuator represents an underwater actuator based on a rotating propeller. Being the most common type of actuator for the underwater and surface vehicles it was given special attention. The mathematical model of the thruster is modular and combines two models: the model of rotor dynamics and the model of thrust (and torque) generation. The available models can be used in any combination, giving a very flexible setup, which should fulfill requirements of most of the users.

To properly define a thruster one has to supply a few common parameters, as well as, fill three blocks: propeller definition, rotor dynamics, and thrust model. The common parameters specify the range of the internal setpoint used to control the thruster, as well as, information about the setpoint values supplied by the user, which may be inverted and/or normalized (range [-1,1]) for convenience.

The following XML syntax presents the structue of the definition:

.. code-block:: xml

    <actuator name="Thruster" type="thruster">
        <specs max_setpoint="1000.0" inverted_setpoint="false" normalized_setpoint="true"/>
        <propeller diameter="0.2" right="true">
            <mesh filename="propeller.obj" scale="1.0"/>
            <material name="Steel"/>
            <look name="Red"/>
        </propeller>
        <rotor_dynamics type="...">
            <!-- rotor dynamics parameters here -->
        </rotor_dynamics>
        <thrust_model type="...">
            <!-- thrust model parameters here -->
        </thrust_model>
        <origin xyz="0.0 0.0 0.0" rpy="0.0 0.0 0.0"/>
        <link name="Link1"/>
    </actuator>

.. note:: 

    The limit of the thruster setpoint, called ``max_setpoint``, is an absolute value. The setpoints will be limited symmetrically. The quantity represented by the setpoints depends on the type of the input of the selected ``rotor_dynamics`` model. For the models with angular velocity input (``zero_order``, ``first_order`` and ``mechanical_pi``), the angular velocity of the propeller is additionally limited to twice the ``max_setpoint``, to protect against uncontrolled behaviour. The angular velocity is not limited for the models with torque or voltage input (``yoerger`` and ``bessa``).

The following rotor dynamics models are implemented, with their respective parameters and example XML syntax. The output of all of the models is the angular velocity of the propeller and the input quantity depends on the model of choice.

1. ``zero_order`` a simple passthrough (no dynamics), no parameters, input is angular velocity [rad/s].
   
.. code-block:: xml

    <rotor_dynamics type="zero_order"/>

2. ``first_order`` first order system, input is angular velocity [rad/s].
  - ``time_constant`` time constant [s] (a non-positive value disables the lag)

.. code-block:: xml

    <rotor_dynamics type="first_order">
        <time_constant value="1.0"/>
    </rotor_dynamics>

3. ``yoerger`` Yoerger's model, input is motor torque [Nm].
  - ``alpha``
  - ``beta``

.. code-block:: xml

    <rotor_dynamics type="yoerger">
        <alpha value="0.1"/>
        <beta value="0.5"/>
    </rotor_dynamics>

4. ``bessa`` Bessa's model, input is voltage [V].
  - ``jmsp`` inertia of the rotor
  - ``kv1`` linear thruster constant
  - ``kv2`` quadratic thruster constant
  - ``kt`` torque constant
  - ``rm`` resistance of motor windings 

.. code-block:: xml

    <rotor_dynamics type="bessa">
        <jmsp value="1.0"/>
        <kv1 value="100.0"/>
        <kv2 value="200.0"/>
        <kt value="1.0"/>
        <rm value="10.0"/>
    </rotor_dynamics>

5. ``mechanical_pi`` mechanical model of a rotating propeller, controlled using PI controller, input is angular velocity [rad/s].
  - ``rotor_inertia`` (optional) combined inertia of the propeller and the added intertia of the accelerated fluid [kgm2] (computed from the propeller mesh if not specified, ``propeller_inertia`` is accepted as an alternative name)
  - ``kp`` proportional gain
  - ``ki`` integral gain
  - ``ilimit`` integral limit (anti-windup)
  - ``max_torque`` (optional) limit of the motor torque [Nm] (no limit if not specified)

.. code-block:: xml

    <rotor_dynamics type="mechanical_pi">
        <rotor_inertia value="1.0"/>
        <kp value="8.0"/>
        <ki value="5.0"/>
        <ilimit value="10.0"/>
        <max_torque value="5.0"/>
    </rotor_dynamics>

The following thrust models are implemented, with their respective parameters and example XML syntax. The input to all of the models is the angular velocity of the propeller and the outputs are the generated thrust and the induced torque.

The parameters of the models describe a right-hand propeller. A left-hand propeller (``right="false"``) is a mirror image of a right-hand one, so when it rotates with angular velocity ω it generates the thrust that the model gives for -ω. As a result, a positive angular velocity produces a negative thrust and the forward and reverse characteristics of an asymmetric model are exchanged. The ``fluid_dynamics`` model accounts for the handedness internally. If the motor of a left-hand propeller is supposed to rotate in the opposite direction, so that a positive setpoint produces forward thrust (e.g., counter-rotating thrusters sharing the same thrust table), use ``inverted_setpoint="true"``.

1. ``quadratic``
  - ``thrust_coeff`` symmetrical thrust coeffcient

.. code-block:: xml

    <thrust_model type="quadratic">
        <thrust_coeff value="1.0"/>
    </thrust_model>
  
2. ``deadband``
  - ``thrust_coeff`` (``forward`` and ``reverse``) asymmetrical thrust coefficient
  - ``deadband`` (``lower`` and ``upper``) deadband limits, compared with ``ω|ω|`` (not with ω); the thrust is equal to ``reverse * (ω|ω| - lower)`` below the lower limit, ``forward * (ω|ω| - upper)`` above the upper limit, and zero in between
  
.. code-block:: xml

    <thrust_model type="deadband">
        <thrust_coeff forward="0.5" reverse="0.3"/>
        <deadband lower="-10.0" upper="10.0"/>
    </thrust_model>

3. ``linear_interpolation`` velocity to thrust transformation based on linearly interpolated tabulated data
  - ``input`` space separated list of angular velocity values (sorted automatically, repeated values have to correspond to the same output value)
  - ``output`` space separated list of thrust values (length eqal to input!)
  
.. code-block:: xml

    <thrust_model type="linear_interpolation">
        <input value="-100.0 -20.0 0.0 20.0 100.0"/>
        <output value="-7.0 -1.0 0.0 2.0 10.0"/>
    </thrust_model>

The thrust of a thruster driven by an open-loop speed controller depends on the supply (battery) voltage. To represent it, the tabulated data can be defined for multiple supply voltages. The optional attribute ``voltage`` of the ``output`` element is a space separated list of voltages [V], and the ``value`` attribute then holds one list of thrust values for each of them, one after another. The thrust is linearly interpolated between the lists defined for the two closest voltages, and the supply voltage is limited to the range of the defined ones. The initial supply voltage is defined by the optional attribute ``supply_voltage`` of the ``thrust_model`` element (the lowest defined voltage by default), and it can be changed during the simulation, using the ``SetSupplyVoltage()`` method of the thruster.

.. code-block:: xml

    <thrust_model type="linear_interpolation" supply_voltage="14.8">
        <input value="-1.0 -0.5 0.0 0.5 1.0"/>
        <output voltage="12.0 16.0" value="-28.5 -9.2 0.0 11.8 36.4
                                           -39.9 -14.1 0.0 17.3 51.5"/>
    </thrust_model>

4. ``fluid_dynamics`` model based on advanced fluid dynamics equations, taking into account incomming fluid velocity
  - ``thrust_coeff`` (``forward`` and ``reverse``) asymmetrical thrust coefficient
  - ``torque_coeff`` induced torque coeffcient

.. code-block:: xml

    <thrust_model type="fluid_dynamics">
        <thrust_coeff forward="0.5" reverse="0.3"/>
        <torque_coeff value="0.1"/>
    </thrust_model>

The ``quadratic``, ``deadband`` and ``linear_interpolation`` models do not generate torque by default. The optional attribute ``torque_ratio`` [m] of the ``thrust_model`` element adds a reaction torque, acting on the link about the thruster axis, with a magnitude of ``torque_ratio * |thrust|`` and a direction opposite to the rotation of the propeller (the same convention as in the ``fluid_dynamics`` model, which ignores this attribute). The default value is 0. For the Blue Robotics T200 thruster a value of about 0.02 m can be used (a rough estimate based on the rated power and speed, not a measured value), which gives about 1 Nm at full forward thrust. In the C++ code the ratio is set using the ``SetTorqueRatio()`` method of the thrust model.

.. code-block:: xml

    <thrust_model type="linear_interpolation" torque_ratio="0.02">
        <input value="-100.0 -20.0 0.0 20.0 100.0"/>
        <output value="-7.0 -1.0 0.0 2.0 10.0"/>
    </thrust_model>

.. note::

    The thrust and torque are reduced when the propeller is close to the water surface. They are multiplied by the submerged fraction of the propeller disk area, computed from the depth of the thruster origin (centre of the propeller) and the propeller diameter, assuming that the disk spans one diameter in the vertical direction. The result is additionally multiplied by a ventilation factor, which grows linearly from 0.5, when the centre of the propeller is at a depth equal to its radius, to 1.0, when it is at a depth equal to its diameter. Deeper than that the thrust is not affected, while a propeller that is completely out of water does not generate any thrust.

An example of a full thruster definition utilising the XML syntax and the C++ code are shown below.

.. code-block:: xml
    
    <actuator name="Thruster" type="thruster">
        <specs max_setpoint="400.0" inverted_setpoint="false" normalized_setpoint="true"/>
        <propeller diameter="0.18" right="true">
            <mesh filename="propeller.obj" scale="1.0"/>
            <material name="Steel"/>
            <look name="Red"/>
        </propeller>
        <rotor_dynamics type="mechanical_pi">
            <rotor_inertia value="1.0"/>
            <kp value="10.0"/>
            <ki value="5.0"/>
            <ilimit value="5.0"/>
        </rotor_dynamics>
        <thrust_model type="fluid_dynamics">
            <thrust_coeff forward="0.88" reverse="0.48"/>
            <torque_coeff value="0.05"/>
        </thrust_model>
        <origin xyz="0.0 0.0 0.0" rpy="0.0 0.0 0.0"/>
        <link name="Link1"/>
    </actuator>

.. code-block:: cpp

    #include <Stonefish/actuators/Thruster.h>

    sf::PhysicsSettings phy;
    phy.mode = sf::PhysicsMode::SUBMERGED;
    phy.collisions = false;
    phy.buoyancy = false;
    
    std::unique_ptr<sf::Polyhedron> prop = std::make_unique<sf::Polyhedron>("PropMesh", phy, sf::GetDataPath() + "propeller.obj", 1.0, sf::I4(), "Steel", "Red");
    std::unique_ptr<sf::MechanicalPI> rotorDynamics = std::make_unique<sf::MechanicalPI>(1.0, 10.0, 5.0, 5.0);
    std::unique_ptr<sf::FDThrust> thrustModel = std::make_unique<sf::FDThrust>(0.18, 0.88, 0.48, 0.05, true, 1000.0);
    std::unique_ptr<sf::Thruster> thruster = std::make_unique<sf::Thruster>("Thruster", std::move(prop), std::move(rotorDynamics), std::move(thrustModel), 0.18, true, 400.0, false, true);
    robot->AddLinkActuator(std::move(thruster), "Link1", sf::I4()); 

Variable buoyancy system (VBS)
------------------------------

A variable buoyancy system (VBS) is a container with an elastic wall, which can be filled with gas under pressure to change its volume and thus its buoyancy. It is used to control the depth of the robot. The VBS is defined by providing a set of meshes representing its states between minimum and maximum volume. Between these shapes the volume is interpolated linearly. In the current implementation, due to the limitations of the physics engine, the inertia of the water filling the container is not taken into account when computing dynamic forces.

.. code-block:: xml

    <actuator name="VBS" type="vbs">
        <volume initial="0.5">
            <mesh filename="empty.obj"/>
            <mesh filename="half.obj"/>
            <mesh filename="full.obj"/>
        </volume>
        <origin xyz="0.0 0.0 0.0" rpy="0.0 0.0 0.0"/>
        <link name="Link1"/>
    </actuator>

.. code-block:: cpp

    #include <Stonefish/actuators/VariableBuoyancy.h>

    std::vector<std::string> meshes;
    meshes.push_back(sf::GetDataPath() + "empty.obj");
    meshes.push_back(sf::GetDataPath() + "half.obj");
    meshes.push_back(sf::GetDataPath() + "full.obj");
    robot->AddLinkActuator(std::make_unique<sf::VariableBuoyancy>("VBS", meshes, 0.5), "Link1", sf::I4());

Rudder (control surface)
------------------------

A rudder, or a control surface in general, is an actuated hydrofoil that can be used to change the direction of motion of a floating or underwater vehicle.
The forces generated by this actuator include hydrodynamic lift and drag. The models are based on quadratic approximations with lift and drag coefficients. Moreover, the angle of attack is compared with the stall angle to account for rapid change in forces when the latter is exceeded.

.. code-block:: xml

    <actuator name="Rudder" type="rudder">
        <specs lift_coeff="0.5" drag_coeff="0.1" max_angle="1.0" area="0.05" stall_angle="0.9" max_angular_rate="0.2" inverted="false"/>
        <visual>
            <mesh filename="rudder.obj" scale="1.0"/>
            <material name="Steel"/>
            <look name="Red"/>
            <origin xyz="0.0 0.0 0.0" rpy="0.0 0.0 0.0"/>
        </visual>
        <origin xyz="0.0 0.0 0.0" rpy="0.0 0.0 0.0"/>
        <link name="Link1"/>
    </actuator>

.. code-block:: cpp

    #include <Stonefish/actuators/Rudder.h>

    sf::PhysicsSettings phy;
    phy.mode = sf::PhysicsMode::SUBMERGED;
    phy.collisions = false;
    phy.buoyancy = false;

    std::unique_ptr<sf::Polyhedron> rudderMesh = std::make_unique<sf::Polyhedron>("RudderMesh", phy, sf::GetDataPath() + "rudder.obj", 1.0, sf::I4(), "Steel", "Red");
    std::unique_ptr<sf::Rudder> rudder = std::make_unique<sf::Rudder>("Rudder", std::move(rudderMesh), 0.05, 0.5, 0.1, 0.9, 1.0, false, 0.2);        
    robot->AddLinkActuator(std::move(rudder), "Link1", sf::I4());

Lights
======

The *Stonefish* library delivers high quality, physically based rendering, to enable testing of computer vision algorithms on reallistic synthetic images. Lighting is one of the most important components to be considered. The library implements omnidirectional and spot lights, with physically correct illuminance and attenuation model, and multiple options to specify color. The spot lights are created automatically when the user specifies the cone angle. The color can be defined as black body temperature in Kelvins, RGB triplet or HSV triplet. Lights can be attached to any kind of body, as well as directly to the world frame (like :ref:`vision sensors <vision-sensors>`). 

.. code-block:: xml

    <light name="Omni">
        <specs radius="0.2" illuminance="10000.0"/>
        <color rgb="0.2 0.3 1.0"/>
        <world_transform xyz="1.0 5.0 2.0" rpy="0.0 0.0 0.0"/>
    </light>
    <light name="Spot">
        <specs radius="0.1" cone_angle="30.0" illuminance="2000.0"/>
        <color temperature="5600.0"/>
        <origin xyz="1.0 0.0 0.0" rpy="0.0 0.0 0.0"/>
        <link name="Link1"/>
    </light>

.. code-block:: cpp

    #include <Stonefish/actuators/Light.h>

    std::unique_ptr<sf::Light> omni = std::make_unique<sf::Light>("Omni", 0.2, sf::Color::RGB(0.2, 0.3, 1.0), 10000.0);
    omni->AttachToWorld(sf::Transform(sf::IQ(), sf::Vector3(1.0, 5.0, 2.0)));
    AddActuator(std::move(omni));
    robot->AddLinkActuator(std::make_unique<sf::Light>("Spot", 0.1, 30.0, sf::Color::BlackBody(5600.0), 2000.0),
        "Link1", sf::Transform(sf::IQ(), sf::Vector3(1.0, 0.0, 0.0)));