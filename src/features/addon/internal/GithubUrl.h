// [0.8.0 7.4] specs/features/0.8.0-addon-code.md
#pragma once
#include <QString>
#include <expected>
namespace kgc::addon {
// 붙여 넣은 주소가 가리키는 저장소예요. pastedRef: 주소의 /tree/<가지>·/releases/tag/<태그>, 없으면 "" — 받기에는 쓰지 않아요.
struct RepoRef { QString owner; QString repo; QString pastedRef; };
// 주소를 받지 않은 까닭이에요(로그·시험용; 화면은 모두 BadAddress 한 글이에요).
enum class UrlFailure { Empty, NotGithub, UserInfo, Port, BadPath, BadOwner, BadRepo };
std::expected<RepoRef, UrlFailure> parseGithubUrl(const QString& text);
// GitHub 주인·저장소 이름 규칙(§7.4 8, ".git"을 뗀 뒤의 이름)이에요 — 주소 읽기·full_name·source.json이 함께 써요.
bool githubNamesAllowed(const QString& owner, const QString& repo);
}
