#include "BagDecorator.h"
#include <algorithm>

namespace skybag {

BagDecorator::BagDecorator(std::unique_ptr<IBag> inner)
    : inner_(std::move(inner)) {}

std::string BagDecorator::getId() const { return inner_->getId(); }
std::string BagDecorator::getPassengerName() const { return inner_->getPassengerName(); }
std::string BagDecorator::getFlightNumber() const { return inner_->getFlightNumber(); }
double BagDecorator::getWeightKg() const { return inner_->getWeightKg(); }
BagType BagDecorator::getType() const { return inner_->getType(); }

std::vector<HandlingTag> BagDecorator::getTags() const { return inner_->getTags(); }
bool BagDecorator::hasTag(HandlingTag tag) const { return inner_->hasTag(tag); }
int BagDecorator::getPriorityScore() const { return inner_->getPriorityScore(); }
int BagDecorator::getExtraHandlingMinutes() const { return inner_->getExtraHandlingMinutes(); }
bool BagDecorator::requiresInspectionHold() const { return inner_->requiresInspectionHold(); }
std::string BagDecorator::getHandlingNotes() const { return inner_->getHandlingNotes(); }
std::string BagDecorator::describe() const { return inner_->describe(); }


PriorityTagDecorator::PriorityTagDecorator(std::unique_ptr<IBag> inner)
    : BagDecorator(std::move(inner)) {}

std::vector<HandlingTag> PriorityTagDecorator::getTags() const {
    auto tags = inner_->getTags();
    if (std::find(tags.begin(), tags.end(), HandlingTag::Priority) == tags.end()) {
        tags.push_back(HandlingTag::Priority);
    }
    return tags;
}

bool PriorityTagDecorator::hasTag(HandlingTag tag) const {
    return tag == HandlingTag::Priority || inner_->hasTag(tag);
}

int PriorityTagDecorator::getPriorityScore() const {
    return inner_->getPriorityScore() + 10;
}

int PriorityTagDecorator::getExtraHandlingMinutes() const {
    
    return std::max(0, inner_->getExtraHandlingMinutes() - 3);
}

std::string PriorityTagDecorator::getHandlingNotes() const {
    return inner_->getHandlingNotes() + " + Express Priority Lane";
}

std::string PriorityTagDecorator::describe() const {
    return inner_->describe() + " [PRIORITY]";
}


FragileTagDecorator::FragileTagDecorator(std::unique_ptr<IBag> inner)
    : BagDecorator(std::move(inner)) {}

std::vector<HandlingTag> FragileTagDecorator::getTags() const {
    auto tags = inner_->getTags();
    if (std::find(tags.begin(), tags.end(), HandlingTag::Fragile) == tags.end()) {
        tags.push_back(HandlingTag::Fragile);
    }
    return tags;
}

bool FragileTagDecorator::hasTag(HandlingTag tag) const {
    return tag == HandlingTag::Fragile || inner_->hasTag(tag);
}

int FragileTagDecorator::getExtraHandlingMinutes() const {
    return inner_->getExtraHandlingMinutes() + 3;
}

std::string FragileTagDecorator::getHandlingNotes() const {
    return inner_->getHandlingNotes() + " + Shock-Safe Fragile Handling";
}

std::string FragileTagDecorator::describe() const {
    return inner_->describe() + " [FRAGILE]";
}


HoldForInspectionDecorator::HoldForInspectionDecorator(std::unique_ptr<IBag> inner)
    : BagDecorator(std::move(inner)) {}

std::vector<HandlingTag> HoldForInspectionDecorator::getTags() const {
    auto tags = inner_->getTags();
    if (std::find(tags.begin(), tags.end(), HandlingTag::HoldForInspection) == tags.end()) {
        tags.push_back(HandlingTag::HoldForInspection);
    }
    return tags;
}

bool HoldForInspectionDecorator::hasTag(HandlingTag tag) const {
    return tag == HandlingTag::HoldForInspection || inner_->hasTag(tag);
}

int HoldForInspectionDecorator::getExtraHandlingMinutes() const {
    return inner_->getExtraHandlingMinutes() + 10;
}

bool HoldForInspectionDecorator::requiresInspectionHold() const {
    return true;
}

std::string HoldForInspectionDecorator::getHandlingNotes() const {
    return inner_->getHandlingNotes() + " + Secondary Security Inspection Hold";
}

std::string HoldForInspectionDecorator::describe() const {
    return inner_->describe() + " [HOLD-INSPECT]";
}

std::unique_ptr<IBag> applyHandlingTag(std::unique_ptr<IBag> bag, HandlingTag tag) {
    if (!bag || bag->hasTag(tag)) {
        return bag;
    }
    switch (tag) {
        case HandlingTag::Priority:
            return std::make_unique<PriorityTagDecorator>(std::move(bag));
        case HandlingTag::Fragile:
            return std::make_unique<FragileTagDecorator>(std::move(bag));
        case HandlingTag::HoldForInspection:
            return std::make_unique<HoldForInspectionDecorator>(std::move(bag));
    }
    return bag;
}

} 
