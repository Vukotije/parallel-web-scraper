#include "../include/Config.h"
#include <iostream>
#include <fstream>
#include <filesystem>
#include <iomanip>

using std::cerr;
using std::cout;
using std::endl;
using std::string;
using json = nlohmann::json;

Config &Config::getInstance()
{
    static Config instance;
    return instance;
}

void Config::print() const
{
    cout << "Configuration:" << endl;
    cout << "  Input file: " << inputFile << endl;
    cout << "  Output file: " << outputFile << endl;
    cout << "  Base URL: " << baseUrl << endl;
    cout << "  Max retries: " << maxRetries << endl;
    cout << "  Timeout: " << timeout.count() << "ms" << endl;
    cout << "  Retry delay: " << retryDelay.count() << "ms" << endl;
    cout << "  Max concurrency: " << maxConcurrency << endl;
    cout << "  Auto discover URLs: " << (autoDiscoverUrls ? "Yes" : "No") << endl;
    cout << endl;
}

void Config::initialize(const std::string &filename)
{
    std::ifstream f(filename);
    if (!f.is_open())
    {
        cerr << "Config file not found: " << filename << endl;
        cerr << "Creating default config file..." << endl;
        saveToFile(filename);
        cerr << "Please edit the config file if needed, and run the program again." << endl;
        throw std::runtime_error("Config file created. Please edit and restart.");
    }
    try
    {
        json j;
        f >> j;
        fromJson(j);
        cout << "Configuration successfully loaded from: " << filename << endl
             << endl;
    }
    catch (const json::parse_error &e)
    {
        cerr << "JSON parse error in config file '" << filename << "': " << e.what() << endl;
        cerr << "Using default configuration." << endl;
    }
    catch (const std::exception &e)
    {
        cerr << "Error loading config file '" << filename << "': " << e.what() << endl;
        cerr << "Using default configuration." << endl;
    }
}

void Config::saveToFile(const string &filename) const
{
    try
    {
        std::filesystem::path filePath(filename);
        std::filesystem::path directory = filePath.parent_path();
        if (!directory.empty() && !std::filesystem::exists(directory))
        {
            std::filesystem::create_directories(directory);
        }
        std::ofstream file(filename);
        if (!file.is_open())
        {
            throw std::runtime_error("Could not create config file: " + filename);
        }
        nlohmann::json j = {
            {"inputFile", inputFile},
            {"baseUrl", baseUrl},
            {"outputFile", outputFile},
            {"maxRetries", maxRetries},
            {"timeoutMs", timeout.count()},
            {"retryDelayMs", retryDelay.count()},
            {"maxConcurrency", maxConcurrency},
            {"__comment__maxConcurrency", "0 = auto-detect CPU cores"},
            {"autoDiscoverUrls", autoDiscoverUrls}};
        file << std::setw(2) << j << std::endl;
        file.close();
        cout << "Configuration saved to: " << filename << endl;
    }
    catch (const std::exception &e)
    {
        cerr << "Error saving config file: " << e.what() << endl;
    }
}

void Config::fromJson(const nlohmann::json &j)
{
    if (j.contains("inputFile") && j["inputFile"].is_string() && !j["inputFile"].get<std::string>().empty())
    {
        inputFile = j["inputFile"];
    }
    else
    {
        cerr << "Warning: 'inputFile' is missing or not a string. Using default: " << inputFile << endl;
    }
    if (j.contains("outputFile") && j["outputFile"].is_string())
    {
        outputFile = j["outputFile"];
    }
    else
    {
        cerr << "Warning: 'outputFile' is missing or not a string. Using default: " << outputFile << endl;
    }
    if (j.contains("maxRetries") && j["maxRetries"].is_number_integer() && j["maxRetries"] > 0)
    {
        maxRetries = j["maxRetries"];
    }
    else
    {
        cerr << "Warning: 'maxRetries' is missing, not an integer, or not positive. Using default: " << maxRetries << endl;
    }
    if (j.contains("timeoutMs") && j["timeoutMs"].is_number_integer() && j["timeoutMs"] > 0)
    {
        timeout = std::chrono::milliseconds(j["timeoutMs"]);
    }
    else
    {
        cerr << "Warning: 'timeoutMs' is missing, not an integer, or not positive. Using default: " << timeout.count() << "ms" << endl;
    }
    if (j.contains("retryDelayMs") && j["retryDelayMs"].is_number_integer() && j["retryDelayMs"] > 0)
    {
        retryDelay = std::chrono::milliseconds(j["retryDelayMs"]);
    }
    else
    {
        cerr << "Warning: 'retryDelayMs' is missing, not an integer, or not positive. Using default: " << retryDelay.count() << "ms" << endl;
    }
    if (j.contains("maxConcurrency") && j["maxConcurrency"].is_number_integer() && j["maxConcurrency"] >= 0)
    {
        maxConcurrency = j["maxConcurrency"];
    }
    else
    {
        cerr << "Warning: 'maxConcurrency' is missing, not an integer, or negative. Using default: " << maxConcurrency << endl;
    }
    if (j.contains("baseUrl") && j["baseUrl"].is_string())
    {
        baseUrl = j["baseUrl"];
    }
    else
    {
        cerr << "Warning: 'baseUrl' is missing or not a string. Using default: " << baseUrl << endl;
    }
    if (j.contains("autoDiscoverUrls") && j["autoDiscoverUrls"].is_boolean())
    {
        autoDiscoverUrls = j["autoDiscoverUrls"];
    }
    else
    {
        cerr << "Warning: 'autoDiscoverUrls' is missing or not a boolean. Using default: " << autoDiscoverUrls << endl;
    }
    cout << "JSON parsing completed!" << endl
         << endl;
};