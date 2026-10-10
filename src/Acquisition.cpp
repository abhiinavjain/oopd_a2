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

const PurchaseRecord& AcquisitionManager::cancel(int orderNo) {
    auto it = history_.begin();

    while (it != history_.end() && it->orderNo != orderNo) {
        ++it;
    }

    if (it == history_.end()) {
        throw std::invalid_argument("order not found");
    }

    if (!it->approved || it->isCancellation) {
        throw std::invalid_argument(
            "only approved purchases can be cancelled");
    }

    if (it->cancelled) {
        throw std::invalid_argument("purchase already cancelled");
    }

    const std::size_t index =
        static_cast<std::size_t>(it - history_.begin());

    const std::string resourceId = it->resourceId;
    const ResourceCategory category = it->category;
    const int quantity = it->quantity;
    const Money preTaxCost = it->preTaxCost;
    const Money tax = it->tax;
    const Money totalCost = it->cost;

    if (catalog_.holdings(resourceId) < quantity) {
        throw std::invalid_argument(
            "cannot cancel: insufficient holdings");
    }

    // Prepare the cancellation record before changing financial state.
    PurchaseRecord cancellationRecord{
        nextOrderNo_,
        resourceId,
        it->title,
        category,
        quantity,
        preTaxCost,
        tax,
        totalCost,
        false,
        "Refund for order #" + std::to_string(orderNo)
    };

    cancellationRecord.isCancellation = true;
    cancellationRecord.cancelledOrderNo = orderNo;

    // Allocate history capacity before modifying the budget or holdings.
    history_.reserve(history_.size() + 1);

    // Validate and apply the refund.
    budget_.refund(category, quantity, totalCost, resourceId);

    catalog_.addHoldings(resourceId, -quantity);

    history_[index].cancelled = true;
    history_.push_back(std::move(cancellationRecord));
    ++nextOrderNo_;

    refreshTitleUsage(category, resourceId);

    return history_.back();
}

std::vector<PurchaseRecord> AcquisitionManager::processBatch(
    const std::vector<PurchaseRequest>& requests, bool allOrNothing) {

    std::vector<PurchaseRecord> results;
    results.reserve(requests.size());

    // Normal mode: preserve the existing independent-request behavior.
    if (!allOrNothing) {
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

                reason = budget_.check(resource->category(),
                                       request.quantity,
                                       totalCost,
                                       request.resourceId);
            }

            if (reason.empty()) {
                results.push_back(
                    purchase(request.resourceId, request.quantity));
            } else {
                results.push_back(record(resource, request.resourceId,
                                         request.quantity, preTaxCost, tax,
                                         totalCost, false, reason));
            }
        }

        return results;
    }

    // All-or-nothing mode: validate the entire batch using a temporary
    // budget. The real budget, catalog and holdings remain untouched
    // until every request has passed validation.
    Budget simulatedBudget = budget_;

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

            reason = simulatedBudget.check(resource->category(),
                                           request.quantity,
                                           totalCost,
                                           request.resourceId);

            if (reason.empty()) {
                simulatedBudget.commit(resource->category(),
                                       request.quantity,
                                       totalCost,
                                       request.resourceId);
            }
        }

        if (!reason.empty()) {
            // Reject the entire batch. No purchase has been committed
            // to the real budget or catalog.
            for (const auto& rejectedRequest : requests) {
                const Resource* rejectedResource =
                    catalog_.find(rejectedRequest.resourceId);

                results.push_back(record(
                    rejectedResource,
                    rejectedRequest.resourceId,
                    rejectedRequest.quantity,
                    Money{},
                    Money{},
                    Money{},
                    false,
                    "batch rejected: " + reason));
            }

            return results;
        }
    }

    // Every request passed preflight; now commit all purchases.
    for (const auto& request : requests) {
        results.push_back(purchase(request.resourceId, request.quantity));
    }

    return results;
}


void AcquisitionManager::refreshTitleUsage(
    ResourceCategory category, const std::string& resourceId) {
    for (const auto& purchaseRecord : history_) {
        if (purchaseRecord.approved &&
            !purchaseRecord.cancelled &&
            !purchaseRecord.isCancellation &&
            purchaseRecord.category == category &&
            purchaseRecord.resourceId == resourceId) {
            return;
        }
    }

    budget_.releaseTitle(category, resourceId);
}

Money AcquisitionManager::totalSpent() const {
    Money sum;

    for (const auto& purchaseRecord : history_) {
        if (purchaseRecord.approved &&
            !purchaseRecord.cancelled &&
            !purchaseRecord.isCancellation) {
            sum += purchaseRecord.cost;
        }
    }

    return sum;
}



void AcquisitionManager::printReport(std::ostream& os) const {
    os << "Order history (" << history_.size() << " orders)\n";

    for (const auto& purchaseRecord : history_) {
    os << "  #" << std::setw(3) << std::left
       << purchaseRecord.orderNo << " ";

    if (purchaseRecord.isCancellation) {
        os << "CANCELLED (refund for order #"
           << purchaseRecord.cancelledOrderNo << ")  ";
    } else if (purchaseRecord.cancelled) {
        os << "CANCELLED  ";
    } else {
        os << (purchaseRecord.approved ? "APPROVED" : "REJECTED")
           << "  ";
    }

    os << std::setw(6) << purchaseRecord.resourceId
       << " x" << std::setw(3) << purchaseRecord.quantity
       << "  pre-tax: " << purchaseRecord.preTaxCost
       << "  tax: " << purchaseRecord.tax
       << "  total: " << purchaseRecord.cost
       << "  " << purchaseRecord.title;

    if (!purchaseRecord.approved && !purchaseRecord.isCancellation) {
        os << "\n        reason: " << purchaseRecord.reason;
    }

    os << "\n";
}

    os << "Pre-tax total: ";
    Money preTaxTotal;

    for (const auto& purchaseRecord : history_) {
        if (purchaseRecord.approved &&!purchaseRecord.cancelled &&!purchaseRecord.isCancellation) {
            preTaxTotal += purchaseRecord.preTaxCost;
        }
    }

    os << preTaxTotal << "\n";

    Money taxTotal;

    for (const auto& purchaseRecord : history_) {
        if (purchaseRecord.approved &&!purchaseRecord.cancelled &&!purchaseRecord.isCancellation) {
            taxTotal += purchaseRecord.tax;
        }
    }

    os << "Tax total: " << taxTotal << "\n";
    os << "Post-tax total spent: " << totalSpent() << "\n";
}

}  // namespace bookmgmt