#include "../include/WebScraper.h"
#include <fstream>
#include <iostream>
#include <iomanip>
#include <regex>
#include <limits>
#include <tbb/task_group.h>
#include <tbb/global_control.h>
#include <nlohmann/json.hpp>
#include "../include/HttpClient.h"
#include "../include/util.h"

using nlohmann::json;
using std::cerr;
using std::cout;
using std::endl;
using std::string;

WebScraper::WebScraper()
{
    if (config_.maxConcurrency == 0)
    {
        // Let TBB auto-detect based on CPU cores
    }
    else
    {
        // Set max parallelism
        static tbb::global_control global_limit(
            tbb::global_control::max_allowed_parallelism,
            config_.maxConcurrency);
    }
}

void WebScraper::run()
{
    cout << "Starting..." << endl;

    auto startTime = std::chrono::steady_clock::now();

    // Step 1: Generate catalog URLs
    generateCatalogUrls();

    // Step 2: Run the parallel processing
    runParallelProcessing();

    auto endTime = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);
    double processingTimeSeconds = duration.count() / 1000.0;

    cout << endl
         << "Processing completed in " << std::fixed << std::setprecision(2)
         << processingTimeSeconds << " seconds!" << endl;

    // Step 3: Analyze results and print statistics
    BookAnalysis analysis = analyzeBooks(processingTimeSeconds);
    printAnalysisResults(analysis);
    saveResultsToJson(analysis);
}

void WebScraper::generateCatalogUrls()
{
    if (!config_.autoDiscoverUrls)
    {
        // Load URLs from input file
        try
        {
            tbb::concurrent_vector<string> urls = FileUtil::loadURLsFromFile(config_.inputFile);
            for (const auto &url : urls)
            {
                catalogUrls_.push(url);
            }
            totalCatalogPages_.store(urls.size());
            cout << "Loaded " << urls.size() << " catalog URLs from file" << endl;
            return;
        }
        catch (const std::exception &e)
        {
            cerr << "Warning: Could not load URLs from file. Will discover from base URL. Error: "
                 << e.what() << endl;
        }
    }

    // Auto-discover catalog URLs
    int totalPages = getCatalogPageCount();
    cout << "Total catalog pages to process: " << totalPages << endl;
    totalCatalogPages_.store(totalPages);

    cout << "Generating catalog URLs for " << totalPages << " pages..." << endl;
    for (int page = 1; page <= totalPages; ++page)
    {
        string catalogUrl = config_.baseUrl + "/catalogue/page-" + std::to_string(page) + ".html";
        catalogUrls_.push(catalogUrl);
    }
    cout << "Generated " << totalPages << " catalog URLs" << endl;
}

int WebScraper::getCatalogPageCount()
{
    try
    {
        cout << "Discovering total number of catalog pages..." << endl;
        string baseHtml = httpClient_.downloadPage(config_.baseUrl + "/catalogue/page-1.html");

        if (baseHtml.empty())
        {
            cerr << "Failed to download base page for catalog discovery" << endl;
            return 1;
        }

        int pageCount = htmlParser_.parseCatalogPageCount(baseHtml);
        cout << "Discovered " << pageCount << " catalog pages" << endl;
        return pageCount;
    }
    catch (const std::exception &e)
    {
        cerr << "Error getting catalog page count: " << e.what() << endl;
        return 1;
    }
}

void WebScraper::runParallelProcessing()
{
    cout << "Starting optimized parallel processing with task groups..." << endl;

    tbb::task_group taskGroup;

    string catalogUrl;
    while (catalogUrls_.try_pop(catalogUrl))
    {
        taskGroup.run([this, catalogUrl, &taskGroup]()
                      {
            try {
                uniqueUrls_.insert(catalogUrl);
                
                string html = httpClient_.downloadPage(catalogUrl);
                if (html.empty()) {
                    return;
                }

                // Extract book URLs directly into a local vector
                tbb::concurrent_vector<string> localBookUrls;
                htmlParser_.parseCataloguePage(catalogUrl, html, localBookUrls);

                // Spawn book processing tasks for all discovered books
                for (const auto& bookUrl : localBookUrls) {
                    taskGroup.run([this, bookUrl]() {
                        try {
                            uniqueUrls_.insert(bookUrl);
                            
                            string bookHtml = httpClient_.downloadPage(bookUrl);
                            if (bookHtml.empty()) {
                                return;
                            }

                            Book book = htmlParser_.parseBookPage(bookHtml);
                            if (!book.title.empty()) {
                                books_.push_back(book);
                                processedBooks_.fetch_add(1);
                            }
                        }
                        catch (const std::exception& e) {
                            cerr << "Error processing book " << bookUrl << ": " << e.what() << endl;
                        }
                        });
                }
            }
            catch (const std::exception& e) {
                cerr << "Error processing catalog page " << catalogUrl << ": " << e.what() << endl;
            } });
    }

    taskGroup.wait();
    cout << "All processing completed. Total books: " << processedBooks_.load() << endl;
}

