#include "logger.h"
#include <ctime>
#include <iomanip>
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>

// WALLCLOCKTIMESTAMP:
// Grabs current time, formats it into 
// 0YYYY-MM-DD HH-MM-SS format, and returns
// timestamp to caller.
Timestamp wallClockTimestamp() {

    // To hold the timestamp.
    // (30 for room just in case).
    char buffer[30];

    // Max number of bytes to write (incl. null terminator)
    size_t count = sizeof(buffer);

    // Format string containing 
    // conversion specifiers (e.g. %Y = year).
    // YYYY-MM-DD HH-MM-SS
    const char* format = "%Y-%m-%d %H:%M:%S";

    // Returns time_t holding the current moment.
    std::time_t rawCurrentTime = std::time(nullptr);

    // Converts given time since epoch into calendar time.
    std::tm* timeStruct = localtime(&rawCurrentTime);

    /* STRFTIME FUNCTION */
    // Convert timestamp to null-terminated string.
    // buffer: Char array where formatted date and time is stored.
    // count: max num of char that can be written to buffer.
    // format: Format string containing specifiers with %
    // timeStruct: pointer to the struct containing date and time information.
    std::strftime(buffer, count, format, timeStruct);

    // Return buffer and the hour to caller.
    return { std::string(buffer), timeStruct->tm_hour }; 
}

void initCsvFile(std::string& filename) {

    // Add the .csv extension if it isn't there.
    if (filename.size() < 4 || filename.substr(filename.size() - 4) != ".csv") {

        filename += ".csv";
    }

    std::ofstream outFile(filename);

    if (!outFile.is_open()) {

        std::cerr << ".csv output file failed to open. Please try again.\n";
        return;
    }

    // Header row of each data component. 
    std::string headerRow = "timestamp,hour,target,ip,port,loss_pct,min_ms,avg_ms,max_ms,jitter_ms";

    // Inject the header row into the .csv
    // before writing begins.
    outFile << headerRow << std::endl;
}

// Write the data into the .csv file, separated by commas.
bool logBurstToCsv(std::string& filename, const Timestamp& timestamp, const Target& target, const BurstStats& stats) {

    // Add the .csv extension if it isn't there.
    if (filename.size() < 4 || filename.substr(filename.size() - 4) != ".csv") {

        filename += ".csv";
    }

    // Open the file with the buffer
    // always at the end of the file (append).
    std::ofstream outFile(filename, std::ios::app);

    // If the .csv fails to open,
    if (!outFile.is_open()) {

        std::cerr << ".csv output file failed to open. Please try again.\n";

        return false;
    }

    // Write the data into the .csv, separated by commas. 
    outFile << timestamp.formatted << "," << timestamp.hour << "," << target.name 
    << "," << target.ip << "," << target.port << std::fixed << std::setprecision(2) 
    << "," << stats.lossPct << "," << stats.minMs << "," << stats.avgMs << "," << stats.maxMs 
    << "," << stats.jitterMs << std::endl;

    return true;
}