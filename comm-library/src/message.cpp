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
