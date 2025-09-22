#include "../include/HttpClient.h"
#include "../include/Config.h"
#include <cpr/cpr.h>
#include <iostream>
#include <thread>
#include <chrono>

using std::string, std::cerr, std::cout, std::endl;

HttpClient &HttpClient::getInstance()
{
    const Config &config = Config::getInstance();
    static HttpClient instance(config.maxRetries, config.timeout, config.retryDelay);
    return instance;
}

HttpClient::HttpClient(const int maxRetries, const std::chrono::milliseconds &timeout, const std::chrono::milliseconds &retryDelay)
    : maxRetries_(maxRetries), timeout_(timeout), retryDelay_(retryDelay)
{
}

string HttpClient::downloadPage(const string &url) const
{
    int retries = 0;
    totalRequests_++;
    while (retries <= maxRetries_)
    {
        try
        {
            auto session = cpr::Session{};
            session.SetUrl(cpr::Url{url});
            session.SetTimeout(cpr::Timeout{static_cast<std::int32_t>(timeout_.count())});
            session.SetUserAgent(cpr::UserAgent{"ParallelWebScraper/1.0"});
            session.SetHeader(cpr::Header{
                {"Accept", "text/html,application/xhtml+xml"},
                {"Accept-Language", "en-US,en;q=0.5"},
                {"Accept-Encoding", "gzip, deflate"},
                {"Connection", "keep-alive"}});

            cpr::Response response = session.Get();

            if (response.status_code == 200)
            {
                successfulRequests_++;
                return response.text;
            }
            else if ((response.status_code >= 500 || response.status_code == 429) && retries < maxRetries_)
            {
                std::this_thread::sleep_for(retryDelay_);
                retries++;
                continue;
            }
            else
            {
                cerr << "HTTP error " << response.status_code << " for URL: " << url << endl;
                failedRequests_++;
                return "";
            }
        }
        catch (const std::exception &e)
        {
            if (retries < maxRetries_)
            {
                cout << "Thread of url " << url << " sleeping for " << static_cast<long long>(retryDelay_.count()) << "ms" << endl;
                std::this_thread::sleep_for(retryDelay_);
                retries++;
                continue;
            }
            else
            {
                cerr << "HTTP exception for URL: " << url << " - " << e.what() << endl;
                failedRequests_++;
                return "";
            }
        }
    }
    failedRequests_++;
    return "";
}
