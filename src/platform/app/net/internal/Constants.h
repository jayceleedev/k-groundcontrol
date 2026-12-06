// [0.8.0 2.3b] specs/features/0.8.0-addon-code.md
// [0.5.0 S2] specs/features/0.5.0-map.md
// [0.2.0 T3] specs/features/0.2.0-fcflash.md
#pragma once
#include <array>
namespace kgc::app::net {
inline constexpr int kInflateChunkSize = 16384;
// Qt가 Location을 따라가는 넘겨주기 상태예요(Qt 6.12 실측). 300·304·306 같은 다른 3xx는 Qt가 따르지 않아 최종 응답이에요.
inline constexpr std::array<int, 6> kHttpFollowedRedirectStatuses{301, 302, 303, 305, 307, 308};
// 최종 응답 상태가 이 값 이상이면 서버가 거절한 것으로 봐요(HttpError::HttpStatus).
inline constexpr int kHttpErrorStatusMin = 400;
// 이 값까지의 4xx(클라이언트 오류)는 다시 보내도 같은 답이라 다시 보내지 않아요.
inline constexpr int kHttpClientErrorMax = 499;
}
