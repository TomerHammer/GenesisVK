#pragma once

#include <vector>
#include <stdexcept>
#include <fstream>
#include <filesystem>

// Load validation layers from configuration sources
inline std::vector<const char*> loadLayersFromConfiguration() {
	return {};
}

// Read the contents of a file into a vector of chars in one go.
static std::vector<char> readFile(const std::filesystem::path& filename)
{
	std::ifstream file(filename, std::ios::ate | std::ios::binary);
	if (!file.is_open()) {
		throw std::runtime_error("Failed to open file: " + filename.string());
	}

	std::vector<char> buffer(file.tellg());
	file.seekg(0, std::ios::beg);
	file.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
	file.close();
	return buffer;
}
