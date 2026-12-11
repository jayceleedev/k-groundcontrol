// [0.8.0 7.5] specs/features/0.8.0-addon-code.md
#pragma once
#include <kgc/app/net/Errors.h>
#include <QByteArray>
#include <QString>
#include <QUrl>
#include <optional>
namespace kgc::addon {
// GitHub에 하는 호출의 종류예요(주소와 결과 판정이 호출마다 달라요).
enum class GithubCall { Latest, Repo, BranchHead, Zip, RawManifest };
// 호출의 결과를 설치 쪽 낱말로 고른 것이에요(§7.5 표).
enum class GithubOutcome { Ok, NoRelease, NotFound, Limited, Outdated, TooLarge, Failed };
// failure: nullopt = 성공. Aborted는 넘기지 않아요(취소한 쪽이 끝내요). limited: rateLimitedUntil이 시각을 냄.
GithubOutcome githubOutcome(GithubCall call, std::optional<kgc::app::net::HttpError> failure, int status, bool limited);
// 앱이 만드는 GitHub 주소의 세 뿌리예요.
struct GithubHosts { QString api; QString codeload; QString raw; };
GithubHosts githubHosts(const QString& githubHost);   // "" = 진짜 GitHub, 아니면 --github-host 아래 /api·/codeload·/raw
QUrl githubUrl(const GithubHosts& hosts, GithubCall call, const QString& owner, const QString& repo, const QString& ref);
// 최신 릴리스의 태그와 소스 zip 주소예요.
struct Release { QString tag; QUrl zipball; };
std::optional<Release> parseRelease(const QByteArray& json);
// 저장소의 이름(full_name의 대소문자)과 기본 가지예요.
struct RepoInfo { QString owner; QString repo; QString defaultBranch; };
std::optional<RepoInfo> parseRepo(const QByteArray& json);
std::optional<QString> parseSha(const QByteArray& body);   // 앞뒤 공백을 뺀 40자리 소문자 16진수
}
