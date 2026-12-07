#ifndef LOGGER_H
#define LOGGER_H
#include "prober.h"
#include "stats.h"
#include <string>

struct Timestamp {

    // Holds entire formatted time.
    std::string formatted;

    // Holds 0-23 from timeStruct->tm_hour. 
    // Makes it easier to separate morning vs evening 
    // without parsing strings. 
    int hour;
};

// WALLCLOCKTIMESTAMP (function prototype):
// Grabs current time, formats it into 
// 0YYYY-MM-DD HH-MM-SS format, and returns
// timestamp and the current hour to caller.
Timestamp wallClockTimestamp();

// INITCSVFILE (function prototype):
// Initialize a CSV file to write data to.
void initCsvFile(std::string& filename);

// LOGBURSTTOCSV (function prototype):
// Write the data into the .csv file, separated by commas.
bool logBurstToCsv(std::string& filename, const Timestamp& timestamp, const Target& target, const BurstStats& stats);

#endif