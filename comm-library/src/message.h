#pragma once

#include <string>

std::string buildCommandLine(int requestId, std::string command);

struct ReceivedLine {
    std::string kind;
    int requestId;
    std::string content;
};

ReceivedLine parseLine(std::string line);
