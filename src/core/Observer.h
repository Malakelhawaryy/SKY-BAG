#pragma once

#include "Types.h"
#include <functional>
#include <string>
#include <vector>

namespace skybag {

// OBSERVER PATTERN:

class IBagObserver {
public:
    virtual ~IBagObserver() = default;
    virtual void onBagEvent(const NotificationRecord& record) = 0;
};

// Passenger notification subscriber that stores personal notifications and optionally prints to console.
class PassengerObserver : public IBagObserver {
public:
    explicit PassengerObserver(std::string passengerName, bool printToConsole = false);

    void onBagEvent(const NotificationRecord& record) override;
    const std::string& getPassengerName() const;
    const std::vector<NotificationRecord>& getInbox() const;

private:
    std::string passengerName_;
    bool printToConsole_;
    std::vector<NotificationRecord> inbox_;
};

// Generic callback observer (used by the GUI or custom channels like SMS/Email/Push)
class CallbackObserver : public IBagObserver {
public:
    using Callback = std::function<void(const NotificationRecord&)>;
    explicit CallbackObserver(Callback cb);

    void onBagEvent(const NotificationRecord& record) override;

private:
    Callback callback_;
};

} 
