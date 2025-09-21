#pragma once
#include <atomic>
#include <chrono>
#include <memory>
#include <string>
#include <vector>
#include <iostream>
#include <unordered_set>
#include <unordered_map>
#include <iomanip>
#include <fstream>
#include <tbb/concurrent_vector.h>
#include <tbb/concurrent_queue.h>
#include <tbb/concurrent_unordered_set.h>
#include <tbb/task_group.h>
#include <tbb/global_control.h>
#include <nlohmann/json.hpp>
#include "Config.h"
#include "Book.h"
#include "HttpClient.h"
#include "HtmlParser.h"

/**
 * @brief Analysis results structure for scraped book data
 *
 * Contains statistical information and insights about the scraped books,
 * including pricing analysis, categorization, and performance metrics.
 */
struct BookAnalysis
{
    size_t totalPages;                                       ///< Total number of catalog pages processed
    size_t uniqueUrls;                                       ///< Number of unique book URLs found
    double throughput;                                       ///< Processing throughput (pages/second)
    size_t fiveStarBooks;                                    ///< Number of books with 5-star rating
    double averagePrice;                                     ///< Average book price
    double maxPrice;                                         ///< Highest book price found
    double minPrice;                                         ///< Lowest book price found
    std::string mostExpensiveBook;                           ///< Title of most expensive book
    std::string cheapestBook;                                ///< Title of cheapest book
    std::unordered_map<std::string, size_t> booksByCategory; ///< Books count by category
    double processingTimeSeconds;                            ///< Total processing time in seconds
};

/**
 * @brief Main web scraper class implementing parallel processing
 *
 * Orchestrates the entire web scraping process using Intel TBB for parallelization.
 * Manages catalog discovery, book URL extraction, book data scraping, and result analysis.
 */
class WebScraper
{
public:
    /**
     * @brief Constructor that initializes the web scraper with configuration
     */
    WebScraper();

    /**
     * @brief Starts the web scraping process
     *
     * Main entry point that orchestrates the entire scraping workflow:
     * - Discovers catalog pages
     * - Extracts book URLs in parallel
     * - Scrapes book details concurrently
     * - Analyzes results and saves output
     */
    void run();

private:
    // Component references
    Config &config_ = Config::getInstance();             ///< Configuration singleton reference
    HttpClient &httpClient_ = HttpClient::getInstance(); ///< HTTP client singleton reference
    HtmlParser htmlParser_;                              ///< HTML parser instance

    // Concurrent data structures for parallel processing
    tbb::concurrent_queue<std::string> catalogUrls_;        ///< Queue of catalog URLs to process
    tbb::concurrent_vector<Book> books_;                    ///< Thread-safe vector of scraped books
    tbb::concurrent_unordered_set<std::string> uniqueUrls_; ///< Set of unique book URLs to avoid duplicates

    // Thread-safe statistics tracking
    std::atomic<size_t> processedCatalogs_{0}; ///< Number of catalog pages processed
    std::atomic<size_t> processedBooks_{0};    ///< Number of book pages processed
    std::atomic<size_t> totalCatalogPages_{0}; ///< Total catalog pages discovered

    /**
     * @brief Executes the parallel processing pipeline
     *
     * Implements a two-stage pipeline:
     * 1. Catalog processing stage - extracts book URLs from catalog pages
     * 2. Book processing stage - scrapes detailed book information
     */
    void runParallelProcessing();

    /**
     * @brief Determines the total number of catalog pages
     * @return Total number of catalog pages available
     */
    int getCatalogPageCount();

    /**
     * @brief Generates URLs for all catalog pages
     *
     * Creates URLs for all catalog pages based on the discovered page count
     * and adds them to the processing queue.
     */
    void generateCatalogUrls();

    /**
     * @brief Analyzes scraped book data and generates statistics
     * @param processingTimeSeconds Total time taken for processing
     * @return BookAnalysis structure containing all analysis results
     */
    BookAnalysis analyzeBooks(double processingTimeSeconds);

    /**
     * @brief Prints analysis results to console
     * @param analysis BookAnalysis structure containing results to print
     */
    void printAnalysisResults(const BookAnalysis &analysis);

    /**
     * @brief Saves results and analysis to JSON file
     * @param analysis BookAnalysis structure containing results to save
     */
    void saveResultsToJson(const BookAnalysis &analysis);
};