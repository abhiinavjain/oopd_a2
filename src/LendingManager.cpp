#include "bookmgmt/LendingManager.h"

#include <stdexcept>

#include "bookmgmt/ElectronicResource.h"

namespace bookmgmt {

LendingManager::LendingManager(Catalog& catalog) : catalog_(catalog) {}

void LendingManager::validatePatronId(const std::string& patronId) {
    if (patronId.empty()) {
        throw std::invalid_argument("patron ID cannot be empty");
    }
}

void LendingManager::borrow(const std::string& patronId,
                            const std::string& resourceId) {
    validatePatronId(patronId);

    const Resource& resource = catalog_.get(resourceId);

    if (dynamic_cast<const ElectronicResource*>(&resource) != nullptr) {
        throw std::invalid_argument(
            "electronic resources require opening a session");
    }

    int activeLoans = totalBorrowed(resourceId);

    if (activeLoans >= catalog_.holdings(resourceId)) {
        throw std::runtime_error("no physical copies available: " + resourceId);
    }

    ++borrowed_[{patronId, resourceId}];
}

void LendingManager::returnItem(const std::string& patronId,
                                const std::string& resourceId) {
    validatePatronId(patronId);

    // Also verifies that the resource exists.
    const Resource& resource = catalog_.get(resourceId);

    if (dynamic_cast<const ElectronicResource*>(&resource) != nullptr) {
        throw std::invalid_argument(
            "electronic resources require closing a session");
    }

    auto it = borrowed_.find({patronId, resourceId});

    if (it == borrowed_.end() || it->second == 0) {
        throw std::runtime_error("patron has no borrowed copy: " + resourceId);
    }

    --it->second;

    if (it->second == 0) {
        borrowed_.erase(it);
    }
}

void LendingManager::openSession(const std::string& patronId,
                                 const std::string& resourceId) {
    validatePatronId(patronId);

    const Resource& resource = catalog_.get(resourceId);

    if (dynamic_cast<const ElectronicResource*>(&resource) == nullptr) {
        throw std::invalid_argument(
            "physical resources cannot have electronic sessions");
    }

    if (totalSessions(resourceId) >= catalog_.holdings(resourceId)) {
        throw std::runtime_error("no electronic seats available: " + resourceId);
    }

    ++sessions_[{patronId, resourceId}];
}

void LendingManager::closeSession(const std::string& patronId,
                                  const std::string& resourceId) {
    validatePatronId(patronId);

    const Resource& resource = catalog_.get(resourceId);

    if (dynamic_cast<const ElectronicResource*>(&resource) == nullptr) {
        throw std::invalid_argument(
            "physical resources cannot have electronic sessions");
    }

    auto it = sessions_.find({patronId, resourceId});

    if (it == sessions_.end() || it->second == 0) {
        throw std::runtime_error("patron has no open session: " + resourceId);
    }

    --it->second;

    if (it->second == 0) {
        sessions_.erase(it);
    }
}

int LendingManager::borrowedCount(const std::string& patronId,
                                  const std::string& resourceId) const {
    auto it = borrowed_.find({patronId, resourceId});
    return it == borrowed_.end() ? 0 : it->second;
}

int LendingManager::sessionCount(const std::string& patronId,
                                 const std::string& resourceId) const {
    auto it = sessions_.find({patronId, resourceId});
    return it == sessions_.end() ? 0 : it->second;
}

int LendingManager::totalBorrowed(const std::string& resourceId) const {
    int total = 0;

    for (const auto& entry : borrowed_) {
        if (entry.first.second == resourceId) {
            total += entry.second;
        }
    }

    return total;
}

int LendingManager::totalSessions(const std::string& resourceId) const {
    int total = 0;

    for (const auto& entry : sessions_) {
        if (entry.first.second == resourceId) {
            total += entry.second;
        }
    }

    return total;
}

}  // namespace bookmgmt
