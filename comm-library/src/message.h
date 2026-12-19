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
