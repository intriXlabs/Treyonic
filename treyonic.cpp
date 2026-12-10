#include <iostream>
#include <vector>
#include <string>

#if defined (_WIN32)
#include <windows.h>

#elif defined(__linux__) || defined(__APPLE__)
#include <sys/ioctl.h>
#include <unistd.h>

#else 
#error "Unsupported platform"
#endif

#include <stdexcept>
#include <cmath>

class treyonic {

private:
    bool isInitialized = false;

private:
    int startRow=0, startCol=0;
    std::string peragraph;

    int terminalRows=10, terminalCols=20;
    int givenRows=0, givenCols=0;
    bool forceGivenDimensions;


public:
    treyonic(int row, int col, std::string peragraph, int givenRows, int givenCols, bool forceGivenDimensions=false) {

        // error check
        if(givenRows < 10 || givenCols < 20) {
            std::cerr << "[Treyonic] Error: Given dimensions are too small. Minimum required is 10 rows and 20 columns.\n";
            return;
        }

        int tempRows = givenRows;
        int tempCols = givenCols;
        this->givenRows = givenRows;
        this->givenCols = givenCols;

        // linux and mac OS specific code to fetch terminal dimensions
        #if defined(__linux__) || defined(__APPLE__)
        try {
            struct winsize ws {};

            if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == -1)
                throw std::runtime_error("Terminal dimension extraction failed.");

            if (ws.ws_row == 0 || ws.ws_col == 0)
                throw std::runtime_error("Invalid terminal dimensions.");

            tempRows = ws.ws_row;
            tempCols = ws.ws_col;
        }
        catch (const std::exception& e) {
            std::cerr << "[Treyonic] " << e.what()
                    << " Using provided dimensions.\n";
        }

        #elif defined(_WIN32)
        try {
            HANDLE console = GetStdHandle(STD_OUTPUT_HANDLE);

            CONSOLE_SCREEN_BUFFER_INFO ws{};

            if (console == INVALID_HANDLE_VALUE ||
                console == nullptr ||
                !GetConsoleScreenBufferInfo(console, &ws)) {
                throw std::runtime_error("Terminal dimension extraction failed.");
            }

            tempRows = ws.srWindow.Bottom - ws.srWindow.Top + 1;
            tempCols = ws.srWindow.Right - ws.srWindow.Left + 1;

            if (tempRows == 0 || tempCols == 0)
                throw std::runtime_error("Invalid terminal dimensions.");
        }
        catch (const std::exception& e) {
            std::cerr << "[Treyonic] " << e.what()
                    << " Using provided dimensions.\n";
        }

        #else
            std::cerr << "[Treyonic] Warning: Terminal dimension extraction not supported on this platform. Using provided dimensions.\n";

        #endif
    
        // if forceGivenDimensions is true, then we will use the given dimensions instead of the fetched terminal dimensions
        if(forceGivenDimensions) {
            tempRows = givenRows;
            tempCols = givenCols;
        }

        // error check
        if(row < 1 || col < 1 || row > tempRows || col > tempCols) {
            std::cerr << "[Treyonic] Error: Terminal dimensions are too small. Minimum required is 10 rows and 20 columns.\n";
            return;
        }

        // error check
        if(peragraph.empty()) {
            std::cerr << "[Treyonic] Error: Peragraph is empty.\n";
            return;
        }
        if(peragraph.length() > (tempRows * tempCols)) {   // move AFTER the swap
            std::cerr << "[Treyonic] Error: Peragraph is too long to fit in the terminal.\n";
            return;
        }

        // extracting the terminal data and storing it in the class variables
        this->startRow = row;
        this->startCol = col;
        this->peragraph = peragraph;

        this->terminalRows = tempRows;
        this->terminalCols = tempCols;

        this->forceGivenDimensions = forceGivenDimensions;
        this->isInitialized = true;
    }

private:
    void transformize(std::string& word) {
        size_t n = word.size();
        if (n == 0) return;

        size_t boldCount = (size_t)std::ceil(n * 0.4);   // ~40% bolded
        if (boldCount < 1) boldCount = 1;
        if (boldCount > n) boldCount = n;

        std::string out;
        out.reserve(n + 8);
        out += "\033[1m";
        out.append(word, 0, boldCount);
        out += "\033[0m";
        out.append(word, boldCount, std::string::npos);
        word = out;
    }

public:
    int render() {
        if(!isInitialized) {
            std::cerr << "[Treyonic] Error: Treyonic is not initialized.\n";
            return -1;
        }

        std::vector<std::string> words;

        for(size_t i = 0; i < peragraph.length();) {
            size_t j = peragraph.find(' ', i);
            if(j == std::string::npos)
                j = peragraph.length();

            if(j > i){ // Avoid pushing empty strings for consecutive spaces
                words.push_back(peragraph.substr(i, j - i));
                i = j + 1;
            }
        }

        int currentRow = startRow;
        int currentCol = startCol;

        // PASS 1: Validate complete layout
        for(const auto& word : words) {

            int visibleLen = word.length();

            if(currentCol + visibleLen - 1 > terminalCols) {
                currentRow++;
                currentCol = startCol;
            }

            if(currentRow > terminalRows ||
            currentCol + visibleLen - 1 > terminalCols) {
                std::cerr << "[Treyonic] Error: Paragraph is too long to fit.\n";
                return -1;
            }

            currentCol += visibleLen + 1;
        }

        // PASS 2: Render only after successful validation
        currentRow = startRow;
        currentCol = startCol;

        for(auto& word : words) {

            int visibleLen = word.length();

            if(currentCol + visibleLen - 1 > terminalCols) {
                currentRow++;
                currentCol = startCol;
            }

            transformize(word);

            std::cout << "\033[" << currentRow << ";" << currentCol
                    << "H" << word << " ";

            currentCol += visibleLen + 1;
        }

        std::cout << std::flush;
        return 0;
    }

};