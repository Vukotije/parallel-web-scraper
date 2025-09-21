#pragma once
#include <string>
#include <nlohmann/json.hpp>

/**
 * @brief Represents a book with all its attributes scraped from the website
 * 
 * This struct holds all the information about a book that can be extracted
 * from the book's detail page, including pricing, availability, and metadata.
 */
class Book
{
public:
    std::string title;          ///< Book title
    std::string UPC;            ///< Universal Product Code
    std::string type;           ///< Product type (usually "Books")
    std::string priceExclTax;   ///< Price excluding tax
    std::string priceInclTax;   ///< Price including tax
    std::string tax;            ///< Tax amount
    std::string availability;   ///< Stock availability information
    std::string num_reviews;    ///< Number of reviews
    std::string description;    ///< Book description
    std::string rating;         ///< Book rating (1-5 stars)
    std::string category;       ///< Book category

    /**
     * @brief Converts Book data to JSON format
     * @return nlohmann::json object containing all book attributes
     */
    nlohmann::json toJson() const {
        return {
            {"title", title},
            {"UPC", UPC},
            {"type", type},
            {"price_excl_tax", priceExclTax},
            {"price_incl_tax", priceInclTax},
            {"tax", tax},
            {"availability", availability},
            {"num_reviews", num_reviews},
            {"description", description},
            {"rating", rating},
            {"category", category}
        };
    }
};

