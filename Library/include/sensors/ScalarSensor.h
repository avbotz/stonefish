/*    
    This file is a part of Stonefish.

    Stonefish is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    Stonefish is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see <https://www.gnu.org/licenses/>.
*/

//
//  ScalarSensor.h
//  Stonefish
//
//  Created by Patryk Cieślak on 20/11/2018.
//  Copyright (c) 2018-2026 Patryk Cieslak. All rights reserved.
//

#pragma once

#include <deque>
#include "sensors/Sensor.h"
#include "sensors/Sample.h"

namespace sf
{
    //! An enum defining types of scalar sensors.
    enum class ScalarSensorType {ACC, CURRENT, DVL, COMPASS, FT, GPS, GYRO, IMU, INS, MULTIBEAM, 
        ODOM, PRESSURE, PROFILER, ENCODER, TORQUE, POSE, PLUGIN};
    
    //! An enum defining the type of quantity represented by the measurement.
    enum class QuantityType
    {
        UNITLESS,
        LENGTH,
        ANGLE,
        VELOCITY,
        ANGULAR_VELOCITY,
        ACCELERATION,
        FORCE,
        TORQUE,
        CURRENT,
        PRESSURE,
        INVALID
    };
    
    //! A structure desribing a single channel of the sensor.
    struct SensorChannel
    {
        std::string name;
        QuantityType type;
        Scalar stdDev;
        std::normal_distribution<Scalar> noise;
        Scalar rangeMin;
        Scalar rangeMax;
        Scalar biasStdDev; //Standard deviation of the constant bias, drawn when the sensor is reset
        Scalar biasWalk; //Intensity of the random walk of the bias [unit s^-1/2]
        Scalar biasCorrelationTime; //Correlation time of the varying bias [s] (0 for a pure random walk)
        Scalar bias; //Current bias
        Scalar resolution; //Quantization step of the measurement (0 for no quantization)
        Scalar scaleError; //Share of the measured value added to it (0 for a perfect scale)
        
        //! A constructor.
        /*!
         \param name_ a name for the channel
         \param type_ a type of quantity represented by channel data
         */
        SensorChannel(std::string_view name_, QuantityType type_) : name(name_), type(type_), stdDev(0), rangeMin(-BT_LARGE_FLOAT), rangeMax(BT_LARGE_FLOAT),
            biasStdDev(0), biasWalk(0), biasCorrelationTime(0), bias(0), resolution(0), scaleError(0) {}
        
        //! A method used to set standard deviation of the measurement
        /*!
         \param sd the value of the standard deviation
         */
        void SetStdDev(Scalar sd)
        {
            if(sd > Scalar(0))
            {
                stdDev = sd;
                noise = std::normal_distribution<Scalar>(Scalar(0), stdDev);
            }
        }
    };
    
    //! An abstract class representing a scalar sensor.
    class ScalarSensor : public Sensor
    {
    public:
        //! A constructor.
        /*!
         \param uniqueName a name for the sensor
         \param frequency the sampling frequency of the sensor [Hz] (0 if updated every simulation step)
         \param historyLength defines: -1 -> no history, 0 -> unlimited history, >0 -> history with a specified length
         */
        ScalarSensor(std::string_view uniqueName, Scalar frequency, long int historyLength);
        
        //! A destructor.
        virtual ~ScalarSensor() = default;
            
        //! A method resetting the sensor.
        virtual void Reset();
        
        //! A method clearing the history of measurements.
        void ClearHistory();
        
        //! A method used to save the measurements to a text file.
        /*!
         \param path a path to the output file
         \param includeTime a flag specifying if the timestamp should be written
         \param fixedPrecision number of decimal places to write
         */
        void SaveMeasurementsToTextFile(std::string_view path, bool includeTime = true, size_t fixedPrecision = 6);
        
        //! A method returning the number of channels of the sensor.
        size_t GetNumOfChannels() const;
        
        //! A method returning the last sample.
        const Sample& GetLastSample() const;
        
        //! A method returing a pointer to a copy of the history of sensor measurements.
        std::unique_ptr<std::vector<Sample>> GetHistory();
        
        //! A method returning the value of the measurement.
        /*!
         \param index the index of the history
         \param channel the index of the channel
         \return value of the measurement
         */
        Scalar GetValue(size_t index, size_t channel) const;
        
        //! A method returning the last value of the measurement.
        /*!
         \param channel the index of the channel
         \return last value of the measurement
         */
        Scalar GetLastValue(size_t channel) const;
        
