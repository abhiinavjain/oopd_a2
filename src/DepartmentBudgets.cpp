#include "bookmgmt/DepartmentBudgets.h"

#include <stdexcept>
#include <utility>

namespace bookmgmt {

DepartmentBudgets::DepartmentBudgets(Catalog& catalog)
    : catalog_(catalog) {}

void DepartmentBudgets::addDepartment(const std::string& name,
                                      Money total,
                                      TaxRates taxRates) {
    if (name.empty()) {
        throw std::invalid_argument("department name must not be empty");
    }

    if (hasDepartment(name)) {
        throw std::invalid_argument("department already exists: " + name);
    }

    Department department;
    department.budget = std::make_unique<Budget>(total);
    department.acquisition = std::make_unique<AcquisitionManager>(
        catalog_, *department.budget, taxRates);

    departments_.emplace(name, std::move(department));
}

bool DepartmentBudgets::hasDepartment(const std::string& name) const {
    return departments_.find(name) != departments_.end();
}

Budget& DepartmentBudgets::budgetFor(const std::string& department) {
    auto it = departments_.find(department);

    if (it == departments_.end()) {
        throw std::invalid_argument("department not found: " + department);
    }

    return *it->second.budget;
}

const Budget& DepartmentBudgets::budgetFor(
    const std::string& department) const {
    auto it = departments_.find(department);

    if (it == departments_.end()) {
        throw std::invalid_argument("department not found: " + department);
    }

    return *it->second.budget;
}

AcquisitionManager& DepartmentBudgets::acquisitionFor(
    const std::string& department) {
    auto it = departments_.find(department);

    if (it == departments_.end()) {
        throw std::invalid_argument("department not found: " + department);
    }

    return *it->second.acquisition;
}

const AcquisitionManager& DepartmentBudgets::acquisitionFor(
    const std::string& department) const {
    auto it = departments_.find(department);

    if (it == departments_.end()) {
        throw std::invalid_argument("department not found: " + department);
    }

    return *it->second.acquisition;
}

const PurchaseRecord& DepartmentBudgets::purchase(
    const std::string& department,
    const std::string& resourceId,
    int quantity) {
    return acquisitionFor(department).purchase(resourceId, quantity);
}

bool DepartmentBudgets::canPurchase(
    const std::string& department,
    const std::string& resourceId,
    int quantity,
    std::string* reason) const {
    if (!hasDepartment(department)) {
        if (reason) {
            *reason = "department not found: " + department;
        }
        return false;
    }

    return acquisitionFor(department).canPurchase(
        resourceId, quantity, reason);
}

std::vector<PurchaseRecord> DepartmentBudgets::processBatch(
    const std::vector<DepartmentPurchaseRequest>& requests) {
    std::vector<PurchaseRecord> results;
    results.reserve(requests.size());

    for (const auto& request : requests) {
        if (!hasDepartment(request.department)) {
            results.push_back(PurchaseRecord{
                0,
                request.resourceId,
                "(unknown)",
                ResourceCategory::Book,
                request.quantity,
                Money{},
                Money{},
                Money{},
                false,
                "department not found: " + request.department
            });
            continue;
        }

        const auto& result = acquisitionFor(request.department).processBatch(
            {{request.resourceId, request.quantity}});

        results.push_back(result.front());
    }

    return results;
}

}  // namespace bookmgmt