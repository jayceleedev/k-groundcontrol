// [0.8.0 2.1] specs/features/0.8.0-addon-code.md
// [0.4.0 5.1] specs/features/0.4.0-sitl.md
// [0.0.1 T1] specs/features/0.0.1-shell.md
#pragma once
#include <QString>

namespace kgc::app::paths {
/** 데이터 경로를 한 곳에서 제공해요.
 * 입력: 없음.
 * 출력: 없음.
 * 실패: 없음.
 */
class Paths {
public:
/** 기준 폴더를 정해요.
 * 입력: 데이터 폴더.
 * 출력: 없음.
 * 실패: 없음.
 */
    static void init(const QString& dataDir);
/** 기준 폴더를 읽어요.
 * 입력: 없음.
 * 출력: 절대 경로.
 * 실패: 없음.
 */
    static QString dataDir();
/** 필요한 데이터 폴더를 만들고 경로를 돌려줘요.
 * 입력: 없음.
 * 출력: 폴더 경로.
 * 실패: 만들 수 없으면 빈 문자열.
 */
    static QString logsApp();
/** 필요한 데이터 폴더를 만들고 경로를 돌려줘요.
 * 입력: 없음.
 * 출력: 폴더 경로.
 * 실패: 만들 수 없으면 빈 문자열.
 */
    static QString logsTlog();
/** 필요한 데이터 폴더를 만들고 경로를 돌려줘요.
 * 입력: 없음.
 * 출력: 폴더 경로.
 * 실패: 만들 수 없으면 빈 문자열.
 */
    static QString logsOnboard();
/** 필요한 데이터 폴더를 만들고 경로를 돌려줘요.
 * 입력: 없음.
 * 출력: 폴더 경로.
 * 실패: 만들 수 없으면 빈 문자열.
 */
    static QString missions();
/** 필요한 데이터 폴더를 만들고 경로를 돌려줘요.
 * 입력: 없음.
 * 출력: 폴더 경로.
 * 실패: 만들 수 없으면 빈 문자열.
 */
    static QString layouts();
/** 필요한 데이터 폴더를 만들고 경로를 돌려줘요.
 * 입력: 없음.
 * 출력: 폴더 경로.
 * 실패: 만들 수 없으면 빈 문자열.
 */
    static QString paramsBackups();
/** 필요한 데이터 폴더를 만들고 경로를 돌려줘요.
 * 입력: 없음.
 * 출력: 폴더 경로.
 * 실패: 만들 수 없으면 빈 문자열.
 */
    static QString paramsCache();
/** 필요한 데이터 폴더를 만들고 경로를 돌려줘요.
 * 입력: 없음.
 * 출력: 폴더 경로.
 * 실패: 만들 수 없으면 빈 문자열.
 */
    static QString aiChanges();
/** 필요한 데이터 폴더를 만들고 경로를 돌려줘요.
 * 입력: 없음.
 * 출력: 폴더 경로.
 * 실패: 만들 수 없으면 빈 문자열.
 */
    static QString video();
/** 필요한 데이터 폴더를 만들고 경로를 돌려줘요.
 * 입력: 없음.
 * 출력: 폴더 경로.
 * 실패: 만들 수 없으면 빈 문자열.
 */
    static QString cacheFirmware();
/** 필요한 데이터 폴더를 만들고 경로를 돌려줘요.
 * 입력: 없음.
 * 출력: 폴더 경로.
 * 실패: 만들 수 없으면 빈 문자열.
 */
    static QString cacheTiles();
/** 필요한 데이터 폴더를 만들고 경로를 돌려줘요.
 * 입력: 없음.
 * 출력: 폴더 경로.
 * 실패: 만들 수 없으면 빈 문자열.
 */
    static QString cacheMetadata();
/** 필요한 데이터 폴더를 만들고 경로를 돌려줘요.
 * 입력: 없음.
 * 출력: 폴더 경로.
 * 실패: 만들 수 없으면 빈 문자열.
 */
    static QString cacheTerrain();
/** 필요한 데이터 폴더를 만들고 경로를 돌려줘요.
 * 입력: 없음.
 * 출력: SITL 실행 파일을 받아 두는 폴더 경로.
 * 실패: 만들 수 없으면 빈 문자열.
 */
    static QString cacheSitl();
/** 필요한 데이터 폴더를 만들고 경로를 돌려줘요.
 * 입력: 없음.
 * 출력: SITL을 실행하는 폴더 경로.
 * 실패: 만들 수 없으면 빈 문자열.
 */
    static QString sitl();
/** 플러그인 폴더를 만들고 경로를 돌려줘요. 만든 이가 낸 파일만 든 <id>/ 폴더들이 여기 놓여요.
 * 입력: 없음.
 * 출력: <데이터 폴더>/plugins 경로. 점으로 시작하는 폴더를 건너뛰는 일은 읽는 쪽이 맡아요.
 * 실패: 만들 수 없으면 빈 문자열.
 */
    static QString plugins();
/** 앱이 플러그인에 대해 적는 기록 폴더를 만들고 경로를 돌려줘요. 플러그인 폴더의 형제라 같은 볼륨이에요.
 * 입력: 없음.
 * 출력: <데이터 폴더>/plugin-records 경로.
 * 실패: 만들 수 없으면 빈 문자열.
 */
    static QString pluginRecords();
private:
    static QString directory(const QString& relative);
};
}
