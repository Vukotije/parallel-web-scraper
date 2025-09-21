#pragma once
#include <string>
#include <tbb/concurrent_vector.h>

/**
 * @brief File and string utility functions
 *
 * Provides utility functions for file operations and string manipulation
 * commonly used throughout the web scraper application.
 */
namespace FileUtil
{
	/**
	 * @brief Loads URLs from a text file into a concurrent vector
	 * @param filename Path to the text file containing URLs (one per line)
	 * @return Concurrent vector containing all loaded URLs
	 */
	tbb::concurrent_vector<std::string> loadURLsFromFile(const std::string &filename);

	/**
	 * @brief Removes leading and trailing whitespace from a string
	 * @param s String to trim (modified in place)
	 */
	void trim(std::string &s);
}
