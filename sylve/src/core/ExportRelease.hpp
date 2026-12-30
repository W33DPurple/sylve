#pragma once
#include <atomic>

namespace core {
// A song ending inside an offline block should release its voices naturally.
// The engine's worker threads also see this flag. Live Stop and loops keep
// their short fades.
inline std::atomic<bool> exportRelease{false};
}
