#include "sensors/temperature.h"
#include "comfort_engine.h"
#include <math.h>
#include <algorithm>

ComfortContribution comfort;

// calculating discomfort percentage contribution of sensor being outside of its acceptable comfort range
float calculateRawSensoryContribution(float currentValue, float lowThreshold, float highThreshold) {
    float rawContribution = 0.0f;
    float middleThreshold = (lowThreshold + highThreshold) / 2.0f;
    if (currentValue < lowThreshold) {
        rawContribution = abs(lowThreshold - currentValue) / middleThreshold * 100.0f;
    }
    else if (currentValue > highThreshold) {
        rawContribution = abs(currentValue - highThreshold) / middleThreshold * 100.0f;
    }
    rawContribution = std::clamp(rawContribution, 0.0f, 100.0f); // clamping the contribution to be within 0-100% range
    return rawContribution;
}

// applying trend and spike calculations to better reflect changing environmental conditions  
float calculateSensoryContribution(float currentValue, float lowThreshold, float highThreshold, Trend trend, bool spikeDetected) {
    float sensoryContribution = 0.0f; 
    // if value is moving in direction of trend and is not within thresholds trend lowers overall comfort 
    if (currentValue < lowThreshold) {
        sensoryContribution = calculateRawSensoryContribution(currentValue, lowThreshold, highThreshold);
        if (trend == DECREASING) {
            sensoryContribution += TREND_CONTRIBUTION; 
        }
    } else if (currentValue > highThreshold) {
         sensoryContribution = calculateRawSensoryContribution(currentValue, lowThreshold, highThreshold);
         if (trend == INCREASING) {
            sensoryContribution += TREND_CONTRIBUTION;
         }
    }
    // decreasing comfort when spike is detected to make spike noticable 
    if (spikeDetected) {
        sensoryContribution += SPIKE_CONTRIBUTION; 
    }
    sensoryContribution = std::clamp(sensoryContribution, 0.0f, 100.0f); // clamping the contribution to be within 0-100% range
    return sensoryContribution;
}

// calculating overall comfort score to give numerical comfort overview 
float calculateOverallComfortScore(float lightContribution, float soundContribution, float temperatureContribution) {
    float overallComfortScore = 100.0f;
    // if the temperature sensor is not connected then only light and sound are considered 
    if (!temperatureConnected) {
        overallComfortScore -= (lightContribution + soundContribution); 
    }
    else {
        overallComfortScore -= (lightContribution + soundContribution + temperatureContribution);
    }
    overallComfortScore = std::clamp(overallComfortScore, 0.0f, 100.0f); // keeping comfort within logical limits 
    return overallComfortScore;
}

// assigning comfort level depending on contribution value
ComfortLevel sensoryComfortLevel(float contribution) {
    if (contribution < GOOD_COMFORT_THRESHOLD) {
        return GOOD;
    } else if (contribution < MODERATE_COMFORT_THRESHOLD) {
        return MODERATE;
    } else if (contribution < POOR_COMFORT_THRESHOLD) {
        return POOR;
    } else {
        return SEVERE;
    }
}

// turns enums into strings so they can be displayed on the dashboard 
std::string comfortLevelToString(ComfortLevel level) {
    switch (level) {
        case GOOD:
            return "Good";
        case MODERATE:
            return "Moderate";
        case POOR:
            return "Poor";
        case SEVERE:
            return "Severe";
        default:
            return "Unknown";
    }
}

// returns user recommendations depending on comfort levels
std::string recommendation(ComfortLevel lightLevel, ComfortLevel soundLevel, ComfortLevel temperatureLevel) {
    std::string recommendation = "";
    if ((lightLevel == POOR || lightLevel == SEVERE)) {
        recommendation += "Adjust environmental brightness. ";
    }
    if ((soundLevel == POOR || soundLevel == SEVERE)) {
        recommendation += "Reduce environmental noise level. ";
    }
    if ((temperatureLevel == POOR || temperatureLevel == SEVERE)) {
        recommendation += "Adjust environmental temperature. ";
    }
    if (recommendation.empty() && (lightLevel == MODERATE || soundLevel == MODERATE || temperatureLevel == MODERATE)) {
        recommendation += "Monitor environmental conditions. ";
    }
    if (recommendation.empty()) {
        recommendation += "Environmental conditions are within acceptable limits. ";
    }
    return recommendation;
}

//  recalculate comfort percentages, levels, and dashboard recommendations using latest processed sensor data
void updateComfortContribution(SensorData light, SensorData sound, SensorData temperature) {
    comfort.lightContribution = calculateSensoryContribution(light.currentValue, LOW_LIGHT_THRESHOLD, HIGH_LIGHT_THRESHOLD, light.trend, light.spikeDetected);
    comfort.soundContribution = calculateSensoryContribution(sound.currentValue, LOW_SOUND_THRESHOLD, HIGH_SOUND_THRESHOLD, sound.trend, sound.spikeDetected);
    comfort.temperatureContribution = calculateSensoryContribution(temperature.currentValue, LOW_TEMPERATURE_THRESHOLD, HIGH_TEMPERATURE_THRESHOLD, temperature.trend, temperature.spikeDetected);
    comfort.overallComfortScore = calculateOverallComfortScore(comfort.lightContribution, comfort.soundContribution, comfort.temperatureContribution);
    
    comfort.lightLevel = sensoryComfortLevel(comfort.lightContribution);
    comfort.soundLevel = sensoryComfortLevel(comfort.soundContribution);
    comfort.temperatureLevel = sensoryComfortLevel(comfort.temperatureContribution);
    comfort.overallComfortLevel = sensoryComfortLevel(100.0f - comfort.overallComfortScore);
    comfort.recommendation = recommendation(comfort.lightLevel, comfort.soundLevel, comfort.temperatureLevel);
}