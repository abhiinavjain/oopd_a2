#include "bookmgmt/Acquisition.h"

#include <cmath>
#include <iomanip>
#include <ostream>
#include <stdexcept>
#include <utility>

#include "bookmgmt/Exceptions.h"

namespace bookmgmt {

AcquisitionManager::AcquisitionManager(Catalog& catalog, Budget& budget,
                                       TaxRates taxRates)
    : catalog_(catalog), budget_(budget) {
    setTaxRates(taxRates);
}

void AcquisitionManager::setTaxRates(TaxRates taxRates) {
    if (!std::isfinite(taxRates.printPercent) ||
        !std::isfinite(taxRates.electronicPercent) ||
        taxRates.printPercent < 0.0 ||
        taxRates.electronicPercent < 0.0) {
        throw std::invalid_argument(
            "tax rates must be finite and non-negative");
    }

    taxRates_ = taxRates;
}

Money AcquisitionManager::quote(const std::string& id, int quantity) const {
    return catalog_.get(id).costFor(quantity);
}

Money AcquisitionManager::taxFor(const std::string& id, int quantity) const {
    const Resource& resource = catalog_.get(id);
    const Money preTaxCost = resource.costFor(quantity);

    const double rate = resource.isDigital()
                            ? taxRates_.electronicPercent
                            : taxRates_.printPercent;

    const auto taxMinor = static_cast<std::int64_t>(
        std::round(static_cast<long double>(preTaxCost.minorUnits()) *
                   static_cast<long double>(rate) / 100.0L));

    return Money::fromMinor(taxMinor);
}

Money AcquisitionManager::quoteAfterTax(const std::string& id,
                                        int quantity) const {
    return quote(id, quantity) + taxFor(id, quantity);
}

bool AcquisitionManager::canPurchase(const std::string& id, int quantity,
                                     std::string* reason) const {
    std::string why;

    if (const Resource* resource = catalog_.find(id)) {
        if (quantity <= 0) {
            why = "quantity must be positive";
        } else {
            const Money preTaxCost = resource->costFor(quantity);
            const Money tax = taxFor(id, quantity);
            const Money totalCost = preTaxCost + tax;

            why = budget_.check(resource->category(), quantity, totalCost, id);
        }
    } else {
        why = "resource not found: " + id;
    }

    if (reason) {
        *reason = why;
    }

    return why.empty();
}

PurchaseRecord& AcquisitionManager::record(
    const Resource* resource, const std::string& id, int quantity,
    Money preTaxCost, Money tax, Money totalCost, bool approved,
    std::string reason) {
    history_.push_back(PurchaseRecord{
        nextOrderNo_++,
        id,
        resource ? resource->title() : std::string("(unknown)"),
        resource ? resource->category() : ResourceCategory::Book,
        quantity,
        preTaxCost,
        tax,
        totalCost,
        approved,
        std::move(reason)});

    return history_.back();
}

const PurchaseRecord& AcquisitionManager::purchase(const std::string& id,
                                                    int quantity) {
    const Resource& resource = catalog_.get(id);

    const Money preTaxCost = resource.costFor(quantity);
    const Money tax = taxFor(id, quantity);
    const Money totalCost = preTaxCost + tax;

    budget_.commit(resource.category(), quantity, totalCost, id);
    catalog_.addHoldings(id, quantity);

    return record(&resource, id, quantity, preTaxCost, tax, totalCost, true, {});
}

std::vector<PurchaseRecord> AcquisitionManager::processBatch(
    const std::vector<PurchaseRequest>& requests) {
    std::vector<PurchaseRecord> results;
    results.reserve(requests.size());

    for (const auto& request : requests) {
        const Resource* resource = catalog_.find(request.resourceId);

        Money preTaxCost;
        Money tax;
        Money totalCost;
        std::string reason;

        if (!resource) {
            reason = "resource not found: " + request.resourceId;
        } else if (request.quantity <= 0) {
            reason = "quantity must be positive";
        } else {
            preTaxCost = resource->costFor(request.quantity);
            tax = taxFor(request.resourceId, request.quantity);
            totalCost = preTaxCost + tax;

            reason = budget_.check(resource->category(), request.quantity,
                       totalCost, request.resourceId);
        }

        if (reason.empty()) {
            results.push_back(purchase(request.resourceId, request.quantity));
        } else {
            results.push_back(record(resource, request.resourceId,
                                     request.quantity, preTaxCost, tax,
                                     totalCost, false, reason));
        }
    }

    return results;
}

Money AcquisitionManager::totalSpent() const {
    Money sum;

    for (const auto& purchaseRecord : history_) {
        if (purchaseRecord.approved) {
            sum += purchaseRecord.cost;
        }
    }

    return sum;
}

void AcquisitionManager::printReport(std::ostream& os) const {
    os << "Order history (" << history_.size() << " orders)\n";

    for (const auto& purchaseRecord : history_) {
        os << "  #" << std::setw(3) << std::left
           << purchaseRecord.orderNo << " "
           << (purchaseRecord.approved ? "APPROVED" : "REJECTED") << "  "
           << std::setw(6) << purchaseRecord.resourceId
           << " x" << std::setw(3) << purchaseRecord.quantity
           << "  pre-tax: " << purchaseRecord.preTaxCost
           << "  tax: " << purchaseRecord.tax
           << "  total: " << purchaseRecord.cost
           << "  " << purchaseRecord.title;

        if (!purchaseRecord.approved) {
            os << "\n        reason: " << purchaseRecord.reason;
        }

        os << "\n";
    }

    os << "Pre-tax total: ";
    Money preTaxTotal;

    for (const auto& purchaseRecord : history_) {
        if (purchaseRecord.approved) {
            preTaxTotal += purchaseRecord.preTaxCost;
        }
    }

    os << preTaxTotal << "\n";

    Money taxTotal;

    for (const auto& purchaseRecord : history_) {
        if (purchaseRecord.approved) {
            taxTotal += purchaseRecord.tax;
        }
    }

    os << "Tax total: " << taxTotal << "\n";
    os << "Post-tax total spent: " << totalSpent() << "\n";
}

}  // namespace bookmgmt