#pragma once
#include <string>
#include <chrono>
#include <atomic>

/**
 * @brief Singleton HTTP client for web requests
 *
 * Handles all HTTP requests with automatic retry logic, timeout handling,
 * and request statistics tracking. Uses the CPR library for HTTP operations.
 * Thread-safe for concurrent usage in parallel processing.
 */
class HttpClient
{
public:
	/**
	 * @brief Gets the singleton instance of HttpClient
	 * @return Reference to the single HttpClient instance
	 */
	static HttpClient &getInstance();

	/**
	 * @brief Downloads content from the specified URL
	 * @param url URL to download content from
	 * @return Downloaded content as string, empty if all retries failed
	 */
	std::string downloadPage(const std::string &url) const;

private:
	/**
	 * @brief Private constructor for singleton pattern
	 * @param maxRetries Maximum number of retry attempts
	 * @param timeout Request timeout duration
	 * @param retryDelay Delay between retry attempts
	 */
	HttpClient(const int maxRetries, const std::chrono::milliseconds &timeout, const std::chrono::milliseconds &retryDelay);

	// Configuration attributes
	int maxRetries_;					   ///< Maximum retry attempts for failed requests
	std::chrono::milliseconds timeout_;	   ///< HTTP request timeout
	std::chrono::milliseconds retryDelay_; ///< Delay between retry attempts

	// Thread-safe statistics counters
	mutable std::atomic<int> totalRequests_{0};		 ///< Total number of requests made
	mutable std::atomic<int> successfulRequests_{0}; ///< Number of successful requests
	mutable std::atomic<int> failedRequests_{0};	 ///< Number of failed requests

	// Prevent copying and moving
	HttpClient(const HttpClient &) = delete;
	HttpClient &operator=(const HttpClient &) = delete;
	HttpClient(HttpClient &&) = delete;
	HttpClient &operator=(HttpClient &&) = delete;
};
