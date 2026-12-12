#include <iostream>
#include <cmath>
#include <vector>
#include <cassert>
#include <string>
#include "Audio_io.h"
#include "audioFunctions.h"
#include <sndfile.h>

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
	std::vector<double> buffer; //main input buffer

	if (!loadWav(inputFilePath, buffer, fileInfo))
	{
		std::cout << "Failed to load file, Exiting." << "\n";
		return 1;
	}
	
	if (fileInfo.channels < 1 || fileInfo.channels > 2) //Checking if the input file has more than 2 channels
	{
		std::cout << "Error: Unsupported number of channels. Only mono and stereo files are supported currently." << "\n";
		return 1;
	}

	//Variables declared and asked for
	double gComb{ };
	std::cout << "Enter the feedback gain coefficient for the comb filter (between 0 and 1): " << "\n";
	std::cin >> gComb;
	while (gComb < 0.0 || gComb >= 1.0) //Will ask for the gain again if the user enters a value outside of the range 0 to 1
	{
		std::cout << "Error: The gain must be between 0 and 1 for stability." << "\n";
		std::cout << "Enter the feedback gain coefficient for the comb filter (between 0 and 1): " << "\n";
		std::cin >> gComb;
	}


	double gAllPass{ };
	std::cout << "Enter the feedback gain coefficient for the allpass filter (between 0 and 1): " << "\n";
	std::cin >> gAllPass;
	while (gAllPass < 0.0 || gAllPass >= 1.0) //Will ask for the gain again if the user enters a value outside of the range 0 to 1
	{
		std::cout << "Error: The gain must be between 0 and 1 for stability." << "\n";
		std::cout << "Enter the feedback gain coefficient for the allpass filter (between 0 and 1): " << "\n";
		std::cin >> gAllPass;
	}


	double mixValue{ };
	std::cout << "Enter the mix value for the Dry/Wet mix (between 0 and 1): " << "\n";
	std::cin >> mixValue;
	while (mixValue < 0.0 || mixValue > 1.0) //Will ask for the mix value again if the user enters a value outside of the range 0 to 1
	{
		std::cout << "Error: The mix value must be between 0 and 1." << "\n";
		std::cout << "Enter the mix value for the Dry/Wet mix (between 0 and 1): " << "\n";
		std::cin >> mixValue;
	}

	double padValue{ }; // Adding a pad in dB for reducing the signal levels
	std::cout << "Enter pad Value in dB (eg: 6.0): " << "\n";
	std::cin >> padValue;
	double padGain = pow(10.0, - padValue / 20.0);

	std::vector <double> finalOutputBuffer; // Final Output buffer to hold the processed audio samples

	//IF THE AUDIO FILE IS MONO
	if (fileInfo.channels == 1) //If the input file is mono, process it as mono
	{
		//for mono
		std::vector <double> dryBuffer = buffer; //Creating a copy of the buffer for the dry signal to be used later in the mix

		schroederReverb reverb{};
		initReverb(reverb, fileInfo.samplerate); //Initialize the reverb structure with the appropriate delay lines for comb and allpass filters based on the sample rate)

		//MONO: Add n seconds of silence to the end of the buffers as set in the constexpr variable tailMs.
		buffer.resize(buffer.size() + silenceLengthSamples(fileInfo.samplerate), 0.0);

		for (size_t i = 0; i < buffer.size(); ++i)
		{
			double wetSample{ processReverb(reverb, buffer[i], gComb, gAllPass, padGain) }; // Process the reverb for each sample in the buffer
			double drySample{}; // Variable to hold the dry sample value
			if (i >= dryBuffer.size()) // Check if the current index exceeds the size of the dry buffer
			{
				drySample = 0.0; // If it does, set the dry sample to 0.0 (silence)
			}
			else
			{
				drySample = dryBuffer[i]; // Otherwise, retrieve the dry sample from the dry buffer
			}
			double mixedSignal = ((1 - mixValue) * drySample) + (wetSample * mixValue); //Implementing the y[n] = (1 - m)x[n] + mr[n] formula
			buffer[i] = mixedSignal; // Store the final output back into the buffer

	
		}

		finalOutputBuffer = buffer;
	}

	//IF THE AUDIO FILE IS STEREO
	else if (fileInfo.channels == 2) //If the input file is stereo, process it as stereo
	{
		size_t numframes = buffer.size() / fileInfo.channels; // Calculate the number of frames based on the buffer size and number of channels

		schroederReverb leftReverb{}; //Declaring a struct for left channel reverb
		schroederReverb rightReverb{}; //Declaring a struct for right channel reverb
		initReverb(leftReverb, fileInfo.samplerate); //Init left channel reverb
		initReverb(rightReverb, fileInfo.samplerate); //Init right channel reverb

		std::vector<double> leftchannel(numframes); // Create a vector to hold the left channel samples
		std::vector<double> rightchannel(numframes); // Create a vector to hold the right channel samples		

		//Extracting the samples from the main buffer
		for (size_t i = 0; i < numframes; ++i)
		{
			leftchannel[i] = buffer[i * fileInfo.channels]; // Extract the left channel samples from the interleaved buffer
			rightchannel[i] = buffer[(i * fileInfo.channels) + 1]; // Extract the right channel samples from the interleaved buffer
		}

		//Writing these to a copy for dry signal
		std::vector <double> leftDryBuffer = leftchannel; //Creating a copy of the left channel buffer for the dry signal to be used later in the mix
		std::vector <double> rightDryBuffer = rightchannel; //Creating a copy of the right channel buffer for the dry signal to be used later in the mix

		//STEREO: Add n seconds of silence to the end of the buffers as set in the constexpr variable tailMs.
		leftchannel.resize(leftchannel.size() + silenceLengthSamples(fileInfo.samplerate), 0.0);
		rightchannel.resize(rightchannel.size() + silenceLengthSamples(fileInfo.samplerate), 0.0);

		std::vector <double> interleavedBuffer(leftchannel.size() + rightchannel.size()); // Create a new buffer to hold the interleaved samples


		for (size_t i = 0; i < leftchannel.size(); ++i)
		{
			double wetSample{ processReverb(leftReverb, leftchannel[i], gComb, gAllPass, padGain) }; // Process the reverb for each sample in the buffer

			double drySample{}; // Variable to hold the dry sample value
			if (i >= leftDryBuffer.size()) // Check if the current index exceeds the size of the dry buffer
			{
				drySample = 0.0; // If it does, set the dry sample to 0.0 (silence)
			}
			else
			{
				drySample = leftDryBuffer[i]; // Otherwise, retrieve the dry sample from the dry buffer
			}

			double mixedSignal = ((1 - mixValue) * drySample) + (wetSample * mixValue); //Implementing the y[n] = (1 - m)x[n] + mr[n] formula
			leftchannel[i] = mixedSignal; // Store the final output back into the buffer
		}


		for (size_t i = 0; i < rightchannel.size(); ++i)
		{
			double wetSample{ processReverb(rightReverb, rightchannel[i], gComb, gAllPass, padGain) }; // Process the reverb for each sample in the buffer

			double drySample{}; // Variable to hold the dry sample value
			if (i >= rightDryBuffer.size()) // Check if the current index exceeds the size of the dry buffer
			{
				drySample = 0.0; // If it does, set the dry sample to 0.0 (silence)
			}
			else
			{
				drySample = rightDryBuffer[i]; // Otherwise, retrieve the dry sample from the dry buffer
			}

			double mixedSignal = ((1 - mixValue) * drySample) + (wetSample * mixValue); //Implementing the y[n] = (1 - m)x[n] + mr[n] formula
			rightchannel[i] = mixedSignal; // Store the final output back into the buffer
		}

		for (size_t i = 0; i < leftchannel.size(); ++i)
		{
			interleavedBuffer[i * 2] = leftchannel[i]; // Interleave the left channel samples
			interleavedBuffer[(i * 2) + 1] = rightchannel[i]; // Interleave the right channel samples
		}

		finalOutputBuffer = interleavedBuffer; // Assign the interleaved buffer to the final output buffer
	}


	// Save output WAV
	if (!saveWav(outputFilePath, finalOutputBuffer, fileInfo))
	{
		std::cout << "Failed to save file.\n";
		return 1;
	}


	return 0;
}

