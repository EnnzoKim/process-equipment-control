// 메시지: PC와 장비가 주고받는 한 줄을 만들고 읽는다.
// 장비에 보내는 줄의 모양: "번호 명령*검사값"  예: "2 GREEN ON*68"
//   번호   = 요청 번호. 장비가 답에 그대로 돌려주어서, 어느 명령의 답인지 알 수 있다.
//   검사값 = * 앞의 모든 글자를 XOR 한 값을 16진수 두 글자로 적은 것. 가는 도중 깨진 줄을 걸러 낸다.

// 이 파일을 여러 곳에서 불러도 한 번만 읽히게 한다.
#pragma once

#include <string>

// 요청 번호와 명령으로 장비에 보낼 한 줄을 만든다. 줄 끝의 엔터는 붙이지 않는다.
// 예: buildCommandLine(2, "GREEN ON") → "2 GREEN ON*68"
std::string buildCommandLine(int requestId, std::string command);

// 장비가 보낸 한 줄을 읽어서 알아낸 내용. 관련된 값 세 개를 한 묶음으로 다루려고 struct로 만든다.
struct ReceivedLine {
    // 줄의 종류: "OK"(성공 답), "ERROR"(실패 답), "EVENT"(장비가 스스로 알림),
    // "READY"(장비가 켜짐), "INVALID"(깨졌거나 약속한 모양이 아님).
    std::string kind;
    // 어느 요청의 답인지. OK와 ERROR에만 있고, 나머지는 0이다.
    int requestId;
    // 나머지 내용. OK면 값("25.3", 없으면 빈 글자), ERROR면 이유("RANGE"), EVENT면 "DOOR OPEN".
    std::string content;
};

// 장비가 보낸 한 줄(엔터 제외)을 읽는다. 검사 값이 틀리면 kind가 "INVALID"로 나온다.
// 예: parseLine("OK 4 25.3*2A") → kind "OK", requestId 4, content "25.3"
ReceivedLine parseLine(std::string line);
