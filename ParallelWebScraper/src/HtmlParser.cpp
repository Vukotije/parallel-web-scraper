#include <iostream>
#include "../include/HtmlParser.h"
#include "../include/Config.h"
#include "../include/util.h"

using FileUtil::trim;
using std::cerr;
using std::cout;
using std::endl;
using std::string;

HtmlParser::HtmlParser() : baseUrl_(Config::getInstance().baseUrl),
                           inputFile_(Config::getInstance().inputFile),
                           autoDiscoverUrls_(Config::getInstance().autoDiscoverUrls) {
                           };

int HtmlParser::parseCatalogPageCount(const string &baseHtml) const
{

    lxb_html_document_t *document = lxb_html_document_create();
    if (!document)
    {
        cerr << "Error creating HTML document" << endl;
        return 1;
    }

    lxb_status_t status = lxb_html_document_parse(document, reinterpret_cast<const lxb_char_t *>(baseHtml.c_str()), baseHtml.size());
    if (status != LXB_STATUS_OK)
    {
        lxb_html_document_destroy(document);
        cerr << "Error parsing base HTML content" << endl;
        return 1;
    }

    int pageCount = 1;

    lxb_dom_collection_t *uls = lxb_dom_collection_make(&document->dom_document, 8);
    if (!uls)
    {
        lxb_html_document_destroy(document);
        cerr << "Error creating DOM collection for <ul> elements" << endl;
        return 1;
    }

    lxb_dom_element_t *body = lxb_dom_interface_element(lxb_html_document_body_element(document));

    if (body)
    {
        lxb_dom_elements_by_tag_name(body, uls, reinterpret_cast<const lxb_char_t *>("ul"), 2);
        for (size_t i = 0; i < lxb_dom_collection_length(uls); ++i)
        {
            lxb_dom_element_t *ul = lxb_dom_collection_element(uls, i);

            size_t class_len;
            const lxb_char_t *class_value = lxb_dom_element_get_attribute(ul, reinterpret_cast<const lxb_char_t *>("class"), 5, &class_len);

            if (!class_value || !strstr(reinterpret_cast<const char *>(class_value), "pager"))
            {
                continue;
            }

            size_t text_len;
            lxb_char_t *text = lxb_dom_node_text_content(lxb_dom_interface_node(ul), &text_len);

            if (text && text_len > 0)
            {
                std::string content(reinterpret_cast<const char *>(text), text_len);

                size_t of_pos = content.find(" of ");
                if (of_pos != std::string::npos)
                {
                    size_t start = of_pos + 4;

                    while (start < content.size() && std::isspace(content[start]))
                    {
                        ++start;
                    }

                    std::string numStr;
                    while (start < content.size() && std::isdigit(content[start]))
                    {
                        numStr += content[start++];
                    }

                    if (!numStr.empty())
                    {
                        pageCount = std::stoi(numStr);
                    }
                }

                lxb_dom_document_destroy_text(&document->dom_document, text);
            }
            break;
        }
    }
    lxb_dom_collection_destroy(uls, true);
    lxb_html_document_destroy(document);
    return pageCount;
}