BookAnalysis WebScraper::analyzeBooks(double processingTimeSeconds)
{
    BookAnalysis analysis;
    analysis.totalPages = processedBooks_.load();
    analysis.uniqueUrls = uniqueUrls_.size();
    analysis.throughput = processedBooks_.load() / processingTimeSeconds;
    analysis.processingTimeSeconds = processingTimeSeconds;

    if (books_.empty())
    {
        analysis.fiveStarBooks = 0;
        analysis.averagePrice = 0.0;
        analysis.maxPrice = 0.0;
        analysis.minPrice = 0.0;
        return analysis;
    }

    analysis.fiveStarBooks = 0;
    double totalPrice = 0.0;
    double maxPrice = 0.0;
    double minPrice = std::numeric_limits<double>::max();
    std::string mostExpensive = "";
    std::string cheapest = "";
    size_t validPrices = 0;

    for (const auto &book : books_)
    {
        // Count 5-star books
        if (book.rating == "5")
        {
            analysis.fiveStarBooks++;
        }

        // Price analysis - simple removal of UTF-8 pound symbol
        double price = 0.0;
        if (!book.priceInclTax.empty() && book.priceInclTax.length() > 2)
        {
            // Remove UTF-8 encoded pound symbol (first 2 bytes)
            std::string priceStr = book.priceInclTax.substr(2);
            try
            {
                price = std::stod(priceStr);
            }
            catch (const std::exception &)
            {
                price = 0.0;
            }
        }

        if (price > 0)
        {
            totalPrice += price;
            validPrices++;

            if (price > maxPrice)
            {
                maxPrice = price;
                mostExpensive = book.title;
            }
            if (price < minPrice)
            {
                minPrice = price;
                cheapest = book.title;
            }
        }

        // Category count
        if (!book.category.empty())
        {
            analysis.booksByCategory[book.category]++;
        }
    }

    analysis.averagePrice = validPrices > 0 ? totalPrice / validPrices : 0.0;
    analysis.maxPrice = maxPrice;
    analysis.minPrice = minPrice == std::numeric_limits<double>::max() ? 0.0 : minPrice;
    analysis.mostExpensiveBook = mostExpensive;
    analysis.cheapestBook = cheapest;

    return analysis;
}

void WebScraper::printAnalysisResults(const BookAnalysis &analysis)
{
    cout << "\n=== ANALYSIS RESULTS ===" << endl;
    cout << "Downloaded pages: " << analysis.totalPages << endl;
    cout << "Unique URLs: " << analysis.uniqueUrls << endl;
    cout << "Throughput: " << std::fixed << std::setprecision(2)
         << analysis.throughput << " pages/second" << endl;
    cout << "Processing time: " << std::fixed << std::setprecision(2)
         << analysis.processingTimeSeconds << " seconds" << endl;

    cout << "\n=== BOOK ANALYSIS ===" << endl;
    cout << "Total books found: " << books_.size() << endl;
    cout << "Books with 5 stars: " << analysis.fiveStarBooks << endl;
    cout << "Average book price: " << std::fixed << std::setprecision(2)
         << analysis.averagePrice << " pounds" << endl;
    cout << "Most expensive book: " << analysis.mostExpensiveBook
         << " (" << std::fixed << std::setprecision(2) << analysis.maxPrice << " pounds)" << endl;
    cout << "Cheapest book: " << analysis.cheapestBook
         << " (" << std::fixed << std::setprecision(2) << analysis.minPrice << " pounds)" << endl;

    cout << "\n=== BOOKS BY CATEGORY ===" << endl;
    for (const auto &[category, count] : analysis.booksByCategory)
    {
        cout << category << ": " << count << " books" << endl;
    }
}

void WebScraper::saveResultsToJson(const BookAnalysis &analysis)
{
    cout << "\nSaving results to JSON..." << endl;

    try
    {
        nlohmann::json results;

        results["execution_results"] = {
            {"downloaded_pages", analysis.totalPages},
            {"unique_urls", analysis.uniqueUrls},
            {"throughput_pages_per_second", analysis.throughput},
            {"processing_time_seconds", analysis.processingTimeSeconds}};

        results["book_analysis"] = {
            {"five_star_books", analysis.fiveStarBooks},
            {"average_price_pounds", analysis.averagePrice},
            {"most_expensive_book", {{"title", analysis.mostExpensiveBook}, {"price_pounds", analysis.maxPrice}}},
            {"cheapest_book", {{"title", analysis.cheapestBook}, {"price_pounds", analysis.minPrice}}},
            {"books_by_category", analysis.booksByCategory}};

        // Add all books
        nlohmann::json allBooks = nlohmann::json::array();
        for (const auto &book : books_)
        {
            allBooks.push_back(book.toJson());
        }
        results["books"] = allBooks;

        // Save to file
        std::ofstream outputFile(config_.outputFile);
        if (outputFile.is_open())
        {
            outputFile << std::setw(2) << results << std::endl;
            outputFile.close();
            cout << "Results saved to: " << config_.outputFile << endl;
        }
        else
        {
            cerr << "Error: Could not save results to " << config_.outputFile << endl;
        }
    }
    catch (const std::exception &e)
    {
        cerr << "Error saving results to JSON: " << e.what() << endl;
    }
}