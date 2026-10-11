#pragma once

#include <map>
#include <string>
#include <utility>

#include "bookmgmt/Catalog.h"

namespace bookmgmt {

class LendingManager {
public:
    explicit LendingManager(Catalog& catalog);

    // Borrow and return physical resources.
    void borrow(const std::string& patronId, const std::string& resourceId);
    void returnItem(const std::string& patronId, const std::string& resourceId);

    // Open and close sessions on electronic resources.
    void openSession(const std::string& patronId, const std::string& resourceId);
    void closeSession(const std::string& patronId, const std::string& resourceId);

    // Number of copies currently borrowed by a patron.
    int borrowedCount(const std::string& patronId,
                      const std::string& resourceId) const;

    // Number of currently open sessions for a patron and resource.
    int sessionCount(const std::string& patronId,
                     const std::string& resourceId) const;

    // Total active loans or sessions for a resource.
    int totalBorrowed(const std::string& resourceId) const;
    int totalSessions(const std::string& resourceId) const;

private:
    using PatronResource = std::pair<std::string, std::string>;

    Catalog& catalog_;
    std::map<PatronResource, int> borrowed_;
    std::map<PatronResource, int> sessions_;

    static void validatePatronId(const std::string& patronId);
};

}  // namespace bookmgmt