size_t HtmlParser::parseCataloguePage(const string &catalogUrl, const string &html, tbb::concurrent_vector<string> &bookUrls) const
{
    size_t extractedCount = 0;
    lxb_html_document_t *document = lxb_html_document_create();
    if (!document)
    {
        return extractedCount;
    }

    lxb_status_t status = lxb_html_document_parse(document, reinterpret_cast<const lxb_char_t *>(html.c_str()), html.size());
    if (status != LXB_STATUS_OK)
    {
        cout << "Error parsing HTML for URL: " << catalogUrl << endl;
        lxb_html_document_destroy(document);
        return extractedCount;
    }

    lxb_dom_element_t *body = lxb_dom_interface_element(lxb_html_document_body_element(document));
    if (!body)
    {
        cout << "No body element found in HTML for URL: " << catalogUrl << endl;
        lxb_html_document_destroy(document);
        return extractedCount;
    }

    lxb_dom_collection_t *articles = lxb_dom_collection_make(&document->dom_document, 128);
    if (!articles)
    {
        cout << "Error creating DOM collection for articles: " << catalogUrl << endl;
        lxb_html_document_destroy(document);
        return extractedCount;
    }

    status = lxb_dom_elements_by_tag_name(body, articles, reinterpret_cast<const lxb_char_t *>("article"), 7);
    if (status == LXB_STATUS_OK)
    {
        for (size_t i = 0; i < lxb_dom_collection_length(articles); ++i)
        {

            lxb_dom_element_t *article = lxb_dom_collection_element(articles, i);
            lxb_dom_collection_t *links = lxb_dom_collection_make(&document->dom_document, 8);
            if (!links)
            {
                cout << "Error creating DOM collection for links: " << catalogUrl << endl;
                continue;
            };

            lxb_dom_elements_by_tag_name(article, links, reinterpret_cast<const lxb_char_t *>("a"), 1);
            if (lxb_dom_collection_length(links) > 0)
            {
                lxb_dom_element_t *link = lxb_dom_collection_element(links, 0);
                size_t href_len;
                const lxb_char_t *href = lxb_dom_element_get_attribute(link, reinterpret_cast<const lxb_char_t *>("href"), 4, &href_len);

                if (href && href_len > 0)
                {
                    std::string url(reinterpret_cast<const char *>(href), href_len);

                    if (url.find("http") != 0)
                    {
                        url = baseUrl_ + "/catalogue/" + url;
                    }

                    bookUrls.push_back(url);
                    extractedCount++;
                }
            }
            lxb_dom_collection_destroy(links, true);
        }
    }
    lxb_dom_collection_destroy(articles, true);
    lxb_html_document_destroy(document);
    return extractedCount;
}

Book HtmlParser::parseBookPage(const string &html) const
{
    Book book;

    lxb_html_document_t *document = lxb_html_document_create();
    if (!document)
    {
        cerr << "Error creating HTML document for book page" << endl;
        return book;
    }

    lxb_status_t status = lxb_html_document_parse(document, reinterpret_cast<const lxb_char_t *>(html.c_str()), html.size());

    if (status != LXB_STATUS_OK)
    {
        lxb_html_document_destroy(document);
        cerr << "Error parsing HTML content for book page" << endl;
        return book;
    }

    lxb_dom_element_t *body = lxb_dom_interface_element(lxb_html_document_body_element(document));

    if (body)
    {
        book.title = extractTitle(document, body);
        extractTableData(document, body, book);
        book.description = extractDescription(document, body);
        book.category = extractCategory(document, body);
        book.rating = extractRating(document, body);
    }

    lxb_html_document_destroy(document);
    return book;
}

// Helper of the parseBookPage method to extract title
std::string HtmlParser::extractTitle(lxb_html_document_t *document, lxb_dom_element_t *body) const
{
    lxb_dom_collection_t *h1s = lxb_dom_collection_make(&document->dom_document, 4);
    if (!h1s)
    {
        cerr << "Error creating DOM collection for <h1> elements" << endl;
        return "";
    }

    lxb_dom_elements_by_tag_name(body, h1s, reinterpret_cast<const lxb_char_t *>("h1"), 2);

    std::string title;
    if (lxb_dom_collection_length(h1s) > 0)
    {
        lxb_dom_element_t *h1 = lxb_dom_collection_element(h1s, 0);
        size_t text_len;
        lxb_char_t *text = lxb_dom_node_text_content(lxb_dom_interface_node(h1), &text_len);

        if (text)
        {
            title = std::string(reinterpret_cast<const char *>(text), text_len);
            trim(title);
            lxb_dom_document_destroy_text(&document->dom_document, text);
        }
    }

    lxb_dom_collection_destroy(h1s, true);
    return title;
}

