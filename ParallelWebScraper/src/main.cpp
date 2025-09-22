#include <iostream>
#include <string>
#include <exception>
#include <fstream>

#include "../include/WebScraper.h"
#include "../include/Config.h"

using std::cerr;
using std::cout;
using std::endl;
using std::string;


int main() {
    try {
        string configFilePath = "config.json";
        Config& config = Config::getInstance();
        config.initialize(configFilePath);
        cout << "Loaded configuration:" << endl;
        config.print();
        cout << "============ Parallel Web Scraper ============" << endl;
        cout << "Target: " << config.baseUrl << endl;
        cout << "Libraries: TBB, CPR, Lexbor, nlohmann-json" << endl;
        cout << "==============================================" << endl;
        cout << endl;

        WebScraper scraper;
        scraper.run();
        
        cout << endl << "=== Scraping completed successfully! ===" << endl;
    } catch (const std::exception& e) {
        cerr << "Error: " << e.what() << endl;
        return 1;
    }
    
    return 0;
}