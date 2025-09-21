#pragma once
#include <string>
#include <vector>
#include <tbb/concurrent_vector.h>
#include <lexbor/html/html.h>
#include "Book.h"

/**
 * @brief HTML parsing utilities for web scraping
 *
 * Provides methods to parse HTML content from the target website,
 * extracting book information, catalog page counts, and book URLs.
 * Uses the Lexbor library for efficient HTML parsing.
 */
class HtmlParser
{
public:
	/**
	 * @brief Constructor that initializes parser with current configuration
	 */
	HtmlParser();

	/**
	 * @brief Parses the base catalog page to determine total number of pages
	 * @param baseHtml HTML content of the base catalog page
	 * @return Total number of catalog pages available
	 */
	int parseCatalogPageCount(const std::string &baseHtml) const;

	/**
	 * @brief Parses a catalog page and extracts book URLs
	 * @param catalogUrl URL of the catalog page being parsed
	 * @param html HTML content of the catalog page
	 * @param bookUrls Concurrent vector to store extracted book URLs
	 * @return Number of book URLs extracted from this page
	 */
	size_t parseCataloguePage(const std::string &catalogUrl, const std::string &html, tbb::concurrent_vector<std::string> &bookUrls) const;

	/**
	 * @brief Parses a book detail page and extracts book information
	 * @param htmlContent HTML content of the book detail page
	 * @return Book object containing all extracted information
	 */
	Book parseBookPage(const std::string &htmlContent) const;

private:
	// Configuration attributes
	std::string baseUrl_;	///< Base URL from configuration
	std::string inputFile_; ///< Input file path from configuration
	bool autoDiscoverUrls_; ///< Auto-discovery setting from configuration

	/**
	 * @brief Extracts book title from HTML document
	 * @param document Parsed HTML document
	 * @param body Body element of the document
	 * @return Extracted book title
	 */
	std::string extractTitle(lxb_html_document_t *document, lxb_dom_element_t *body) const;

	/**
	 * @brief Extracts tabular data (UPC, price, etc.) from book page
	 * @param document Parsed HTML document
	 * @param body Body element of the document
	 * @param book Book object to populate with extracted data
	 */
	void extractTableData(lxb_html_document_t *document, lxb_dom_element_t *body, Book &book) const;

	/**
	 * @brief Extracts book description from HTML document
	 * @param document Parsed HTML document
	 * @param body Body element of the document
	 * @return Extracted book description
	 */
	std::string extractDescription(lxb_html_document_t *document, lxb_dom_element_t *body) const;

	/**
	 * @brief Extracts book category from breadcrumb navigation
	 * @param document Parsed HTML document
	 * @param body Body element of the document
	 * @return Extracted book category
	 */
	std::string extractCategory(lxb_html_document_t *document, lxb_dom_element_t *body) const;

	/**
	 * @brief Extracts book rating from star rating element
	 * @param document Parsed HTML document
	 * @param body Body element of the document
	 * @return Extracted book rating as string
	 */
	std::string extractRating(lxb_html_document_t *document, lxb_dom_element_t *body) const;
};