void HtmlParser::extractTableData(lxb_html_document_t *document, lxb_dom_element_t *body, Book &book) const
{
    lxb_dom_collection_t *ths = lxb_dom_collection_make(&document->dom_document, 16);
    if (!ths)
        return;

    lxb_dom_elements_by_tag_name(body, ths,
                                 reinterpret_cast<const lxb_char_t *>("th"), 2);

    for (size_t i = 0; i < lxb_dom_collection_length(ths); ++i)
    {
        lxb_dom_element_t *th = lxb_dom_collection_element(ths, i);

        size_t key_len;
        lxb_char_t *key_text = lxb_dom_node_text_content(
            lxb_dom_interface_node(th), &key_len);

        if (!key_text)
            continue;

        std::string key(reinterpret_cast<const char *>(key_text), key_len);
        trim(key);
        lxb_dom_document_destroy_text(&document->dom_document, key_text);

        // Find next element sibling (skip text nodes)
        lxb_dom_node_t *sibling = lxb_dom_interface_node(th);
        lxb_dom_element_t *td = nullptr;

        while ((sibling = lxb_dom_node_next(sibling)) != nullptr)
        {
            td = lxb_dom_interface_element(sibling);
            if (td != nullptr)
            {
                const lxb_char_t *tag_name = lxb_dom_element_qualified_name(td, nullptr);
                if (tag_name && strcmp(reinterpret_cast<const char *>(tag_name), "td") == 0)
                {
                    break;
                }
                td = nullptr;
            }
        }

        if (td)
        {
            size_t val_len;
            lxb_char_t *val_text = lxb_dom_node_text_content(
                lxb_dom_interface_node(td), &val_len);

            if (val_text)
            {
                std::string value(reinterpret_cast<const char *>(val_text), val_len);
                trim(value);
                lxb_dom_document_destroy_text(&document->dom_document, val_text);

                if (key == "UPC")
                    book.UPC = value;
                else if (key == "Product Type")
                    book.type = value;
                else if (key == "Price (excl. tax)")
                    book.priceExclTax = value;
                else if (key == "Price (incl. tax)")
                    book.priceInclTax = value;
                else if (key == "Tax")
                    book.tax = value;
                else if (key == "Availability")
                    book.availability = value;
                else if (key == "Number of reviews")
                    book.num_reviews = value;
            }
        }
    }

    lxb_dom_collection_destroy(ths, true);
}

std::string HtmlParser::extractDescription(lxb_html_document_t *document, lxb_dom_element_t *body) const
{
    lxb_dom_collection_t *divs = lxb_dom_collection_make(&document->dom_document, 32);
    if (!divs)
        return "";

    lxb_dom_elements_by_tag_name(body, divs,
                                 reinterpret_cast<const lxb_char_t *>("div"), 3);

    std::string description;
    for (size_t i = 0; i < lxb_dom_collection_length(divs); ++i)
    {
        lxb_dom_element_t *div = lxb_dom_collection_element(divs, i);

        size_t id_len;
        const lxb_char_t *id_value = lxb_dom_element_get_attribute(
            div, reinterpret_cast<const lxb_char_t *>("id"), 2, &id_len);

        if (id_value && strcmp(reinterpret_cast<const char *>(id_value),
                               "product_description") == 0)
        {

            lxb_dom_node_t *sibling = lxb_dom_interface_node(div);
            lxb_dom_element_t *p = nullptr;

            while ((sibling = lxb_dom_node_next(sibling)) != nullptr)
            {
                p = lxb_dom_interface_element(sibling);
                if (p != nullptr)
                {
                    const lxb_char_t *tag_name = lxb_dom_element_qualified_name(p, nullptr);
                    if (tag_name && strcmp(reinterpret_cast<const char *>(tag_name), "p") == 0)
                    {
                        break;
                    }
                    p = nullptr;
                }
            }

            if (p)
            {
                size_t desc_len;
                lxb_char_t *desc_text = lxb_dom_node_text_content(
                    lxb_dom_interface_node(p), &desc_len);

                if (desc_text)
                {
                    description = std::string(
                        reinterpret_cast<const char *>(desc_text), desc_len);
                    trim(description);
                    lxb_dom_document_destroy_text(&document->dom_document, desc_text);
                }
            }
            break;
        }
    }

    lxb_dom_collection_destroy(divs, true);
    return description;
}

