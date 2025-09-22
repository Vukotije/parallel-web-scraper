#include "../include/util.h"
#include <fstream>
#include <iostream>

using std::string;
using std::cout;
using std::endl;

namespace FileUtil {
    tbb::concurrent_vector<string> loadURLsFromFile(const string& filename) {
        std::ifstream file(filename);
        if (!file.is_open()) {
            throw std::runtime_error("Could not open input file: " + filename);
        }

        string url;
        tbb::concurrent_vector<string> urls;

        while (std::getline(file, url)) {
            trim(url);
            if (!url.empty() && url[0] != '#') {
                urls.push_back(url);
            }
        }
        if (urls.size() == 0) {
            throw std::runtime_error("No valid URLs found in file: " + filename);
        }
        cout << "Loaded " << urls.size() << " URLs from file" << endl;
        return urls;
    }

    void trim(std::string& s)
    {
        const char* ws = " \t\n\r";
        auto start = s.find_first_not_of(ws);
        if (start == std::string::npos) {
            s.clear();
            return;
        }
        s.erase(0, start);
        s.erase(s.find_last_not_of(ws) + 1);
    }
}