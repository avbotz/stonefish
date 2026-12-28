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
//  ScalarSensor.cpp
//  Stonefish
//
//  Created by Patryk Cieslak on 1/4/13.
//  Copyright (c) 2013-2026 Patryk Cieslak. All rights reserved.
//

#include "sensors/ScalarSensor.h"

#include "core/SimulationApp.h"
#include "core/SimulationManager.h"
#include "sensors/Sample.h"
#include <algorithm>
#include <random>

namespace sf
{

ScalarSensor::ScalarSensor(std::string_view uniqueName, Scalar frequency, long int historyLength) 
    : Sensor(uniqueName, frequency), sampleCount_(0), historyLen_(historyLength), latency_(0), latencyJitter_(0),
      lastSampleTime_(-1), immediate_(false), delivered_(false)
{
}

void ScalarSensor::SetBias(QuantityType type, Scalar initialStdDev, Scalar randomWalk, Scalar correlationTime)
{
    for(size_t i=0; i<channels_.size(); ++i)
        if(channels_[i].type == type)
            SetChannelBias(i, initialStdDev, randomWalk, correlationTime);
}

void ScalarSensor::SetChannelBias(size_t channel, Scalar initialStdDev, Scalar randomWalk, Scalar correlationTime)
{
    if(channel >= channels_.size())
        return;
    channels_[channel].biasStdDev = btMax(initialStdDev, Scalar(0));
    channels_[channel].biasWalk = btMax(randomWalk, Scalar(0));
    channels_[channel].biasCorrelationTime = btMax(correlationTime, Scalar(0));
    channels_[channel].bias = channels_[channel].biasStdDev > Scalar(0) ?
        std::normal_distribution<Scalar>(Scalar(0), channels_[channel].biasStdDev)(randomGenerator) : Scalar(0);
}

void ScalarSensor::SetResolution(QuantityType type, Scalar resolution)
{
    for(size_t i=0; i<channels_.size(); ++i)
        if(channels_[i].type == type)
            SetChannelResolution(i, resolution);
}

void ScalarSensor::SetChannelResolution(size_t channel, Scalar resolution)
{
    if(channel < channels_.size())
        channels_[channel].resolution = btMax(resolution, Scalar(0));
}

void ScalarSensor::SetScaleError(QuantityType type, Scalar error)
{
    for(size_t i=0; i<channels_.size(); ++i)
        if(channels_[i].type == type)
            SetChannelScaleError(i, error);
}

void ScalarSensor::SetChannelScaleError(size_t channel, Scalar error)
{
    if(channel < channels_.size())
        channels_[channel].scaleError = error;
}

void ScalarSensor::SetLatency(Scalar latency, Scalar jitterStdDev)
{
    latency_ = btMax(latency, Scalar(0));
    latencyJitter_ = btMax(jitterStdDev, Scalar(0));
}

void ScalarSensor::AddDropouts(Scalar rate, Scalar duration, bool exponential)
{
    if(rate > Scalar(0))
        dropouts_.push_back({rate, btMax(duration, Scalar(0)), exponential, Scalar(-1)});
}

Scalar ScalarSensor::GetLatency() const
{
    return latency_;
}

bool ScalarSensor::IsInDropout() const
{
    Scalar now = SimulationApp::GetApp()->GetSimulationManager()->GetSimulationTime();
    return std::any_of(dropouts_.begin(), dropouts_.end(), [now](const Dropouts& d){ return now < d.end; });
}

const Sample& ScalarSensor::GetLastSample() const
{
    if(history_.size() > 0)
        return *history_.back();
    else
        throw std::runtime_error("Sensor '" + GetName() + "' has no measurement history");
}

std::unique_ptr<std::vector<Sample>> ScalarSensor::GetHistory()
{
    SDL_LockMutex(updateMutex_);
    
    std::unique_ptr<std::vector<Sample>> historyCopy = std::make_unique<std::vector<Sample>>();
    for(size_t i=0; i<history_.size(); ++i)
        historyCopy->push_back(*history_[i]);
    
    SDL_UnlockMutex(updateMutex_);
    
    return historyCopy;
}

size_t ScalarSensor::GetNumOfChannels() const
{
    return channels_.size();
}

Scalar ScalarSensor::GetValue(size_t index, size_t channel) const
{
    if(index < history_.size() && channel < channels_.size())
        return history_[index]->GetValue(channel);
    else
        return Scalar(0);
}

Scalar ScalarSensor::GetLastValue(size_t channel) const
{
    return GetValue(history_.size() - 1, channel);
}

SensorChannel ScalarSensor::GetSensorChannelDescription(size_t channel) const
{
    if(channel < channels_.size())
        return channels_[channel];
    else
        return SensorChannel("Invalid", QuantityType::INVALID);
}

void ScalarSensor::Reset()
{
    ClearHistory();
    pending_.clear();
    for(Dropouts& d : dropouts_)
        d.end = Scalar(-1);
    lastSampleTime_ = Scalar(-1);
    for(size_t i=0; i<channels_.size(); ++i) //New constant part of the bias (turn-on bias)
        channels_[i].bias = channels_[i].biasStdDev > Scalar(0) ?
            std::normal_distribution<Scalar>(Scalar(0), channels_[i].biasStdDev)(randomGenerator) : Scalar(0);
    immediate_ = true; //The initial measurement is always available
    Sensor::Reset();
    immediate_ = false;
}

bool ScalarSensor::IsLost(Scalar now, Scalar dt)
{
    bool lost = false;
    for(Dropouts& d : dropouts_)
    {
        if(now >= d.end && dt > Scalar(0)
           && std::uniform_real_distribution<Scalar>(Scalar(0), Scalar(1))(randomGenerator) < Scalar(1) - btExp(-d.rate * dt))
        {
            Scalar duration = d.exponential && d.duration > Scalar(0) ?
                std::exponential_distribution<Scalar>(Scalar(1)/d.duration)(randomGenerator) : d.duration;
            d.end = now + duration + Scalar(1e-9);
        }
        lost = lost || now < d.end;
    }
    return lost;
}

void ScalarSensor::AddSampleToHistory(std::unique_ptr<Sample> sample)
{
    Scalar now = SimulationApp::GetApp()->GetSimulationManager()->GetSimulationTime();
    Scalar dt = lastSampleTime_ >= Scalar(0) ? btMax(now - lastSampleTime_, Scalar(0)) : Scalar(0);
    lastSampleTime_ = now;

    for(size_t i=0; i<sample->GetNumOfDimensions(); ++i)
    {
        Scalar* data = sample->GetDataPointer();
        SensorChannel& ch = channels_[i];

        //Update the varying part of the bias (random walk or first-order Gauss-Markov process)
        if(ch.biasWalk > Scalar(0) && dt > Scalar(0))
        {
            if(ch.biasCorrelationTime > Scalar(0))
                ch.bias *= btExp(-dt/ch.biasCorrelationTime);
            ch.bias += std::normal_distribution<Scalar>(Scalar(0), ch.biasWalk * btSqrt(dt))(randomGenerator);
        }
        
        //Add scale error, bias and noise
        if(data[i] < ch.rangeMax && data[i] > ch.rangeMin)
        {
            data[i] += ch.scaleError * data[i] + ch.bias;
            if(ch.stdDev > Scalar(0))
                data[i] += ch.noise(randomGenerator);
        }
    
        //Limit readings
        if(data[i] > ch.rangeMax)
            data[i] = ch.rangeMax;
        else if(data[i] < ch.rangeMin)
            data[i] = ch.rangeMin;

        //Quantize
        if(ch.resolution > Scalar(0))
            data[i] = std::round(data[i]/ch.resolution) * ch.resolution;
    }

    if(immediate_)
    {
        DeliverSample(std::move(sample));
        return;
    }

    if(IsLost(now, dt))
        return;

    //Latency: the measurement becomes available later
    if(latency_ > Scalar(0) || latencyJitter_ > Scalar(0))
    {
        Scalar delay = latency_;
        if(latencyJitter_ > Scalar(0))
            delay = btMax(delay + std::normal_distribution<Scalar>(Scalar(0), latencyJitter_)(randomGenerator), Scalar(0));
        Scalar release = now + delay;
        if(!pending_.empty()) //Measurements become available in order
            release = btMax(release, pending_.back().first);
        pending_.emplace_back(release, std::move(sample));
    }
    else
        DeliverSample(std::move(sample));
}

void ScalarSensor::DeliverSample(std::unique_ptr<Sample> sample)
{
    if(historyLen_ < 0 && history_.size() > 0) //No history
    {
        history_.pop_front();
    }
    else if(historyLen_ > 0 && (int)history_.size() == historyLen_) //Specified history length
    {
        history_.pop_front();
    }
    //else == 0 --> unlimited history
    
    sample->SetId(sampleCount_);
    ++sampleCount_;
    history_.push_back(std::move(sample));
    delivered_ = true;
}

bool ScalarSensor::PostUpdate(Scalar dt, bool measured)
{
    //Release the measurements that became available (compared with half a step of margin to avoid rounding problems)
    if(!pending_.empty())
    {
        Scalar now = SimulationApp::GetApp()->GetSimulationManager()->GetSimulationTime() + Scalar(0.5) * dt;
        while(!pending_.empty() && pending_.front().first <= now)
        {
            DeliverSample(std::move(pending_.front().second));
            pending_.pop_front();
        }
    }
    bool delivered = delivered_;
    delivered_ = false;
    return delivered;
}

void ScalarSensor::ClearHistory()
{
    history_.clear();
}

void ScalarSensor::SaveMeasurementsToTextFile(std::string_view path, bool includeTime, size_t fixedPrecision)
{
    if(history_.size() == 0)
        return;
    
    cInfo("Saving %s measurements to: %s", GetName().c_str(), std::string(path).c_str());
    
    FILE* fp = fopen(std::string(path).c_str(), "wt");
    if(fp == NULL)
    {
        cError("File could not be opened!");
        return;
    }
    
    //Write header
    fprintf(fp, "#Measurements from %s\n", GetName().c_str());
    fprintf(fp, "#Number of channels: %ld\n", channels_.size());
    fprintf(fp, "#Number of samples: %ld\n", history_.size());
    if(freq_ <= Scalar(0.))
        fprintf(fp, "#Frequency: %1.3lf Hz\n", SimulationApp::GetApp()->GetSimulationManager()->GetStepsPerSecond());
    else
        fprintf(fp, "#Frequency: %1.3lf Hz\n", freq_);
    fprintf(fp, "#Unit system: SI\n\n");
    
    //Write data header
    if(includeTime)
        fprintf(fp, "#Time\t");
    else
        fprintf(fp, "#");
    
    for(size_t i = 0; i < channels_.size(); i++)
    {
        fprintf(fp, "%s", channels_[i].name.c_str());
        
        if(i < channels_.size() - 1)
            fprintf(fp, "\t");
        else
            fprintf(fp, "\n");
    }
    
    //Write data
    std::string format = "%1." + std::to_string(fixedPrecision) + "lf";
    
    for(size_t i = 0; i < history_.size(); i++)
    {
        if(includeTime)
        {
            fprintf(fp, format.c_str(), history_[i]->GetTimestamp());
            fprintf(fp, "\t");
        }
        
        for(size_t h = 0; h < channels_.size(); h++)
        {
            Scalar v = history_[i]->GetValue(h);
            
            fprintf(fp, format.c_str(), v);
            
            if(h < channels_.size() - 1)
                fprintf(fp, "\t");
            else
                fprintf(fp, "\n");
        }
    }
    
    fclose(fp);
}

}