// Helper of the parseBookPage method to extract category
std::string HtmlParser::extractCategory(lxb_html_document_t *document, lxb_dom_element_t *body) const
{
    lxb_dom_collection_t *uls = lxb_dom_collection_make(&document->dom_document, 8);
    if (!uls)
    {
        cerr << "Error creating DOM collection for <ul> elements" << endl;
        return "";
    }

    lxb_dom_elements_by_tag_name(body, uls, reinterpret_cast<const lxb_char_t *>("ul"), 2);

    std::string category;
    for (size_t i = 0; i < lxb_dom_collection_length(uls); ++i)
    {
        lxb_dom_element_t *ul = lxb_dom_collection_element(uls, i);

        size_t class_len;
        const lxb_char_t *class_value = lxb_dom_element_get_attribute(
            ul, reinterpret_cast<const lxb_char_t *>("class"), 5, &class_len);

        if (class_value && strstr(reinterpret_cast<const char *>(class_value), "breadcrumb"))
        {
            lxb_dom_collection_t *lis = lxb_dom_collection_make(&document->dom_document, 8);
            if (lis)
            {
                lxb_dom_elements_by_tag_name(ul, lis, reinterpret_cast<const lxb_char_t *>("li"), 2);

                for (size_t j = 0; j < lxb_dom_collection_length(lis); ++j)
                {
                    lxb_dom_element_t *li = lxb_dom_collection_element(lis, j);

                    size_t li_class_len;
                    const lxb_char_t *li_class = lxb_dom_element_get_attribute(
                        li, reinterpret_cast<const lxb_char_t *>("class"), 5, &li_class_len);

                    if (li_class && strstr(reinterpret_cast<const char *>(li_class), "active"))
                    {
                        if (j > 0)
                        {
                            lxb_dom_element_t *prev_li = lxb_dom_collection_element(lis, j - 1);

                            lxb_dom_collection_t *as = lxb_dom_collection_make(&document->dom_document, 2);
                            if (as)
                            {
                                lxb_dom_elements_by_tag_name(prev_li, as, reinterpret_cast<const lxb_char_t *>("a"), 1);

                                if (lxb_dom_collection_length(as) > 0)
                                {
                                    lxb_dom_element_t *a = lxb_dom_collection_element(as, 0);
                                    size_t cat_len;
                                    lxb_char_t *cat_text = lxb_dom_node_text_content(
                                        lxb_dom_interface_node(a), &cat_len);

                                    if (cat_text)
                                    {
                                        category = std::string(reinterpret_cast<const char *>(cat_text), cat_len);
                                        trim(category);
                                        lxb_dom_document_destroy_text(&document->dom_document, cat_text);
                                    }
                                }
                                lxb_dom_collection_destroy(as, true);
                            }
                        }
                        break;
                    }
                }
                lxb_dom_collection_destroy(lis, true);
            }
            break;
        }
    }
    lxb_dom_collection_destroy(uls, true);
    return category;
}

// Helper of the parseBookPage method to extract rating
std::string HtmlParser::extractRating(lxb_html_document_t *document, lxb_dom_element_t *body) const
{
    lxb_dom_collection_t *ps = lxb_dom_collection_make(&document->dom_document, 32);
    if (!ps)
    {
        cerr << "Error creating DOM collection for <p> elements" << endl;
        return "";
    }

    lxb_dom_elements_by_tag_name(body, ps, reinterpret_cast<const lxb_char_t *>("p"), 1);

    std::string rating;
    for (size_t i = 0; i < lxb_dom_collection_length(ps); ++i)
    {
        lxb_dom_element_t *p = lxb_dom_collection_element(ps, i);

        size_t class_len;
        const lxb_char_t *class_value = lxb_dom_element_get_attribute(
            p, reinterpret_cast<const lxb_char_t *>("class"), 5, &class_len);

        if (class_value)
        {
            std::string class_str(reinterpret_cast<const char *>(class_value), class_len);

            if (class_str.find("star-rating") != std::string::npos)
            {
                if (class_str.find("One") != std::string::npos)
                    rating = "1";
                else if (class_str.find("Two") != std::string::npos)
                    rating = "2";
                else if (class_str.find("Three") != std::string::npos)
                    rating = "3";
                else if (class_str.find("Four") != std::string::npos)
                    rating = "4";
                else if (class_str.find("Five") != std::string::npos)
                    rating = "5";
                break;
            }
        }
    }

    lxb_dom_collection_destroy(ps, true);
    return rating;
}
