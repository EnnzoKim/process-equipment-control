#include "message.h"

#include <cstdio>

std::string calculateChecksumText(std::string text) {
    unsigned char checksum = 0;
    for (char character : text) {
        checksum ^= character;
    }
    char checksumText[3];
    snprintf(checksumText, sizeof(checksumText), "%02X", checksum);
    return checksumText;
}

std::string buildCommandLine(int requestId, std::string command) {
    std::string body = std::to_string(requestId) + " " + command;
    return body + "*" + calculateChecksumText(body);
}

std::string takeFirstWord(std::string& text) {
    size_t spacePosition = text.find(' ');
    if (spacePosition == std::string::npos) {
        std::string word = text;
        text = "";
        return word;
    }
    std::string word = text.substr(0, spacePosition);
    text = text.substr(spacePosition + 1);
    return word;
}

bool isNumberText(std::string text) {
    if (text.empty() || text.size() > 9) {
        return false;
    }
    for (char character : text) {
        if (character < '0' || character > '9') {
            return false;
        }
    }
    return true;
}

ReceivedLine parseLine(std::string line) {
    ReceivedLine result;
    result.kind = "INVALID";
    result.requestId = 0;
    result.content = "";

    size_t starPosition = line.rfind('*');
    if (starPosition == std::string::npos) {
        return result;
    }
    std::string body = line.substr(0, starPosition);
    std::string checksumText = line.substr(starPosition + 1);
    if (checksumText != calculateChecksumText(body)) {
        return result;
    }

    std::string firstWord = takeFirstWord(body);
    if (firstWord == "EVENT" || firstWord == "READY") {
        result.kind = firstWord;
        result.content = body;
        return result;
    }
    if (firstWord == "OK" || firstWord == "ERROR") {
        std::string requestIdText = takeFirstWord(body);
        if (!isNumberText(requestIdText)) {
            return result;
        }
        result.kind = firstWord;
        result.requestId = std::stoi(requestIdText);
        result.content = body;
        return result;
    }
    return result;
}