        //! A method returning the description of a specified channel.
        /*!
         \param channel the infdex of the channel
         \return a structure discribing the channel
         */
        SensorChannel GetSensorChannelDescription(size_t channel) const;
        
        //! A method used to define the bias of all channels measuring a quantity of a specified type.
        /*!
         The bias is a sum of a constant part, drawn from a normal distribution when the sensor is reset (turn-on bias),
         and a part that varies in time: a random walk or, if a correlation time is defined, a first-order Gauss-Markov process.
         \param type the type of quantity measured by the channels
         \param initialStdDev the standard deviation of the constant part of the bias
         \param randomWalk the intensity of the noise driving the varying part of the bias [unit s^-1/2]
         \param correlationTime the correlation time of the varying part of the bias [s] (0 for a pure random walk)
         */
        void SetBias(QuantityType type, Scalar initialStdDev, Scalar randomWalk = Scalar(0), Scalar correlationTime = Scalar(0));

        //! A method used to define the bias of one channel (see SetBias()).
        /*!
         \param channel the index of the channel
         \param initialStdDev the standard deviation of the constant part of the bias
         \param randomWalk the intensity of the noise driving the varying part of the bias [unit s^-1/2]
         \param correlationTime the correlation time of the varying part of the bias [s] (0 for a pure random walk)
         */
        void SetChannelBias(size_t channel, Scalar initialStdDev, Scalar randomWalk = Scalar(0), Scalar correlationTime = Scalar(0));

        //! A method used to define the resolution (quantization step) of all channels measuring a quantity of a specified type.
        /*!
         \param type the type of quantity measured by the channels
         \param resolution the quantization step of the measurement (0 for no quantization)
         */
        void SetResolution(QuantityType type, Scalar resolution);

        //! A method used to define the resolution (quantization step) of one channel.
        /*!
         \param channel the index of the channel
         \param resolution the quantization step of the measurement (0 for no quantization)
         */
        void SetChannelResolution(size_t channel, Scalar resolution);

        //! A method used to define the scale error of all channels measuring a quantity of a specified type.
        /*!
         \param type the type of quantity measured by the channels
         \param error the share of the measured value which is added to it (0 for a perfect scale)
         */
        void SetScaleError(QuantityType type, Scalar error);

        //! A method used to define the scale error of one channel.
        /*!
         \param channel the index of the channel
         \param error the share of the measured value which is added to it (0 for a perfect scale)
         */
        void SetChannelScaleError(size_t channel, Scalar error);

        //! A method used to define the latency of the sensor: the time between a measurement and the moment it becomes available.
        //! The timestamp of a sample remains the time of the measurement.
        /*!
         \param latency the mean latency [s]
         \param jitterStdDev the standard deviation of the latency [s]
         */
        void SetLatency(Scalar latency, Scalar jitterStdDev = Scalar(0));

        //! A method used to add dropouts to the sensor: periods of time, starting at random, in which no measurements are available.
        /*!
         Dropouts of different causes, each with their own rate and duration, are added one after another and overlap at random.
         \param rate the mean number of dropouts per second, counted from the end of the last one [s^-1]
         \param duration the duration of a dropout [s]
         \param exponential a flag specifying if the duration is the mean of an exponential distribution or that of every dropout
         */
        void AddDropouts(Scalar rate, Scalar duration, bool exponential = true);

        //! A method returning the mean latency of the sensor [s].
        Scalar GetLatency() const;

        //! A method informing if the sensor is in a dropout (no measurements available).
        bool IsInDropout() const;

        //! A method returning the type of scalar sensor.
        virtual ScalarSensorType GetScalarSensorType() const = 0;
        
    protected:
        void AddSampleToHistory(std::unique_ptr<Sample> s);
        bool PostUpdate(Scalar dt, bool measured) override;
        std::deque<std::unique_ptr<Sample>> history_;
        std::vector<SensorChannel> channels_;
        size_t sampleCount_;
        
    private:
        struct Dropouts
        {
            Scalar rate;
            Scalar duration;
            bool exponential;
            Scalar end; //Simulation time at which the current dropout ends
        };

        bool IsLost(Scalar now, Scalar dt);
        void DeliverSample(std::unique_ptr<Sample> s);

        long int historyLen_;
        Scalar latency_;
        Scalar latencyJitter_;
        std::vector<Dropouts> dropouts_;
        Scalar lastSampleTime_; //Simulation time of the last measurement
        bool immediate_; //Samples are delivered immediately (reset of the sensor)
        bool delivered_; //A sample became available in the current update
        std::deque<std::pair<Scalar, std::unique_ptr<Sample>>> pending_; //Samples that are not available yet with their release times
    };
}

