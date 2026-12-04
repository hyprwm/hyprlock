#pragma once

#include <chrono>
#include <optional>

// How often, and after how long, the fingerprint session is rebuilt after the
// reader or fprintd fails while locked: a transfer that times out after resume,
// a reader that re-enumerated, fprintd restarting. Free of D-Bus so it can be
// tested on its own.
class CFingerprintRecovery {
  public:
    static constexpr int                       MAX_ATTEMPTS = 3;
    static constexpr std::chrono::milliseconds BASE_DELAY{1000};

    // The delay before the next attempt (1 s, 2 s, 4 s), or nullopt once the attempts are used up.
    std::optional<std::chrono::milliseconds> next() {
        if (m_attempts >= MAX_ATTEMPTS)
            return std::nullopt;

        return BASE_DELAY * (1 << m_attempts++);
    }

    // The reader answered a scan, or the system woke up: a later failure starts over.
    void reset() {
        m_attempts = 0;
    }

    int attempts() const {
        return m_attempts;
    }

    bool exhausted() const {
        return m_attempts >= MAX_ATTEMPTS;
    }

  private:
    int m_attempts = 0;
};
