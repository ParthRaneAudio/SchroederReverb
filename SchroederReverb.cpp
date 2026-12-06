

#include <iostream>
#include <cmath>
#include <vector>
#include <cassert>
#include <string>
#include "Audio_io.h"
#include <sndfile.h>

constexpr double tailMs {2000.0}; //Tail length in milliseconds

struct delayLine //Struct to hold the delay line parameters
{
	int lengthSamples{};
	std::vector<double> buffer{};
	int position{};
};

void initDelay(delayLine& delay, int lengthSamples)
{ 
	assert(lengthSamples > 0);
	delay.lengthSamples = lengthSamples;
	delay.buffer.assign(lengthSamples, 0.0);
	delay.position = 0;
}


double processDelay(delayLine& delay, double sample) //This function reads the old sample first, then overwrites it.
{
	double output = delay.buffer[delay.position];
	delay.buffer[delay.position] = sample;
	delay.position = (delay.position + 1) % delay.lengthSamples;

	return output;

}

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
	
	double delayed = delay.buffer[delay.position]; //Read the old sample first
	delay.buffer[delay.position] = sample + (g * delayed); //Overwrite the old sample with the new sample plus the feedback
	double output = delayed - (g * delay.buffer[delay.position]); // Calculate the output sample for the allpass filter
	delay.position = (delay.position + 1) % delay.lengthSamples; // Increment the position in the delay line
	return output;
}

int msToSamples(double ms, int samplerate)
{
	return static_cast<int>(std::round((ms / 1000.0) * samplerate));
}

int silenceLengthSamples(int samplerate) //Adding silence to the buffer
{
	return static_cast<int>(std::round((tailMs / 1000.0) * samplerate));
}
int main()
{

	//Asking the user for input and output file paths
	std::string inputFilePath; // User input for the audio file path
	std::cout << "Enter the path to the audio file: " << "\n";
	std::getline(std::cin >> std::ws, inputFilePath);

	std::string outputFilePath; // User input for the output audio file path
	std::cout << "Enter the path for the output audio file: " << "\n";
	std::getline(std::cin >> std::ws, outputFilePath);

	//Loading WAV file
	SF_INFO fileInfo{};
	std::vector<double> buffer;

	if (!loadWav(inputFilePath, buffer, fileInfo))
	{
		std::cout << "Failed to load file, Exiting." << "\n";
		return 1;
	}

	std::vector<double> dryBuffer = buffer; //Creating a copy of the audio buffer for the dry signal to be used later in the mix

	//Variables declared and asked for
	double gComb{ };
	std::cout << "Enter the feedback gain coefficient for the comb filter (between 0 and 1): " << "\n";
	std::cin >> gComb;
	assert(gComb >= 0.0 && gComb < 1.0); //The gain must be between 0 and 1 for stability

	double gAllPass{ };
	std::cout << "Enter the feedback gain coefficient for the allpass filter (between 0 and 1): " << "\n";
	std::cin >> gAllPass;
	assert(gAllPass >= 0.0 && gAllPass < 1.0); //The gain must be between 0 and 1 for stability

	double mixValue{ };
	std::cout << "Enter the mix value for the Dry/Wet mix (between 0 and 1): " << "\n";
	std::cin >> mixValue;

	double padValue{ }; // Adding a pad in dB for reducing the signal levels
	std::cout << "Enter pad Value in dB" << "\n";
	std::cin >> padValue;
	double padGain = pow(10.0, - padValue / 20.0);

	delayLine comb1 {};//for comb filter
	delayLine comb2 {};//for comb filter
	delayLine allpass1{};//for allpass filter 

	buffer.resize(buffer.size() + silenceLengthSamples(fileInfo.samplerate), 0.0); // Add 2 seconds of silence to the end of the buffer

	//Second Param is the length of the delay line in samples (N)
	initDelay(comb1, msToSamples(30, fileInfo.samplerate)); //for comb filter: Change the first param to set Delay time in ms
	initDelay(comb2, msToSamples(37, fileInfo.samplerate)); //for comb filter: Change the first param to set Delay time in ms
	initDelay(allpass1, msToSamples(5, fileInfo.samplerate)); //for allpass filter: Change the first param to set time in ms

	for (size_t i = 0; i < buffer.size(); ++i)
	{

		double outputComb1 = processComb(comb1, buffer[i], gComb);
		double outputComb2 = processComb(comb2, buffer[i], gComb);
		double outputCombined = (outputComb1 + outputComb2) * padGain;
		double outputAllPass = processAllPass(allpass1, outputCombined, gAllPass);

		double drySample{};
		if (i >= dryBuffer.size())
		{
			drySample = 0.0;
		}
		else
		{
			drySample = dryBuffer[i];
		}

		double mixedSignal = ((1 - mixValue) * drySample) + (outputAllPass * mixValue); //Implementing the y[n] = (1 - m)x[n] + mr[n] formula
		buffer[i] = mixedSignal; // Store the final output back into the buffer


	}

	// Save output WAV
	if (!saveWav(outputFilePath, buffer, fileInfo))
	{
		std::cout << "Failed to save file.\n";
		return 1;
	}

	return 0;
}

