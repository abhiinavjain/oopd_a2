// Demo: builds a small catalog, sets a budget with per-category quotas,
// and runs a batch of purchase requests through the acquisition manager.

#include <iostream>

#include "bookmgmt/bookmgmt.h"

using namespace bookmgmt;

int main() {
    Catalog catalog;

    catalog.emplace<Book>("B001", "Clean Code", std::vector<std::string>{"Robert C. Martin"},
                          "978-0132350884", "Prentice Hall", 2008, Money::of(450));
    catalog.emplace<Book>("B002", "The C++ Programming Language",
                          std::vector<std::string>{"Bjarne Stroustrup"}, "978-0321563842",
                          "Addison-Wesley", 2013, Money::of(1200), 4, Binding::Hardcover);
    catalog.emplace<ElectronicResource>("R001", "IEEE Xplore Digital Library", "IEEE", 2026,
                                        Money::of(150), "https://ieeexplore.example",
                                        LicenseModel::AnnualSubscription, Money::of(2000));
    catalog.emplace<ElectronicResource>("R002", "MATLAB Campus Licence", "MathWorks", 2026,
                                        Money::of(400), "https://licensing.example/matlab",
                                        LicenseModel::Perpetual);

    catalog.emplace<Journal>("J001", "ACM Computing Surveys",
                            "0360-0300", 4, "ACM", 2026,
                            Money::of(500), 2);

    catalog.emplace<EBook>("E001", "Modern C++",
                        std::vector<std::string>{"Author A", "Author B"},
                        "978-1234567890",
                        FileFormat::EPUB,
                        true,
                        "Tech Publisher",
                        2026,
                        Money::of(100),
                        "https://example.com/ebook",
                        LicenseModel::AnnualSubscription,
                        Money::of(50));
    catalog.emplace<AudioBook>(
    "A001",
    "The Alchemist",
    "John Smith",
    240,
    "Audio Publisher",
    2026,
    Money::of(80),
    "https://example.com/audiobook",
    LicenseModel::AnnualSubscription,
    Money::of(20));

    catalog.emplace<Thesis>(
        "T001",
        "Distributed Systems Research",
        "IIIT Delhi",
        "M.Tech",
        "Dr. ABC",
        "IIIT Delhi",
        2026);

    for (const Resource* r : catalog.all()) std::cout << r->summary() << "\n";

    catalog.emplace<Book>(
    "B003",
    "Design Patterns",
    std::vector<std::string>{
        "Erich Gamma",
        "Richard Helm",
        "Ralph Johnson",
        "John Vlissides"
    },
    "ISBN-DP",
    "Addison-Wesley",
    1994,
    Money::of(1000),
    1,
    Binding::Hardcover);
    std::cout << "=== Catalog ===\n";
    for (const Resource* r : catalog.all()){
        std::cout << r->summary() << "\n";
    }

    std::cout << "\n=== Details of R001 ===\n" << catalog.get("R001");
    std::cout << "\n=== Details of E001 ===\n" << catalog.get("E001");
    std::cout << "\n=== Details of A001 ===\n" << catalog.get("A001");
    std::cout << "\n=== Details of T001 ===\n" << catalog.get("T001");
        // Q13: Search the catalog by author, ISBN/ISSN, and publication year.
    std::cout << "\n\n=== Q13: Catalog Search ===\n";

    std::cout << "\n--- Search by author: Robert C. Martin ---\n";
    for (const Resource* r : catalog.searchAuthor("Robert C. Martin")) {
        std::cout << r->summary() << "\n";
    }

    std::cout << "\n--- Search by ISBN: 978-0132350884 ---\n";
    for (const Resource* r : catalog.searchIsbnIssn("978-0132350884")) {
        std::cout << r->summary() << "\n";
    }

    std::cout << "\n--- Search by ISSN: 0360-0300 ---\n";
    for (const Resource* r : catalog.searchIsbnIssn("0360-0300")) {
        std::cout << r->summary() << "\n";
    }

    std::cout << "\n--- Resources published from 1990 to 2015 ---\n";
    for (const Resource* r : catalog.searchPublicationYears(1990, 2015)) {
        std::cout << r->summary() << "\n";
    }

    Budget budget(Money::of(20000));
    budget.setQuota(ResourceCategory::Book, {10, Money::of(8000)});
    budget.setQuota(ResourceCategory::ElectronicResource, {40, Money::of(12000)});
    budget.setQuota(ResourceCategory::EBook, {20, Money::of(5000)});
    AcquisitionManager acq(catalog, budget);

    std::cout << "\n=== Quotes ===\n";
    std::cout << "5 copies of B002  = " << acq.quote("B002", 5) << "\n";
    std::cout << "20 seats of R001  = " << acq.quote("R001", 20) << "  (incl. platform fee)\n";
    std::cout << "5 seats of E001  = " << acq.quote("E001", 5) << "  (incl. platform fee)\n";
    std::cout << "5 seats of A001    = " << acq.quote("A001", 5) << "  (incl. platform fee)\n";
    std::cout << "5 copies of T001   = " << acq.quote("T001", 5) << "\n";
    std::cout << "5 copies of B003  = " << acq.quote("B003", 5)<< "  (hardcover +20%)\n";
    acq.processBatch({
    {"B001", 4},   // 1800  ok
    {"B002", 4},   // 5760  ok -> book spend 7560
    {"B001", 1},   // 450   rejected: book spend quota (440 left)
    {"R001", 20},  // 5000  ok
    {"R002", 25},  // 10000 rejected: e-resource unit quota (20 seats left)
    {"R002", 15},  // 6000  ok -> e-resource spend 11000
    {"R002", 5},   // 2000  rejected: e-resource spend quota (1000 left)
    {"X999", 1},   // rejected: unknown id
});

    std::cout << "\n=== Acquisition report ===\n";
    acq.printReport(std::cout);

    std::cout << "\n=== Budget ===\n";
    budget.print(std::cout);

    std::cout << "\n=== Holdings ===\n";

    // Direct purchase: errors are reported with exceptions
    std::cout << "\n=== Direct purchase that breaks a quota ===\n";
    try {
        acq.purchase("B002", 1);
    } catch (const QuotaExceededError& e) {
        std::cout << "QuotaExceededError: " << e.what() << "\n";
    }

        // Q9: Independent budgets for different departments.
    std::cout << "\n=== Q9: Department Budgets ===\n";

    DepartmentBudgets departments(catalog);

    departments.addDepartment("Computer Science", Money::of(10000));
    departments.addDepartment("Physics", Money::of(5000));

    // Set independent category quotas for each department.
    departments.budgetFor("Computer Science")
        .setQuota(ResourceCategory::Book, {10, Money::of(6000)});

    departments.budgetFor("Physics")
        .setQuota(ResourceCategory::Book, {5, Money::of(2000)});

    // Requests explicitly identify the department being charged.
    auto departmentResults = departments.processBatch({
    {"Computer Science", "B001", 2},
    {"Physics", "B003", 1},
    {"Computer Science", "B002", 1},
    {"Physics", "B001", 1},
    {"Physics", "B003", 1}
    });

    for (const auto& record : departmentResults) {
        std::cout << "Resource: " << record.resourceId
                  << " | Quantity: " << record.quantity
                  << " | Approved: "
                  << (record.approved ? "Yes" : "No")
                  << " | Cost: " << record.cost
                  << " | Reason: " << record.reason << "\n";
    }

    std::cout << "\n--- Computer Science Budget ---\n";
    departments.budgetFor("Computer Science").print(std::cout);

    std::cout << "\n--- Physics Budget ---\n";
    departments.budgetFor("Physics").print(std::cout);

    std::cout << "\n--- Computer Science Acquisition Report ---\n";
    departments.acquisitionFor("Computer Science").printReport(std::cout);

    std::cout << "\n--- Physics Acquisition Report ---\n";
    departments.acquisitionFor("Physics").printReport(std::cout);


        // Q10: Year-end budget rollover
    std::cout << "\n=== Q10: Year-end Budget Rollover ===\n";

    Budget currentYear(Money::of(10000));

    // Simulate spending during the current year.
    currentYear.commit(ResourceCategory::Book, 1, Money::of(6000));

    std::cout << "Current year's budget:\n";
    currentYear.print(std::cout);

    // Carry forward 50% of the unspent amount.
    const double carryForwardPercentage = 50.0;
    Budget nextYear = currentYear.createNextYear(carryForwardPercentage);

    std::cout << "\nCarry-forward percentage: "
              << carryForwardPercentage << "%\n";
    std::cout << "Next year's budget:\n";
    nextYear.print(std::cout);

        // Q11: All-or-nothing batch processing.
    std::cout << "\n=== Q11: All-or-Nothing Batch Processing ===\n";

    Catalog atomicCatalog;

    atomicCatalog.emplace<Book>(
        "AT001", "Atomic Book 1",
        std::vector<std::string>{"Author"}, "ISBN-AT001", "Publisher",
        2026, Money::of(100));

    atomicCatalog.emplace<Book>(
        "AT002", "Atomic Book 2",
        std::vector<std::string>{"Author"}, "ISBN-AT002", "Publisher",
        2026, Money::of(200));

    Budget atomicBudget(Money::of(500));
    AcquisitionManager atomicAcq(atomicCatalog, atomicBudget);

    // Example 1: Every request is valid, so the entire batch succeeds.
    std::cout << "\n--- Successful batch ---\n";

    auto successfulBatch = atomicAcq.processBatch(
        {{"AT001", 1}, {"AT002", 1}}, true);

    for (const auto& record : successfulBatch) {
        std::cout << record.resourceId
                  << " | Approved: "
                  << (record.approved ? "Yes" : "No")
                  << " | Cost: " << record.cost << "\n";
    }

    std::cout << "Budget spent: " << atomicBudget.spent() << "\n";

    // Example 2: One invalid request rejects the entire batch.
    std::cout << "\n--- Rejected batch ---\n";

    Catalog rejectedCatalog;

    rejectedCatalog.emplace<Book>(
        "AT003", "Atomic Book 3",
        std::vector<std::string>{"Author"}, "ISBN-AT003", "Publisher",
        2026, Money::of(100));

    Budget rejectedBudget(Money::of(500));
    AcquisitionManager rejectedAcq(rejectedCatalog, rejectedBudget);

    auto rejectedBatch = rejectedAcq.processBatch(
        {{"AT003", 1}, {"MISSING", 1}}, true);

    for (const auto& record : rejectedBatch) {
        std::cout << record.resourceId
                  << " | Approved: "
                  << (record.approved ? "Yes" : "No")
                  << " | Reason: " << record.reason << "\n";
    }

    std::cout << "Budget spent: " << rejectedBudget.spent() << "\n";
    std::cout << "AT003 holdings: "
              << rejectedCatalog.holdings("AT003") << "\n";

        // Q12: Vendors — automatically purchase from the cheapest vendor.
    std::cout << "\n=== Q12: Vendor Selection ===\n";

    Catalog vendorCatalog;

    vendorCatalog.emplace<Book>(
        "V001",
        "Vendor Demonstration Book",
        std::vector<std::string>{"Demo Author"},
        "ISBN-V001",
        "Demo Publisher",
        2026,
        Money::of(100));

    Budget vendorBudget(Money::of(1000));
    AcquisitionManager vendorAcq(vendorCatalog, vendorBudget);

    vendorAcq.addVendorOffer("V001", "Vendor A", Money::of(120));
    vendorAcq.addVendorOffer("V001", "Vendor B", Money::of(80));
    vendorAcq.addVendorOffer("V001", "Vendor C", Money::of(100));

    std::cout << "Available vendors:\n";
    for (const auto& offer : vendorAcq.vendorOffers("V001")) {
        std::cout << "  " << offer.vendor
                  << " - " << offer.unitPrice << " per copy\n";
    }

    std::cout << "Cheapest vendor: "
              << vendorAcq.cheapestVendor("V001") << "\n";

    std::cout << "Quote for 2 copies: "
              << vendorAcq.quote("V001", 2) << "\n";

    const auto& vendorRecord = vendorAcq.purchase("V001", 2);

    std::cout << "Purchase approved: "
              << (vendorRecord.approved ? "Yes" : "No") << "\n";

    std::cout << "\n--- Vendor Acquisition Report ---\n";
    vendorAcq.printReport(std::cout);


    // Q14: Lending management for physical and electronic resources.
    std::cout << "\n=== Q14: Lending Management ===\n";

    Catalog lendingCatalog;

    lendingCatalog.emplace<Book>(
        "L001", "Lending Demonstration Book",
        std::vector<std::string>{"Demo Author"}, "ISBN-L001",
        "Demo Publisher", 2026, Money::of(500));
    lendingCatalog.addHoldings("L001", 2);

    lendingCatalog.emplace<ElectronicResource>(
        "L002", "Digital Library", "Demo Publisher", 2026,
        Money::of(100), "https://example.com");
    lendingCatalog.addHoldings("L002", 1);

    LendingManager lending(lendingCatalog);

    // Borrow a physical copy.
    lending.borrow("P001", "L001");
    std::cout << "P001 borrowed L001.\n";
    std::cout << "Physical copies borrowed: "
              << lending.totalBorrowed("L001") << "/"
              << lendingCatalog.holdings("L001") << "\n";

    // Return the copy.
    lending.returnItem("P001", "L001");
    std::cout << "P001 returned L001.\n";
    std::cout << "Physical copies currently borrowed: "
              << lending.totalBorrowed("L001") << "\n";

    // Open and close an electronic session.
    lending.openSession("P002", "L002");
    std::cout << "P002 opened a session on L002.\n";
    std::cout << "Electronic seats in use: "
              << lending.totalSessions("L002") << "/"
              << lendingCatalog.holdings("L002") << "\n";

    lending.closeSession("P002", "L002");
    std::cout << "P002 closed the session on L002.\n";
    std::cout << "Electronic seats currently in use: "
              << lending.totalSessions("L002") << "\n";

    return 0;

}
