#pragma once

#include <map>
#include <memory>
#include <string>
#include <vector>

#include "bookmgmt/Acquisition.h"
#include "bookmgmt/Budget.h"
#include "bookmgmt/Catalog.h"

namespace bookmgmt {

struct DepartmentPurchaseRequest {
    std::string department;
    std::string resourceId;
    int quantity;
};

class DepartmentBudgets {
public:
    explicit DepartmentBudgets(Catalog& catalog);

    void addDepartment(const std::string& name, Money total,
                       TaxRates taxRates = {});

    bool hasDepartment(const std::string& name) const;

    Budget& budgetFor(const std::string& department);
    const Budget& budgetFor(const std::string& department) const;

    AcquisitionManager& acquisitionFor(const std::string& department);
    const AcquisitionManager& acquisitionFor(
        const std::string& department) const;

    const PurchaseRecord& purchase(const std::string& department,
                                   const std::string& resourceId,
                                   int quantity);

    bool canPurchase(const std::string& department,
                     const std::string& resourceId,
                     int quantity,
                     std::string* reason = nullptr) const;

    std::vector<PurchaseRecord> processBatch(
        const std::vector<DepartmentPurchaseRequest>& requests);

private:
    struct Department {
        std::unique_ptr<Budget> budget;
        std::unique_ptr<AcquisitionManager> acquisition;
    };

    Catalog& catalog_;
    std::map<std::string, Department> departments_;
};

}  // namespace bookmgmt