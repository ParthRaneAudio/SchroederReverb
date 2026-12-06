#ifndef AUDIO_IO_H
#define AUDIO_IO_H

#include <string>
#include <vector>
#include <sndfile.h>

bool loadWav(const std::string& filePath, std::vector<double>& buffer, SF_INFO& fileInfo);
bool saveWav(const std::string& filePath, std::vector<double>& buffer, SF_INFO& fileInfo);

#endif // AUDIO_IO_H