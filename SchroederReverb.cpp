

#include <iostream>
#include <cmath>
#include <vector>
#include <cassert>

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

int main()
{
	std::vector<double> impulse = { 1.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0 };
	delayLine p1 {};
	initDelay(p1, 8);

	for (double sample : impulse)
	{
		double output = processDelay(p1, sample); 
		std::cout << output << '\n';
	}

	return 0;
}

/*std::vector<double> returnImpulse{};
returnImpulse = testSignal();
for (int i = 0; i < 10; i ++)
{
	std::cout << "Impulse response at sample " << i << ": " << returnImpulse[i] << "\n";
}


return 0;*/
