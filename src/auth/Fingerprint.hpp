#pragma once

#include "Auth.hpp"
#include "FingerprintRecovery.hpp"

#include <memory>
#include <optional>
#include <string>
#include <sdbus-c++/sdbus-c++.h>

class CFingerprint : public IAuthImplementation {
  public:
    CFingerprint();

    virtual ~CFingerprint();
    virtual eAuthImplementations getImplType() {
        return AUTH_IMPL_FINGERPRINT;
    }
    virtual void                       init();
    virtual void                       handleInput(const std::string& input);
    virtual bool                       checkWaiting();
    virtual std::optional<std::string> getLastFailText();
    virtual std::optional<std::string> getLastPrompt();
    virtual void                       terminate();

  private:
    struct SDBUSState {
        std::unique_ptr<sdbus::IProxy> bus;
        std::unique_ptr<sdbus::IProxy> device;

        bool                           abort        = false;
        bool                           done         = false;
        int                            retries      = 0;
        int                            claimRetries = 0;
        bool                           sleeping     = false;
        bool                           verifying    = false;
        bool                           recovering   = false;
        CFingerprintRecovery           recovery;
    } m_sDBUSState;

    std::string m_sFingerprintReady;
    std::string m_sFingerprintPresent;

    std::string m_sPrompt{""};
    std::string m_sFailureReason{""};

    void        handleVerifyStatus(const std::string& result, const bool done);

    bool        createDeviceProxy();
    bool        scheduleRecovery(const std::string& reason);
    void        recover();
    void        claimDevice();
    void        startVerify(bool isRetry = false);
    bool        stopVerify();
    bool        releaseDevice();
};
