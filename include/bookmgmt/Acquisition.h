#pragma once
// AcquisitionManager: turns purchase requests into orders, enforcing the
// Budget's quotas, updating Catalog holdings and keeping an order history.

#include <iosfwd>
#include <string>
#include <vector>
#include <map>

#include "bookmgmt/Budget.h"
#include "bookmgmt/Catalog.h"

namespace bookmgmt {

struct PurchaseRequest {
    std::string resourceId;
    int quantity;  // copies for print, seats for electronic
};

struct VendorOffer {
    std::string vendor;
    Money unitPrice;
};



struct PurchaseRecord {
    int orderNo;
    std::string resourceId;
    std::string title;
    std::string vendor;
    ResourceCategory category;
    int quantity;

    Money preTaxCost;
    Money tax;
    Money cost;  // Final cost, including tax.

    bool approved;
    std::string reason;

    // for que 8
    bool cancelled = false;
    int cancelledOrderNo = 0;
    bool isCancellation = false;
};
struct TaxRates {
    double printPercent = 0.0;
    double electronicPercent = 0.0;
};

class AcquisitionManager {
public:
    AcquisitionManager(Catalog& catalog, Budget& budget, TaxRates taxRates = {});
    // Q12: Register vendor offers and inspect the cheapest offer.
    void addVendorOffer(const std::string& resourceId,
                        const std::string& vendor,
                        Money unitPrice);

    const std::vector<VendorOffer>& vendorOffers(
        const std::string& resourceId) const;

    std::string cheapestVendor(const std::string& resourceId) const;
    void setTaxRates(TaxRates taxRates);
    TaxRates taxRates() const { return taxRates_; }

    Money taxFor(const std::string& id, int quantity) const;
    Money quoteAfterTax(const std::string& id, int quantity) const;

    // Price of a request without buying anything. Throws NotFoundError.
    Money quote(const std::string& id, int quantity) const;

    // True if the purchase would be approved; if not, `reason` explains why.
    bool canPurchase(const std::string& id, int quantity,
                     std::string* reason = nullptr) const;

    // Buys immediately. Throws NotFoundError, QuotaExceededError,
    // BudgetExceededError or std::invalid_argument. On success the budget
    // and holdings are updated and the record is added to history.
    const PurchaseRecord& purchase(const std::string& id, int quantity);

    // Cancels an approved purchase and records the refund in history.
    // The original purchase record is preserved.
    const PurchaseRecord& cancel(int orderNo);
        // Processes requests in order.
    // If allOrNothing is true, no purchases occur if any request is rejected.
    // Otherwise, each request is approved or rejected independently.
    std::vector<PurchaseRecord> processBatch( const std::vector<PurchaseRequest>& reqs, bool allOrNothing = false);
    const std::vector<PurchaseRecord>& history() const { return history_; }
    Money totalSpent() const;

    void printReport(std::ostream& os) const;

private:
    Money costForVendor(const Resource& resource,int quantity,Money unitPrice) const;
    PurchaseRecord& record(const Resource* resource, const std::string& id, int quantity, Money preTaxCost, Money tax, Money totalCost, bool approved, std::string reason);

    void refreshTitleUsage(ResourceCategory category, const std::string& resourceId);

    Catalog& catalog_;
    Budget& budget_;
    TaxRates taxRates_;
    std::map<std::string, std::vector<VendorOffer>> vendorOffers_;
    std::vector<PurchaseRecord> history_;
    int nextOrderNo_ = 1;
};



}  // namespace bookmgmt
