#include "Observer.h"
#include <iostream>

namespace skybag {

PassengerObserver::PassengerObserver(std::string passengerName, bool printToConsole)
    : passengerName_(std::move(passengerName)),
      printToConsole_(printToConsole) {}

void PassengerObserver::onBagEvent(const NotificationRecord& record) {
    inbox_.push_back(record);
    if (printToConsole_) {
        std::cout << "  [Notify -> " << passengerName_ << " | " << record.flightNumber << "] "
                  << record.bagId << " @ " << toString(record.checkpoint)
                  << ": " << record.message << "\n";
    }
}

const std::string& PassengerObserver::getPassengerName() const {
    return passengerName_;
}

const std::vector<NotificationRecord>& PassengerObserver::getInbox() const {
    return inbox_;
}

CallbackObserver::CallbackObserver(Callback cb)
    : callback_(std::move(cb)) {}

void CallbackObserver::onBagEvent(const NotificationRecord& record) {
    if (callback_) {
        callback_(record);
    }
}

} 
