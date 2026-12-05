// [0.8.0 5.1 5.8 5.9] specs/features/0.8.0-addon-code.md
// [0.8.0 3.7 5.1 5.4 5.5 5.6 5.7] specs/features/0.8.0-addon-code.md
// [0.8.0 5.1] specs/features/0.8.0-addon-code.md
// [0.8.0 4.16] specs/features/0.8.0-addon-code.md
// [0.8.0 4.3 4.5 4.7 4.15 5.3 6.7] specs/features/0.8.0-addon-code.md
#pragma once
#include <QString>
#include <QStringList>
#include <chrono>
namespace kgc::addon {
// 플러그인 엔진이 가져올 수 있는 Qt 모듈: 약속한 여섯과, 그 여섯·약속한 Kgc.Ui 부품·Kgc.Addon 표면이 안에서 부르는 다섯이에요(재서 정함).
inline const QStringList kAllowedQtModules{QStringLiteral("QtQml"), QStringLiteral("QtQml.Models"), QStringLiteral("QtQuick"),
    QStringLiteral("QtQuick.Controls"), QStringLiteral("QtQuick.Controls.Basic"), QStringLiteral("QtQuick.Controls.Basic.impl"),
    QStringLiteral("QtQuick.Controls.impl"), QStringLiteral("QtQuick.Effects"), QStringLiteral("QtQuick.Layouts"),
    QStringLiteral("QtQuick.Shapes"), QStringLiteral("QtQuick.Templates")};
// 패널 안을 누른 뒤 이 시간 안에 패널 창이 초점을 얻으면 사용자가 준 초점으로 봐요.
inline constexpr std::chrono::milliseconds kFocusPressWindow{300};
// GUI 스레드가 맥박을 남기는 주기예요.
inline constexpr std::chrono::milliseconds kWatchPulse{100};
// 감시 워커가 맥박을 보는 주기예요.
inline constexpr std::chrono::milliseconds kWatchTick{25};
// 맥박이 이보다 오래 멈추면 플러그인 엔진을 끊어 봐요.
inline constexpr std::chrono::milliseconds kWatchLimit{3000};
// 엔진 하나를 끊은 뒤 맥박이 돌아오기를 기다리는 시간이에요.
inline constexpr std::chrono::milliseconds kWatchProbe{150};
// 끊은 뒤 이 시간 안에 맥박이 돌아오면 그 엔진이 멈춤의 원인이에요.
inline constexpr std::chrono::milliseconds kWatchResumeWindow{50};
// 이보다 오래된 맥박은 늦은 틱으로 세요.
inline constexpr std::chrono::milliseconds kGuiLateAge{200};
// GUI 바쁨 비율을 재는 창이에요.
inline constexpr std::chrono::milliseconds kGuiBusyWindow{10000};
// 늦은 틱이 이 비율(%)을 넘으면 GUI가 바쁘다고 적어요.
inline constexpr int kGuiBusyShare = 50;
// GUI 바쁨 로그 사이의 가장 짧은 간격이에요.
inline constexpr std::chrono::milliseconds kGuiBusyLogPeriod{60000};
// 플러그인마다 문제 창(10초)에 로그로 남기는 console.log·info·debug 줄 수예요.
inline constexpr int kConsoleLinesPerWindow = 20;
// 플러그인 파일이 아닌 Qt 메시지(kgc.qt)를 문제 창마다 남기는 줄 수예요.
inline constexpr int kQtLinesPerWindow = 50;
// 같은 메시지 열쇠를 두 번 전하는 사이의 가장 짧은 간격이자 전달 작업의 주기예요.
inline constexpr std::chrono::milliseconds kCoalescePeriod{50};
// every 구독이 1초에 받을 수 있는 메시지 수예요.
inline constexpr int kEveryPerSecond = 50;
// 플러그인 하나가 함께 가질 수 있는 메시지 구독 수예요.
inline constexpr int kSubscriptionsMax = 64;
// 버린 메시지를 문제 한 줄로 모아 남기는 주기예요.
inline constexpr std::chrono::milliseconds kDroppedReportPeriod{10000};
// 앱이 내놓는 플러그인 API의 주 판이에요.
inline constexpr int kApiMajor = 1;
// 앱이 내놓는 플러그인 API의 부 판이에요.
inline constexpr int kApiMinor = 1;
// 플러그인 명령 하나가 ACK를 기다리는 시간이에요.
inline constexpr std::chrono::milliseconds kPluginCommandTimeout{1200};
// 플러그인 명령을 ACK 없이 다시 보내는 횟수예요(그래서 많아야 두 번 나가요).
inline constexpr int kPluginCommandRetries = 1;
// 플러그인·기체마다 큐에서 끝나지 않은 명령 수의 한도예요.
inline constexpr int kCommandsWaiting = 8;
// 기체의 큐에 둘 수 있는 플러그인 쪽 511·512 수예요(모든 플러그인과 스트림 되돌리기를 합쳐요).
inline constexpr int kAppQueueWaiting = 1;
// 511 param2(µs)의 하한이에요(−1·0 말고는 이보다 짧은 간격, 곧 10 Hz보다 빠른 스트림을 거절해요).
inline constexpr int kStreamIntervalFloorUs = 100000;
// 플러그인·기체마다 바꿀 수 있는 자동조종기 스트림 수예요.
inline constexpr int kStreamsMax = 16;
// TUNNEL payload_type이 이 아래면 0(모름)만 받아요(그 사이는 등록된 장치의 통로예요).
inline constexpr int kTunnelLocalTypeMin = 32768;
// 앱의 실행이 끝난 뒤 플러그인의 모드 바꾸기를 막는 시간이에요.
inline constexpr std::chrono::milliseconds kAppModeHoldOff{30000};
// 플러그인 하나가 1초에 보낼 수 있는 프레임 바이트예요(원시 메시지와 명령을 합쳐요).
inline constexpr int kRawBytesPerSecond = 2048;
// 모든 플러그인이 합쳐 1초에 보낼 수 있는 프레임 바이트예요.
inline constexpr int kRawBytesAllPerSecond = 3072;
// 같은 플러그인이 같은 기체에 모드 바꾸기를 시작하는 사이의 가장 짧은 간격이에요.
inline constexpr std::chrono::milliseconds kModePeriod{2000};
// 플러그인·기체마다 1초 안에 시작할 수 있는 파라미터 쓰기 수예요.
inline constexpr int kParamWritesPerSecond = 2;
// 한 플러그인의 알림이 보인 뒤 다음 알림을 받기까지의 가장 짧은 간격이에요.
inline constexpr std::chrono::milliseconds kNotifyPeriod{2000};
// 플러그인 도형 레이어의 지도 쌓기 차례예요(미션 27 위, 기체 30 아래).
inline constexpr int kShapesLayerOrder = 28;
// 플러그인 토스트 레이어의 지도 쌓기 차례예요(미션 도구 80 위, 여기로 가기 창 90 아래).
inline constexpr int kToastLayerOrder = 85;
// 플러그인 하나가 그릴 수 있는 도형 수예요.
inline constexpr int kShapesMax = 200;
// 플러그인 하나의 도형이 함께 가질 수 있는 점 수예요(원·표식은 한 점으로 세요).
inline constexpr int kShapePointsMax = 5000;
// 도형을 다시 읽는 사이의 가장 짧은 간격이에요(그래서 초당 10번까지예요).
inline constexpr std::chrono::milliseconds kShapesPeriod{100};
// 원 반지름의 한도예요(m).
inline constexpr double kShapeRadiusMaxM = 100000;
// 도형 선 굵기의 한도예요(px).
inline constexpr int kShapeWidthMax = 10;
// plugin.json이 이보다 크면 읽지 않아요(바이트).
inline constexpr int kManifestMaxBytes = 65536;
// 플러그인 자기 설정 파일이 이보다 커지는 쓰기는 거절해요(바이트).
inline constexpr int kSettingsMaxBytes = 65536;
// 플러그인 하나가 가질 수 있는 자기 설정 키 수예요.
inline constexpr int kSettingsMaxKeys = 256;
// 플러그인마다 남기는 문제 줄 수예요.
inline constexpr int kProblemMax = 200;
// qmldir이 이보다 길면 native 줄이 숨어 있을 수 있어 막아요(바이트).
inline constexpr int kQmldirMaxBytes = 65536;
// 문제 창마다 새로 받는 문제 수예요.
inline constexpr int kProblemBurst = 20;
// 문제를 몰아서 세는 창이에요.
inline constexpr std::chrono::milliseconds kProblemWindow{10000};
// 플러그인 이름의 코드 포인트 수 한도예요.
inline constexpr int kNameMax = 60;
// 만든 이의 코드 포인트 수 한도예요.
inline constexpr int kAuthorMax = 100;
// 설명의 코드 포인트 수 한도예요.
inline constexpr int kDescriptionMax = 500;
// plugin.json에 적은 상대 경로의 글자 수 한도예요.
inline constexpr int kManifestPathMax = 200;
// 문제가 처음 바뀐 뒤 problems.json을 쓰기까지 기다리는 시간이에요.
inline constexpr std::chrono::milliseconds kProblemsSaveDelay{1000};
// 자기 설정이 처음 바뀐 뒤 settings.json을 쓰기까지 기다리는 시간이에요.
inline constexpr std::chrono::milliseconds kSettingsSaveDelay{500};
// 자기 설정 값의 배열·객체 깊이 한도예요(Qt JSON 읽기가 받는 깊이보다 한참 얕게).
inline constexpr int kSettingsMaxDepth = 32;
// 문제 글의 코드 포인트 수 한도예요.
inline constexpr int kProblemTextMax = 2000;
// 문제 파일 자리의 코드 포인트 수 한도예요.
inline constexpr int kProblemFileMax = 500;
// 플러그인 아이콘 SVG가 이보다 크면 그리지 않고 거부해요(바이트).
inline constexpr qint64 kIconMaxBytes = 65536;
// 아이콘 그리기 일꾼들을 함께 기다리는 가장 긴 시간이에요.
inline constexpr std::chrono::milliseconds kIconRenderLimit{200};
// 앱 엔진에 내는 아이콘 그림 한 변의 픽셀 수예요.
inline constexpr int kIconPixels = 48;
}
