// Minimal self-contained test runner (no external framework needed).

#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

#include "bookmgmt/bookmgmt.h"

using namespace bookmgmt;

static int g_failures = 0;
static int g_checks = 0;

#define CHECK(cond)                                                              \
    do {                                                                         \
        ++g_checks;                                                              \
        if (!(cond)) {                                                           \
            ++g_failures;                                                        \
            std::cerr << __FILE__ << ":" << __LINE__ << ": CHECK failed: " #cond \
                      << "\n";                                                   \
        }                                                                        \
    } while (0)

#define CHECK_THROWS(expr, ExType)            \
    do {                                      \
        bool thrown_ = false;                 \
        try {                                 \
            (void)(expr);                     \
        } catch (const ExType&) {             \
            thrown_ = true;                   \
        } catch (...) {                       \
        }                                     \
        CHECK(thrown_ && "expected " #ExType); \
    } while (0)

static void testMoney() {
    CHECK(Money::of(12, 5).toString() == "12.05");
    CHECK(Money::of(-3, 50).toString() == "-3.50");
    CHECK(Money::fromMinor(7).toString() == "0.07");
    CHECK(Money::of(10) + Money::of(0, 50) == Money::fromMinor(1050));
    CHECK(Money::of(3) * 4 == Money::of(12));
    CHECK(Money::of(1) < Money::of(2));
    CHECK_THROWS(Money::of(1, 100), std::invalid_argument);

        // Q15: Money carries a currency code; existing calls default to INR.
    CHECK(Money::of(10).currency() == "INR");
    CHECK(Money::fromMinor(500).currency() == "INR");

    Money usd = Money::of(10, 50, "USD");
    CHECK(usd.currency() == "USD");
    CHECK(usd.toString() == "10.50");

    // Arithmetic with the same currency works normally.
    CHECK(Money::of(10, 0, "USD") +
              Money::of(5, 50, "USD") ==
          Money::of(15, 50, "USD"));

    CHECK(Money::of(10, 0, "USD") -
              Money::of(5, 0, "USD") ==
          Money::of(5, 0, "USD"));

    CHECK((Money::of(3, 0, "USD") * 4).currency() == "USD");

    // Comparisons with the same currency work normally.
    CHECK(Money::of(1, 0, "USD") < Money::of(2, 0, "USD"));
    CHECK(Money::of(1, 0, "USD") <= Money::of(1, 0, "USD"));
    CHECK(Money::of(2, 0, "USD") > Money::of(1, 0, "USD"));
    CHECK(Money::of(2, 0, "USD") >= Money::of(2, 0, "USD"));
    CHECK(Money::of(1, 0, "USD") != Money::of(2, 0, "USD"));

    // Q15: Mixing currencies must throw std::invalid_argument.
    CHECK_THROWS(
        Money::of(10, 0, "INR") + Money::of(5, 0, "USD"),
        std::invalid_argument);

    CHECK_THROWS(
        Money::of(10, 0, "INR") - Money::of(5, 0, "USD"),
        std::invalid_argument);

    CHECK_THROWS(
        Money::of(10, 0, "INR") == Money::of(10, 0, "USD"),
        std::invalid_argument);

    CHECK_THROWS(
        Money::of(10, 0, "INR") != Money::of(10, 0, "USD"),
        std::invalid_argument);

    CHECK_THROWS(
        Money::of(1, 0, "INR") < Money::of(2, 0, "USD"),
        std::invalid_argument);

    CHECK_THROWS(
        Money::of(1, 0, "INR") <= Money::of(2, 0, "USD"),
        std::invalid_argument);

    CHECK_THROWS(
        Money::of(1, 0, "INR") > Money::of(2, 0, "USD"),
        std::invalid_argument);

    CHECK_THROWS(
        Money::of(1, 0, "INR") >= Money::of(2, 0, "USD"),
        std::invalid_argument);

    // Invalid currency codes must be rejected.
    CHECK_THROWS(Money::of(10, 0, "US"), std::invalid_argument);
    CHECK_THROWS(Money::of(10, 0, "usd"), std::invalid_argument);
}

static void testResourcesAndCost() {
    Book b("B1", "T", {"A", "B", "C"}, "isbn", "P", 2020, Money::of(100));
    CHECK(b.category() == ResourceCategory::Book);
    CHECK(!b.isDigital());
    CHECK(b.costFor(3) == Money::of(300));
    CHECK_THROWS(b.costFor(0), std::invalid_argument);
    CHECK(joinAuthors(b.authors()) == "A, B and C");
        // Q4: Hardcover books cost 20% more than their listed unit price.
    Book hardcover(
        "BH1",
        "Hardcover Test",
        {"Author"},
        "ISBN-HC",
        "Publisher",
        2026,
        Money::of(1000),
        1,
        Binding::Hardcover);

    Book paperback(
        "BP1",
        "Paperback Test",
        {"Author"},
        "ISBN-PB",
        "Publisher",
        2026,
        Money::of(1000),
        1,
        Binding::Paperback);

    CHECK(hardcover.binding() == Binding::Hardcover);
    CHECK(paperback.binding() == Binding::Paperback);

    CHECK(hardcover.costFor(1) == Money::of(1200));
    CHECK(hardcover.costFor(5) == Money::of(6000));

    CHECK(paperback.costFor(1) == Money::of(1000));
    CHECK(paperback.costFor(5) == Money::of(5000));

    CHECK_THROWS(hardcover.costFor(0), std::invalid_argument);
    CHECK_THROWS(hardcover.costFor(-1), std::invalid_argument);
    // Q5: Print resources get 10% off when buying 10 or more copies.

    // Paperback: no discount below 10 copies.
    CHECK(paperback.costFor(9) == Money::of(9000));
    CHECK(paperback.costFor(10) == Money::of(9000));
    CHECK(paperback.costFor(11) == Money::of(9900));

    // Hardcover: apply the 20% surcharge before the 10% discount.
    CHECK(hardcover.costFor(9) == Money::of(10800));
    CHECK(hardcover.costFor(10) == Money::of(10800));
    CHECK(hardcover.costFor(11) == Money::of(11880));

    ElectronicResource e("R1", "DB", "P", 2026, Money::of(10), "url",
                         LicenseModel::AnnualSubscription, Money::of(100));
    CHECK(e.isDigital());
    CHECK(e.costFor(5) == Money::of(150));
        // Q5: First 50 seats cost full price; additional seats cost half price.
    CHECK(e.costFor(49) == Money::of(590));
    CHECK(e.costFor(50) == Money::of(600));
    CHECK(e.costFor(51) == Money::of(605));
    CHECK(e.costFor(60) == Money::of(650));

    CHECK(e.category() == ResourceCategory::ElectronicResource);

    // Polymorphism through a base-class reference
    const Resource& r = e;
    CHECK(r.costFor(1) == Money::of(110));
    std::ostringstream os;
    os << r;
    CHECK(os.str().find("platform fee: 100.00") != std::string::npos);

    CHECK_THROWS(Book("", "T", {}, "", "", 2000, Money::of(1)), std::invalid_argument);
    CHECK_THROWS(Book("B", "T", {}, "", "", 2000, Money::fromMinor(-1)),
                 std::invalid_argument);

        Journal j("J1",
              "ACM Computing Surveys",
              "0360-0300",
              4,
              "ACM",
              2026,
              Money::of(500),
              2);

    CHECK(j.category() == ResourceCategory::Journal);
    CHECK(!j.isDigital());
    CHECK(j.issn() == "0360-0300");
    CHECK(j.issuesPerYear() == 4);
    CHECK(j.subscriptionYears() == 2);
    CHECK(j.costFor(3) == Money::of(3000));
        // Q5: Journal bulk discount applies to the total subscription cost.
    CHECK(j.costFor(9) == Money::of(9000));
    CHECK(j.costFor(10) == Money::of(9000));
    CHECK(j.costFor(11) == Money::of(9900));
    CHECK_THROWS(j.costFor(0), std::invalid_argument);

    CHECK_THROWS(
        Journal("J2",
                "Invalid Journal",
                "1234-5678",
                12,
                "Publisher",
                2026,
                Money::of(100),
                0),
        std::invalid_argument);

    std::ostringstream journalOs;
    journalOs << j;
    CHECK(journalOs.str().find("issn: 0360-0300") != std::string::npos);
    CHECK(journalOs.str().find("issues per year: 4") != std::string::npos);
    CHECK(journalOs.str().find("subscription years: 2") != std::string::npos);
    EBook ebook("E1",
            "Modern C++",
            {"Author A", "Author B"},
            "978-1234567890",
            FileFormat::EPUB,
            true,
            "Tech Publisher",
            2026,
            Money::of(100),
            "https://example.com/ebook",
            LicenseModel::AnnualSubscription,
            Money::of(50));

    CHECK(ebook.category() == ResourceCategory::EBook);
    CHECK(ebook.isDigital());
    CHECK(ebook.authors().size() == 2);
    CHECK(ebook.authors()[0] == "Author A");
    CHECK(ebook.isbn() == "978-1234567890");
    CHECK(ebook.format() == FileFormat::EPUB);
    CHECK(ebook.drmProtected());

    // Pricing is inherited unchanged from ElectronicResource.
    CHECK(ebook.costFor(5) == Money::of(550));
        // Q5: EBook inherits the electronic seat-pricing rule.
    CHECK(ebook.costFor(50) == Money::of(5050));
    CHECK(ebook.costFor(51) == Money::of(5100));
    CHECK_THROWS(ebook.costFor(0), std::invalid_argument);

    std::ostringstream ebookOs;
    ebookOs << ebook;

    CHECK(ebookOs.str().find("access url: https://example.com/ebook") != std::string::npos);
    CHECK(ebookOs.str().find("platform fee: 50.00") != std::string::npos);
    CHECK(ebookOs.str().find("authors: Author A and Author B") != std::string::npos);
    CHECK(ebookOs.str().find("isbn: 978-1234567890") != std::string::npos);
    CHECK(ebookOs.str().find("format: EPUB") != std::string::npos);
    CHECK(ebookOs.str().find("drm protected: yes") != std::string::npos);
    AudioBook audiobook(
    "A1",
    "The Great Gatsby",
    "John Smith",
    180,
    "Audio Publisher",
    2026,
    Money::of(80),
    "https://example.com/audiobook",
    LicenseModel::AnnualSubscription,
    Money::of(20));

    CHECK(audiobook.category() == ResourceCategory::AudioBook);
    CHECK(audiobook.isDigital());
    CHECK(audiobook.narrator() == "John Smith");
    CHECK(audiobook.durationMinutes() == 180);
    CHECK(audiobook.costFor(5) == Money::of(420));
        // Q5: AudioBook also inherits the electronic seat-pricing rule.
    CHECK(audiobook.costFor(50) == Money::of(4020));
    CHECK(audiobook.costFor(51) == Money::of(4060));
    CHECK_THROWS(audiobook.costFor(0), std::invalid_argument);

    std::ostringstream audiobookOs;
    audiobookOs << audiobook;
    CHECK(audiobookOs.str().find(
            "access url: https://example.com/audiobook") != std::string::npos);
    CHECK(audiobookOs.str().find("platform fee: 20.00") != std::string::npos);
    CHECK(audiobookOs.str().find("narrator: John Smith") != std::string::npos);
    CHECK(audiobookOs.str().find("duration (minutes): 180") != std::string::npos);


    Thesis thesis(
        "T1",
        "Distributed Systems Research",
        "IIIT Delhi",
        "M.Tech",
        "Dr. ABC",
        "IIIT Delhi",
        2026);

    CHECK(thesis.category() == ResourceCategory::Thesis);
    CHECK(!thesis.isDigital());
    CHECK(thesis.university() == "IIIT Delhi");
    CHECK(thesis.degree() == "M.Tech");
    CHECK(thesis.supervisor() == "Dr. ABC");
    CHECK(thesis.unitPrice() == Money::of(0));
    CHECK(thesis.costFor(1) == Money::of(0));
    CHECK(thesis.costFor(5) == Money::of(0));
    CHECK_THROWS(thesis.costFor(0), std::invalid_argument);

    std::ostringstream thesisOs;
    thesisOs << thesis;
    CHECK(thesisOs.str().find("university: IIIT Delhi") != std::string::npos);
    CHECK(thesisOs.str().find("degree: M.Tech") != std::string::npos);
    CHECK(thesisOs.str().find("supervisor: Dr. ABC") != std::string::npos);
}

static void testCatalog() {
    Catalog c;
    c.emplace<Book>("B1", "Clean Code", std::vector<std::string>{"M"}, "i", "P", 2008,
                    Money::of(1));
    c.emplace<Book>("B2", "Clean Architecture", std::vector<std::string>{"M"}, "i", "P",
                    2017, Money::of(1));
    c.emplace<ElectronicResource>("R1", "ACM Digital Library", "ACM", 2026, Money::of(1),
                                  "url");

    CHECK(c.size() == 3);
    CHECK(c.contains("B1"));
    CHECK(c.find("nope") == nullptr);
    CHECK_THROWS(c.get("nope"), NotFoundError);
    CHECK_THROWS(c.emplace<Book>("B1", "dup", std::vector<std::string>{}, "", "", 1,
                                 Money::of(1)),
                 DuplicateIdError);

    CHECK(c.searchTitle("clean").size() == 2);
        // Q13: Search resources by author (case-insensitive partial match).
    CHECK(c.searchAuthor("m").size() == 2);
    CHECK(c.searchAuthor("M").size() == 2);
    CHECK(c.searchAuthor("unknown").empty());

    // Q13: Search resources by ISBN/ISSN.
    CHECK(c.searchIsbnIssn("i").size() == 2);
    CHECK(c.searchIsbnIssn("missing").empty());

    // Q13: Search resources by inclusive publication-year range.
    CHECK(c.searchPublicationYears(2008, 2017).size() == 2);
    CHECK(c.searchPublicationYears(2008, 2008).size() == 1);
    CHECK(c.searchPublicationYears(2018, 2025).empty());

    // Q13: Reject an invalid publication-year range.
    CHECK_THROWS(
        c.searchPublicationYears(2020, 2000),
        std::invalid_argument);
    CHECK(c.byCategory(ResourceCategory::ElectronicResource).size() == 1);
    CHECK(c.where([](const Resource& r) { return r.isDigital(); }).size() == 1);

    CHECK(c.holdings("B1") == 0);
    c.addHoldings("B1", 3);
    CHECK(c.holdings("B1") == 3);
    CHECK_THROWS(c.addHoldings("B1", -5), std::invalid_argument);

    c.remove("R1");
    CHECK(c.size() == 2);
    CHECK_THROWS(c.remove("R1"), NotFoundError);
}

static void testBudget() {
    Budget b(Money::of(1000));
    b.setQuota(ResourceCategory::Book, {5, Money::of(400)});

    CHECK(b.check(ResourceCategory::Book, 2, Money::of(200)).empty());
    CHECK(!b.check(ResourceCategory::Book, 6, Money::of(10)).empty());   // units
    CHECK(!b.check(ResourceCategory::Book, 1, Money::of(401)).empty());  // spend
    CHECK(!b.check(ResourceCategory::ElectronicResource, 1, Money::of(1001)).empty());  // overall
    CHECK(b.check(ResourceCategory::ElectronicResource, 1, Money::of(900)).empty());    // no quota

    b.commit(ResourceCategory::Book, 4, Money::of(300));
    CHECK(b.spent() == Money::of(300));
    CHECK(*b.unitsRemaining(ResourceCategory::Book) == 1);
    CHECK(*b.spendRemaining(ResourceCategory::Book) == Money::of(100));
    CHECK(!b.unitsRemaining(ResourceCategory::ElectronicResource).has_value());

    CHECK_THROWS(b.commit(ResourceCategory::Book, 2, Money::of(10)), QuotaExceededError);
    CHECK_THROWS(b.commit(ResourceCategory::ElectronicResource, 1, Money::of(800)),
                 BudgetExceededError);
    CHECK_THROWS(b.commit(ResourceCategory::ElectronicResource, 0, Money::of(1)),
                 std::invalid_argument);
    CHECK(b.spent() == Money::of(300));  // failed commits changed nothing
}


static void testBudgetRollover() {
    Budget currentYear(Money::of(10000));

    // Spend 6,000; 4,000 remains.
    currentYear.commit(ResourceCategory::Book, 1, Money::of(6000));

    // Carry forward 50% of the unspent amount.
    Budget nextYear = currentYear.createNextYear(50.0);

    CHECK(nextYear.total() == Money::of(2000));
    CHECK(nextYear.spent() == Money::of(0));
    CHECK(nextYear.remaining() == Money::of(2000));

    // The original budget remains unchanged.
    CHECK(currentYear.total() == Money::of(10000));
    CHECK(currentYear.spent() == Money::of(6000));
    CHECK(currentYear.remaining() == Money::of(4000));

    // Carry forward 0% and 100%.
    CHECK(currentYear.createNextYear(0.0).total() == Money::of(0));
    CHECK(currentYear.createNextYear(100.0).total() == Money::of(4000));

    // Fractional percentage.
    CHECK(currentYear.createNextYear(25.5).total() == Money::of(1020));

    // Invalid percentages must be rejected.
    CHECK_THROWS(currentYear.createNextYear(-1.0), std::invalid_argument);
    CHECK_THROWS(currentYear.createNextYear(101.0), std::invalid_argument);
}

static void testAcquisition() {
    Catalog c;
    c.emplace<Book>("B1", "Book", std::vector<std::string>{"A"}, "i", "P", 2020,
                    Money::of(100));
    c.emplace<ElectronicResource>("R1", "DB", "P", 2026, Money::of(10), "url",
                                  LicenseModel::AnnualSubscription, Money::of(50));
    Budget b(Money::of(500));
    b.setQuota(ResourceCategory::Book, {3, Money::of(1000)});
    AcquisitionManager acq(c, b);

    CHECK(acq.quote("R1", 5) == Money::of(100));
    std::string why;
    CHECK(acq.canPurchase("B1", 3, &why) && why.empty());
    CHECK(!acq.canPurchase("B1", 4, &why) && !why.empty());
    CHECK(!acq.canPurchase("nope", 1, &why));

    const auto& rec = acq.purchase("B1", 2);
    CHECK(rec.approved && rec.cost == Money::of(200) && rec.orderNo == 1);
    CHECK(c.holdings("B1") == 2);

    CHECK_THROWS(acq.purchase("B1", 2), QuotaExceededError);
    CHECK_THROWS(acq.purchase("nope", 1), NotFoundError);
    CHECK(acq.history().size() == 1);  // exceptions don't record

    auto res = acq.processBatch({{"R1", 10}, {"R1", 100}, {"B1", 1}, {"zzz", 1}, {"B1", 0}});
    CHECK(res.size() == 5);
    CHECK(res[0].approved && res[0].cost == Money::of(150));
    CHECK(!res[1].approved);  // 1050 > remaining 150
    CHECK(res[2].approved);
    CHECK(!res[3].approved && res[3].reason.find("not found") != std::string::npos);
    CHECK(!res[4].approved);
    CHECK(acq.totalSpent() == Money::of(450));
    CHECK(b.spent() == acq.totalSpent());
    CHECK(c.holdings("R1") == 10 && c.holdings("B1") == 3);
    CHECK(acq.history().size() == 6);

        // Q11: All-or-nothing batch succeeds when every request is valid.
    Catalog atomicCatalog;
    atomicCatalog.emplace<Book>(
        "A1", "Atomic Book 1",
        std::vector<std::string>{"Author"}, "ISBN-A1", "Publisher",
        2026, Money::of(100));
    atomicCatalog.emplace<Book>(
        "A2", "Atomic Book 2",
        std::vector<std::string>{"Author"}, "ISBN-A2", "Publisher",
        2026, Money::of(200));

    Budget atomicBudget(Money::of(500));
    AcquisitionManager atomicAcq(atomicCatalog, atomicBudget);

    auto successfulBatch = atomicAcq.processBatch(
        {{"A1", 1}, {"A2", 1}}, true);

    CHECK(successfulBatch.size() == 2);
    CHECK(successfulBatch[0].approved);
    CHECK(successfulBatch[1].approved);
    CHECK(atomicBudget.spent() == Money::of(300));
    CHECK(atomicCatalog.holdings("A1") == 1);
    CHECK(atomicCatalog.holdings("A2") == 1);

    // Q11: One invalid request rejects the entire batch.
    Catalog rejectedCatalog;
    rejectedCatalog.emplace<Book>(
        "B1", "Atomic Book 1",
        std::vector<std::string>{"Author"}, "ISBN-B1", "Publisher",
        2026, Money::of(100));
    rejectedCatalog.emplace<Book>(
        "B2", "Atomic Book 2",
        std::vector<std::string>{"Author"}, "ISBN-B2", "Publisher",
        2026, Money::of(200));

    Budget rejectedBudget(Money::of(500));
    AcquisitionManager rejectedAcq(rejectedCatalog, rejectedBudget);

    auto rejectedBatch = rejectedAcq.processBatch(
        {{"B1", 1}, {"MISSING", 1}}, true);

    CHECK(rejectedBatch.size() == 2);
    CHECK(!rejectedBatch[0].approved);
    CHECK(!rejectedBatch[1].approved);
    CHECK(rejectedBudget.spent() == Money::of(0));
    CHECK(rejectedCatalog.holdings("B1") == 0);
    CHECK(rejectedAcq.totalSpent() == Money::of(0));

    // Q11: Individually valid requests that collectively exceed the budget
    // must also reject the entire batch.
    auto overBudgetBatch = rejectedAcq.processBatch(
        {{"B1", 2}, {"B2", 2}}, true);

    CHECK(overBudgetBatch.size() == 2);
    CHECK(!overBudgetBatch[0].approved);
    CHECK(!overBudgetBatch[1].approved);
    CHECK(rejectedBudget.spent() == Money::of(0));
    CHECK(rejectedCatalog.holdings("B1") == 0);
    CHECK(rejectedCatalog.holdings("B2") == 0);

}

static void testVendors() {
    // Q12: The cheapest vendor is selected automatically.
    Catalog catalog;
    catalog.emplace<Book>(
        "V1", "Vendor Test Book",
        std::vector<std::string>{"Author"}, "ISBN-V1", "Publisher",
        2026, Money::of(100));

    Budget budget(Money::of(1000));
    AcquisitionManager acq(catalog, budget);

    acq.addVendorOffer("V1", "Vendor A", Money::of(120));
    acq.addVendorOffer("V1", "Vendor B", Money::of(80));
    acq.addVendorOffer("V1", "Vendor C", Money::of(100));

    CHECK(acq.cheapestVendor("V1") == "Vendor B");
    CHECK(acq.quote("V1", 2) == Money::of(160));

    const auto& record = acq.purchase("V1", 2);

    CHECK(record.approved);
    CHECK(record.vendor == "Vendor B");
    CHECK(record.preTaxCost == Money::of(160));
    CHECK(record.cost == Money::of(160));
    CHECK(catalog.holdings("V1") == 2);

    // Q12: The order report identifies the selected vendor.
    std::ostringstream report;
    acq.printReport(report);
    CHECK(report.str().find("vendor: Vendor B") != std::string::npos);

        // Q12: Updating an existing vendor replaces its previous offer.
    acq.addVendorOffer("V1", "Vendor B", Money::of(150));
    CHECK(acq.cheapestVendor("V1") == "Vendor C");
    CHECK(acq.quote("V1", 1) == Money::of(100));

    // Q12: Invalid offers are rejected.
    CHECK_THROWS(
        acq.addVendorOffer("V1", "", Money::of(50)),
        std::invalid_argument);

    CHECK_THROWS(
        acq.addVendorOffer("V1", "Vendor D", Money::of(-1)),
        std::invalid_argument);

    CHECK_THROWS(
        acq.addVendorOffer("UNKNOWN", "Vendor D", Money::of(50)),
        NotFoundError);

        // Q12: Updating an existing vendor replaces its previous offer.
    acq.addVendorOffer("V1", "Vendor B", Money::of(150));
    CHECK(acq.cheapestVendor("V1") == "Vendor C");
    CHECK(acq.quote("V1", 1) == Money::of(100));

    // Q12: Invalid offers are rejected.
    CHECK_THROWS(
        acq.addVendorOffer("V1", "", Money::of(50)),
        std::invalid_argument);

    CHECK_THROWS(
        acq.addVendorOffer("V1", "Vendor D", Money::of(-1)),
        std::invalid_argument);

    CHECK_THROWS(
        acq.addVendorOffer("UNKNOWN", "Vendor D", Money::of(50)),
        NotFoundError);
        // Q12: Cheapest vendor pricing works for electronic resources.
    Catalog electronicCatalog;
    electronicCatalog.emplace<ElectronicResource>(
        "E1", "Vendor Test Database", "Publisher",
        2026, Money::of(100), "https://example.com",
        LicenseModel::AnnualSubscription, Money::of(500));

    Budget electronicBudget(Money::of(10000));
    AcquisitionManager electronicAcq(electronicCatalog, electronicBudget);

    electronicAcq.addVendorOffer("E1", "Vendor X", Money::of(120));
    electronicAcq.addVendorOffer("E1", "Vendor Y", Money::of(80));

    CHECK(electronicAcq.cheapestVendor("E1") == "Vendor Y");

    // Platform fee 500 + 2 seats * 80 = 660.
    CHECK(electronicAcq.quote("E1", 2) == Money::of(660));

    const auto& electronicRecord = electronicAcq.purchase("E1", 2);
    CHECK(electronicRecord.approved);
    CHECK(electronicRecord.vendor == "Vendor Y");
    CHECK(electronicRecord.preTaxCost == Money::of(660));
}

static void testTaxes() {
    Catalog c;

    c.emplace<Book>("B1", "Tax Test Book",
                    std::vector<std::string>{"Author"}, "ISBN", "Publisher",
                    2026, Money::of(100));

    c.emplace<ElectronicResource>(
        "R1", "Tax Test Database", "Publisher", 2026, Money::of(10),
        "https://example.com",
        LicenseModel::AnnualSubscription, Money::of(50));

    Budget b(Money::of(1000));
    AcquisitionManager acq(c, b, TaxRates{10.0, 20.0});

    // Q6: Quotes before tax remain unchanged.
    CHECK(acq.quote("B1", 2) == Money::of(200));
    CHECK(acq.quote("R1", 5) == Money::of(100));

    // Q6: Tax-inclusive quotes.
    CHECK(acq.taxFor("B1", 2) == Money::of(20));
    CHECK(acq.quoteAfterTax("B1", 2) == Money::of(220));

    CHECK(acq.taxFor("R1", 5) == Money::of(20));
    CHECK(acq.quoteAfterTax("R1", 5) == Money::of(120));

    // Q6: Purchase records preserve all three amounts.
    const auto& bookRecord = acq.purchase("B1", 2);
    CHECK(bookRecord.preTaxCost == Money::of(200));
    CHECK(bookRecord.tax == Money::of(20));
    CHECK(bookRecord.cost == Money::of(220));

    const auto& electronicRecord = acq.purchase("R1", 5);
    CHECK(electronicRecord.preTaxCost == Money::of(100));
    CHECK(electronicRecord.tax == Money::of(20));
    CHECK(electronicRecord.cost == Money::of(120));

    // Q6: Budget spending includes tax.
    CHECK(b.spent() == Money::of(340));
    CHECK(acq.totalSpent() == Money::of(340));

    // Q6: Reports show pre-tax, tax, and post-tax totals.
    std::ostringstream report;
    acq.printReport(report);

    CHECK(report.str().find("pre-tax: 200.00") != std::string::npos);
    CHECK(report.str().find("tax: 20.00") != std::string::npos);
    CHECK(report.str().find("total: 220.00") != std::string::npos);
    CHECK(report.str().find("Pre-tax total: 300.00") != std::string::npos);
    CHECK(report.str().find("Tax total: 40.00") != std::string::npos);
    CHECK(report.str().find("Post-tax total spent: 340.00") !=
          std::string::npos);

    // Q6: Reject negative tax rates.
    CHECK_THROWS(acq.setTaxRates(TaxRates{-1.0, 0.0}),
                 std::invalid_argument);

    // Q6: Overall budget checks use the post-tax cost.
    Budget smallBudget(Money::of(219));
    AcquisitionManager limitedAcq(c, smallBudget, TaxRates{10.0, 20.0});

    std::string reason;
    CHECK(!limitedAcq.canPurchase("B1", 2, &reason));
    CHECK(reason.find("overall budget exceeded") != std::string::npos);

    CHECK_THROWS(limitedAcq.purchase("B1", 2), BudgetExceededError);
    CHECK(smallBudget.spent() == Money::of(0));

    // Q6: Category spend quotas also use the post-tax cost.
    Budget quotaBudget(Money::of(1000));
    quotaBudget.setQuota(ResourceCategory::Book,
                        {10, Money::of(219)});

    AcquisitionManager quotaAcq(c, quotaBudget, TaxRates{10.0, 20.0});

    CHECK(!quotaAcq.canPurchase("B1", 2, &reason));
    CHECK(reason.find("spend quota exceeded") != std::string::npos);

    CHECK_THROWS(quotaAcq.purchase("B1", 2), QuotaExceededError);
    CHECK(quotaBudget.spent() == Money::of(0));
}

static void testDistinctTitleLimits() {
    Catalog c;

    c.emplace<Book>("B1", "Clean Code",
                    std::vector<std::string>{"Author"}, "ISBN1",
                    "Publisher", 2020, Money::of(100));

    c.emplace<Book>("B2", "Design Patterns",
                    std::vector<std::string>{"Author"}, "ISBN2",
                    "Publisher", 2021, Money::of(100));

    c.emplace<Book>("B3", "Effective C++",
                    std::vector<std::string>{"Author"}, "ISBN3",
                    "Publisher", 2022, Money::of(100));

    Budget b(Money::of(2000));
    b.setTitleLimit(ResourceCategory::Book, 2);

    AcquisitionManager acq(c, b);

    std::string reason;

    // Initially, no titles have been purchased.
    CHECK(b.distinctTitlesFor(ResourceCategory::Book) == 0);

    // First title is accepted.
    CHECK(acq.canPurchase("B1", 2, &reason));
    acq.purchase("B1", 2);

    CHECK(b.distinctTitlesFor(ResourceCategory::Book) == 1);

    // Repeated purchases of the same ID do not consume another title slot.
    CHECK(acq.canPurchase("B1", 1, &reason));
    acq.purchase("B1", 1);

    CHECK(b.distinctTitlesFor(ResourceCategory::Book) == 1);

    // A second distinct title is accepted.
    CHECK(acq.canPurchase("B2", 1, &reason));
    acq.purchase("B2", 1);

    CHECK(b.distinctTitlesFor(ResourceCategory::Book) == 2);

    // A third distinct title is rejected.
    CHECK(!acq.canPurchase("B3", 1, &reason));
    CHECK(reason.find("distinct-title limit exceeded") !=
          std::string::npos);

    CHECK_THROWS(acq.purchase("B3", 1), QuotaExceededError);

    // Rejected purchases do not consume a title slot.
    CHECK(b.distinctTitlesFor(ResourceCategory::Book) == 2);

    // Removing the limit allows another distinct title.
    b.removeTitleLimit(ResourceCategory::Book);

    CHECK(!b.titleLimitFor(ResourceCategory::Book).has_value());
    CHECK(acq.canPurchase("B3", 1, &reason));

    acq.purchase("B3", 1);

    CHECK(b.distinctTitlesFor(ResourceCategory::Book) == 3);

    // A negative title limit is invalid.
    CHECK_THROWS(
        b.setTitleLimit(ResourceCategory::Book, -1),
        std::invalid_argument);
}


static void testCancellation() {
    Catalog c;

    c.emplace<Book>("B1", "Clean Code",
                    std::vector<std::string>{"Author"}, "ISBN1",
                    "Publisher", 2020, Money::of(100));

    c.emplace<Book>("B2", "Design Patterns",
                    std::vector<std::string>{"Author"}, "ISBN2",
                    "Publisher", 2021, Money::of(200));

    Budget b(Money::of(2000));
    b.setQuota(ResourceCategory::Book, {10, Money::of(1500)});
    b.setTitleLimit(ResourceCategory::Book, 1);

    AcquisitionManager acq(c, b, TaxRates{10.0, 0.0});

    // Purchase the same resource twice.
    const int firstOrder = acq.purchase("B1", 2).orderNo;
    const int secondOrder = acq.purchase("B1", 1).orderNo;

    CHECK(c.holdings("B1") == 3);
    CHECK(b.spent() == Money::of(330));
    CHECK(b.distinctTitlesFor(ResourceCategory::Book) == 1);

    // Cancel the first purchase.
    const PurchaseRecord& cancellation = acq.cancel(firstOrder);

    CHECK(cancellation.isCancellation);
    CHECK(cancellation.cancelledOrderNo == firstOrder);
    CHECK(c.holdings("B1") == 1);
    CHECK(b.spent() == Money::of(110));
    CHECK(acq.totalSpent() == Money::of(110));

    // The second active purchase keeps the title counted.
    CHECK(b.distinctTitlesFor(ResourceCategory::Book) == 1);

    // The original purchase remains in history and is marked cancelled.
    bool originalFound = false;

    for (const auto& rec : acq.history()) {
        if (rec.orderNo == firstOrder) {
            originalFound = true;
            CHECK(rec.cancelled);
            CHECK(!rec.isCancellation);
        }
    }

    CHECK(originalFound);

    // The title limit still rejects a different resource.
    std::string reason;
    CHECK(!acq.canPurchase("B2", 1, &reason));

    // A purchase cannot be cancelled twice.
    CHECK_THROWS(acq.cancel(firstOrder), std::invalid_argument);

    // Cancel the remaining purchase of B1.
    acq.cancel(secondOrder);

    CHECK(c.holdings("B1") == 0);
    CHECK(b.spent() == Money::of(0));
    CHECK(acq.totalSpent() == Money::of(0));
    CHECK(b.distinctTitlesFor(ResourceCategory::Book) == 0);

    // The title slot is now available for B2.
    CHECK(acq.canPurchase("B2", 1, &reason));

    // Nonexistent orders cannot be cancelled.
    CHECK_THROWS(acq.cancel(999), std::invalid_argument);

    // Reports show net spending and cancellation records.
    std::ostringstream report;
    acq.printReport(report);

    CHECK(report.str().find("CANCELLED") != std::string::npos);
    CHECK(report.str().find("Pre-tax total: 0.00") != std::string::npos);
    CHECK(report.str().find("Tax total: 0.00") != std::string::npos);
    CHECK(report.str().find("Post-tax total spent: 0.00") !=
          std::string::npos);
}


static void testDepartmentBudgets() {
    Catalog c;

    c.emplace<Book>(
        "B1", "Clean Code", std::vector<std::string>{"Author"},
        "ISBN1", "Publisher", 2020, Money::of(100));

    c.emplace<Book>(
        "B2", "Design Patterns", std::vector<std::string>{"Author"},
        "ISBN2", "Publisher", 2021, Money::of(200));

    DepartmentBudgets departments(c);

    // Create departments with independent budgets.
    departments.addDepartment("Computer Science", Money::of(500));
    departments.addDepartment("Physics", Money::of(300));

    CHECK(departments.hasDepartment("Computer Science"));
    CHECK(departments.hasDepartment("Physics"));
    CHECK(!departments.hasDepartment("Chemistry"));

    // Each department starts with its own independent budget.
    CHECK(departments.budgetFor("Computer Science").spent() == Money::of(0));
    CHECK(departments.budgetFor("Physics").spent() == Money::of(0));

    // Purchase for Computer Science.
    const auto& csPurchase =
        departments.purchase("Computer Science", "B1", 2);

    CHECK(csPurchase.approved);
    CHECK(csPurchase.cost == Money::of(200));
    CHECK(departments.budgetFor("Computer Science").spent() ==
          Money::of(200));

    // Physics spending remains unchanged.
    CHECK(departments.budgetFor("Physics").spent() == Money::of(0));

    // Physics can purchase independently, despite the CS purchase.
    const auto& physicsPurchase =
        departments.purchase("Physics", "B2", 1);

    CHECK(physicsPurchase.approved);
    CHECK(physicsPurchase.cost == Money::of(200));
    CHECK(departments.budgetFor("Physics").spent() == Money::of(200));

    // The shared catalog reflects purchases from both departments.
    CHECK(c.holdings("B1") == 2);
    CHECK(c.holdings("B2") == 1);

    // A purchase exceeding Physics' remaining budget is rejected.
    std::string reason;
    CHECK(!departments.canPurchase("Physics", "B2", 1, &reason));
    CHECK(!reason.empty());

    // Unknown departments are handled without throwing in canPurchase().
    CHECK(!departments.canPurchase("Chemistry", "B1", 1, &reason));
    CHECK(reason.find("department not found") != std::string::npos);

    // Duplicate department names are rejected.
    CHECK_THROWS(
        departments.addDepartment("Physics", Money::of(100)),
        std::invalid_argument);

    // Empty department names are rejected.
    CHECK_THROWS(
        departments.addDepartment("", Money::of(100)),
        std::invalid_argument);

    // Unknown departments are rejected by budgetFor().
    CHECK_THROWS(
        departments.budgetFor("Chemistry"),
        std::invalid_argument);

    // Batch requests are charged to their respective departments.
    const auto batchResults = departments.processBatch({
        {"Computer Science", "B1", 1},
        {"Physics", "B1", 1},
        {"Chemistry", "B1", 1}
    });

    CHECK(batchResults.size() == 3);
    CHECK(batchResults[0].approved);
    CHECK(batchResults[1].approved);
    CHECK(!batchResults[2].approved);

    CHECK(departments.budgetFor("Computer Science").spent() ==
          Money::of(300));
    CHECK(departments.budgetFor("Physics").spent() ==
          Money::of(300));

    // Each department maintains its own purchase history.
    CHECK(departments.acquisitionFor("Computer Science").history().size() ==
          2);
    CHECK(departments.acquisitionFor("Physics").history().size() == 2);
}



static void testLendingManager() {
    Catalog catalog;

    catalog.emplace<Book>(
        "B1", "Clean Code", std::vector<std::string>{"Robert Martin"},
        "ISBN1", "Publisher", 2008, Money::of(500));
    catalog.addHoldings("B1", 2);

    catalog.emplace<ElectronicResource>(
        "R1", "Digital Library", "Publisher", 2026,
        Money::of(100), "https://example.com");
    catalog.addHoldings("R1", 2);

    LendingManager lending(catalog);

    // Physical resources: borrowing and returning.
    lending.borrow("P1", "B1");
    lending.borrow("P2", "B1");

    CHECK(lending.borrowedCount("P1", "B1") == 1);
    CHECK(lending.borrowedCount("P2", "B1") == 1);
    CHECK(lending.totalBorrowed("B1") == 2);

    // No copies remain available.
    CHECK_THROWS(lending.borrow("P3", "B1"), std::runtime_error);

    // Returning a copy makes it available again.
    lending.returnItem("P1", "B1");
    CHECK(lending.borrowedCount("P1", "B1") == 0);
    CHECK(lending.totalBorrowed("B1") == 1);

    lending.borrow("P3", "B1");
    CHECK(lending.totalBorrowed("B1") == 2);

    // A patron cannot return a copy they did not borrow.
    CHECK_THROWS(lending.returnItem("P1", "B1"), std::runtime_error);

    // Electronic resources: opening and closing sessions.
    lending.openSession("P1", "R1");
    lending.openSession("P2", "R1");

    CHECK(lending.sessionCount("P1", "R1") == 1);
    CHECK(lending.sessionCount("P2", "R1") == 1);
    CHECK(lending.totalSessions("R1") == 2);

    // All licensed seats are occupied.
    CHECK_THROWS(lending.openSession("P3", "R1"), std::runtime_error);

    // Closing a session frees a seat.
    lending.closeSession("P1", "R1");
    CHECK(lending.sessionCount("P1", "R1") == 0);
    CHECK(lending.totalSessions("R1") == 1);

    lending.openSession("P3", "R1");
    CHECK(lending.totalSessions("R1") == 2);

    // A patron cannot close a session they did not open.
    CHECK_THROWS(lending.closeSession("P1", "R1"), std::runtime_error);

    // Enforce the distinction between physical and electronic resources.
    CHECK_THROWS(lending.openSession("P1", "B1"), std::invalid_argument);
    CHECK_THROWS(lending.borrow("P1", "R1"), std::invalid_argument);

    // Invalid patron IDs and unknown resource IDs.
    CHECK_THROWS(lending.borrow("", "B1"), std::invalid_argument);
    CHECK_THROWS(lending.openSession("P1", "UNKNOWN"), NotFoundError);
}

int main() {
    testMoney();
    testResourcesAndCost();
    testCatalog();
    testBudget();
    testBudgetRollover();
    testAcquisition();
    testVendors();
    testTaxes();
    testDistinctTitleLimits();
    testCancellation();
    testDepartmentBudgets();
    testLendingManager();
    std::cout << (g_checks - g_failures) << "/" << g_checks << " checks passed\n";
    return g_failures == 0 ? 0 : 1;
}
