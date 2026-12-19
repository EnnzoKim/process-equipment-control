#include "message.h"

#include <cstdio>

// 글자 묶음의 검사 값을 계산해서 "68" 같은 두 글자로 돌려준다.
// 펌웨어(pc_link.cpp, main.cpp)와 같은 계산이어야 장비가 받아들인다.
std::string calculateChecksumText(std::string text) {
    unsigned char checksum = 0;
    // text의 글자를 앞에서부터 하나씩 꺼내 character에 담으며 반복한다.
    for (char character : text) {
        checksum ^= character;
    }
    // 계산한 값을 16진수 두 글자로 바꾼다. 세 칸인 것은 끝 표시('\0')가 들어갈 자리 때문이다.
    char checksumText[3];
    snprintf(checksumText, sizeof(checksumText), "%02X", checksum);
    return checksumText;
}

std::string buildCommandLine(int requestId, std::string command) {
    // std::string은 +로 이어 붙일 수 있다. std::to_string은 숫자를 글자로 바꾼다.
    std::string body = std::to_string(requestId) + " " + command;
    return body + "*" + calculateChecksumText(body);
}

// 맨 앞 낱말(첫 빈칸 전까지)을 떼어 내 돌려준다. text에는 그 뒤의 나머지가 남는다.
// &는 넘겨받은 변수 자체를 고친다는 표시다. 예: "OK 4 25.3" → "OK"를 돌려주고 text는 "4 25.3"
std::string takeFirstWord(std::string& text) {
    // find는 글자가 처음 나오는 칸 번호를 돌려준다. 없으면 std::string::npos라는 특별한 값을 돌려준다.
    size_t spacePosition = text.find(' ');
    if (spacePosition == std::string::npos) {
        std::string word = text;
        text = "";
        return word;
    }
    // substr(시작 칸, 글자 수)는 일부만 잘라 낸다. 글자 수를 생략하면 끝까지다.
    std::string word = text.substr(0, spacePosition);
    text = text.substr(spacePosition + 1);
    return word;
}

// 숫자 글자로만 이루어져 있으면 true. 요청 번호가 맞는지 볼 때 쓴다.
bool isNumberText(std::string text) {
    // 비었거나 int에 담을 수 없을 만큼 길면 번호가 아니다.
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
    // 끝까지 통과하지 못하면 이 상태 그대로 돌려준다.
    ReceivedLine result;
    result.kind = "INVALID";
    result.requestId = 0;
    result.content = "";

    // 1. 검사 값 확인. *를 기준으로 몸통과 검사 값을 나누고, 몸통으로 다시 계산해 비교한다.
    size_t starPosition = line.rfind('*');
    if (starPosition == std::string::npos) {
        return result;
    }
    std::string body = line.substr(0, starPosition);
    std::string checksumText = line.substr(starPosition + 1);
    if (checksumText != calculateChecksumText(body)) {
        return result;
    }

    // 2. 맨 앞 낱말로 종류를 가른다.
    std::string firstWord = takeFirstWord(body);
    if (firstWord == "EVENT" || firstWord == "READY") {
        result.kind = firstWord;
        result.content = body;
        return result;
    }
    if (firstWord == "OK" || firstWord == "ERROR") {
        // 3. 답이면 그다음 낱말이 요청 번호다.
        std::string requestIdText = takeFirstWord(body);
        if (!isNumberText(requestIdText)) {
            return result;
        }
        result.kind = firstWord;
        // std::stoi는 글자 "4"를 숫자 4로 바꾼다.
        result.requestId = std::stoi(requestIdText);
        result.content = body;
        return result;
    }
    return result;
}
