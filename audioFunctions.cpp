#include <iostream>
#include <cmath>
#include <string>
#include <vector>
#include <sndfile.h>
#include "Audio_io.h"
#include "audioFunctions.h"
#include <cstddef>
#include <cassert>

constexpr double tailMs{ 4000.0 }; //Tail length in milliseconds

int msToSamples(double ms, int samplerate) // This function converts milliseconds to samples based on the sample rate
{
	return static_cast<int>(std::round((ms / 1000.0) * samplerate));
}

int silenceLengthSamples(int samplerate) //Adding silence to the buffer
{
	return static_cast<int>(std::round((tailMs / 1000.0) * samplerate));
}

void initDelay(delayLine& delay, int lengthSamples) // This function initializes the delay line with the specified length in samples
{
	assert(lengthSamples > 0);
	delay.lengthSamples = lengthSamples;
	delay.buffer.assign(lengthSamples, 0.0);
	delay.position = 0;
}

void initReverb(schroederReverb& reverb, int samplerate) //This function initializes the Schroeder reverb structure with the appropriate delay lines for comb and allpass filters based on the sample rate
{
	combTimesMs delayMs{}; //Creating an instance of the combTimesMs struct to hold the delay times for the comb filters
	allPassTimesMs allPassDelayMs{}; // Creating an instance of the allPassTimesMs struct to hold the delay times for the allpass filters

	reverb.combs.resize(delayMs.delays.size());
	reverb.allpasses.resize(allPassDelayMs.delays.size());

	//Second Param is the length of the delay line in samples (N)
	for (size_t i = 0; i < reverb.combs.size(); ++i)
	{

		initDelay(reverb.combs[i], msToSamples(delayMs.delays[i], samplerate)); //for comb filter: Change the first param to set time in ms
	}

	for (size_t i = 0; i < reverb.allpasses.size(); ++i)
	{
		initDelay(reverb.allpasses[i], msToSamples(allPassDelayMs.delays[i], samplerate)); //for allpass filter: Change the first param to set time in ms
	}


}

/*
double processDelay(delayLine& delay, double sample) //This function reads the old sample first, then overwrites it.
{
	double output = delay.buffer[delay.position];
	delay.buffer[delay.position] = sample;
	delay.position = (delay.position + 1) % delay.lengthSamples;

	return output;

}
*/


double processComb(delayLine& delay, double sample, double g) //This function reads the old sample first, then overwrites it.
{
	assert(g >= 0.0 && g < 1.0); //The gain must be between 0 and 1 for stability
	double delayed = delay.buffer[delay.position];
	double output = sample + (g * delayed);
	delay.buffer[delay.position] = output;
	delay.position = (delay.position + 1) % delay.lengthSamples;

	return output;

}

double processAllPass(delayLine& delay, double sample, double g) //This function reads the old sample first, then overwrites it.
{
	assert(g >= 0.0 && g < 1.0); //The gain must be between 0 and 1 for stability
	double delayed = delay.buffer[delay.position]; //Read the old sample first
	delay.buffer[delay.position] = sample + (g * delayed); //Overwrite the old sample with the new sample plus the feedback
	double output = delayed - (g * delay.buffer[delay.position]); // Calculate the output sample for the allpass filter
	delay.position = (delay.position + 1) % delay.lengthSamples; // Increment the position in the delay line
	return output;
}

double processReverb(schroederReverb& reverb, double sample, double gComb, double gAllPass, double padGain) //This function processes the input sample through the Schroeder reverb structure, applying the comb and allpass filters in series, and returns the final wet sample after processing.
{

	double outputCombFilter{}; // Variable to accumulate the output of the comb filters
	for (size_t i = 0; i < reverb.combs.size(); ++i)
	{
		outputCombFilter += (processComb(reverb.combs[i], sample, gComb)); // Process each comb filter and accumulate the output
	}
	double outputCombFilterScaled = outputCombFilter * padGain; // Apply the pad gain to the combined output of the comb filters


	for (size_t j = 0; j < reverb.allpasses.size(); ++j)
	{
		outputCombFilterScaled = processAllPass(reverb.allpasses[j], outputCombFilterScaled, gAllPass); // Process each allpass filter in series
	}

	double wetSample{ outputCombFilterScaled }; // Stores the final wet sample after processing through comb and allpass filters

	return wetSample; // Return the final wet sample to be mixed with the dry signal
}