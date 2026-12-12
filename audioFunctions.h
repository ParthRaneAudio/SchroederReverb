#ifndef AUDIO_FUNCTIONS_H
#define AUDIO_FUNCTIONS_H

#include <iostream>
#include <cmath>
#include <string>
#include <vector>
#include <sndfile.h>
#include "Audio_io.h"
#include <cstddef>

//Structs to hold the delay times for the comb and allpass filters, as well as the delay line parameters and the Schroeder reverb parameters
struct combTimesMs //Struct to hold the delay times for the comb filters
{
	std::vector<double> delays{ 29.7, 37.1, 41.1, 43.7 };
};

struct allPassTimesMs //Struct to hold the delay times for the allpass filters
{
	std::vector<double> delays{ 5.0, 1.7 };
};

struct delayLine //Struct to hold the delay line parameters
{
	int lengthSamples{};
	std::vector<double> buffer{};
	int position{};
};

struct schroederReverb //Struct to hold the parameters for the Schroeder reverb
{
	std::vector<delayLine> combs{};
	std::vector<delayLine> allpasses{};
};

//Forward declarations of functions:
int msToSamples(double ms, int samplerate);
int silenceLengthSamples(int samplerate);
void initDelay(delayLine& delay, int lengthSamples);
void initReverb(schroederReverb& reverb, int samplerate);
double processComb(delayLine& delay, double sample, double g);
double processAllPass(delayLine& delay, double sample, double g);
double processReverb(schroederReverb& reverb, double sample, double gComb, double gAllPass, double padGain);

#endif //AUDIO_FUNCTIONS_H

