#pragma once

#include <string>
#include <chrono>
#include <nlohmann/json.hpp>

/**
 * @brief Singleton configuration class for the web scraper
 *
 * Manages all configuration parameters for the parallel web scraper,
 * including HTTP settings, concurrency parameters, and file paths.
 * Uses the singleton pattern to ensure consistent configuration across the application.
 */
class Config
{
public:
    /**
     * @brief Gets the singleton instance of Config
     * @return Reference to the single Config instance
     */
    static Config &getInstance();

    /**
     * @brief Initializes configuration from file or creates default
     * @param filename Path to the configuration file
     * @throws std::runtime_error if config file needs to be created and edited
     */
    void initialize(const std::string &filename);

    /**
     * @brief Prints current configuration to console
     */
    void print() const;

    /**
     * @brief Saves current configuration to file
     * @param filename Path where to save the configuration
     */
    void saveToFile(const std::string &filename) const;

    /**
     * @brief Loads configuration from JSON object
     * @param j JSON object containing configuration data
     */
    void fromJson(const nlohmann::json &j);

    // Configuration parameters
    std::string inputFile = "data/urls.txt";            ///< Input file containing URLs to scrape
    std::string baseUrl = "https://books.toscrape.com"; ///< Base URL for the target website
    std::string outputFile = "data/results.json";       ///< Output file for scraped results
    int maxRetries = 2;                                 ///< Maximum number of retry attempts for failed requests
    std::chrono::milliseconds timeout{15000};           ///< HTTP request timeout
    std::chrono::milliseconds retryDelay{500};          ///< Delay between retry attempts
    int maxConcurrency = 0;                             ///< Maximum concurrent threads (0 = auto)
    bool autoDiscoverUrls = true;                       ///< Whether to automatically discover catalog URLs

private:
    /**
     * @brief Private constructor for singleton pattern
     */
    Config() = default;

    // Prevent copying and moving
    Config(const Config &) = delete;
    Config &operator=(const Config &) = delete;
    Config(Config &&) = delete;
    Config &operator=(Config &&) = delete;
};