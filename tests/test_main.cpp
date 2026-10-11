// Minimal self-contained test runner using standard assert.

#include <cassert>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

#include "bookmgmt/bookmgmt.h"

using namespace bookmgmt;

static int g_checks = 0;

template <typename Exception, typename Callable>
static void assertThrows(Callable&& callable) {
    bool thrown = false;

    try {
        callable();
    } catch (const Exception&) {
        thrown = true;
    } catch (...) {
        // A different exception type does not satisfy the assertion.
    }

    ++g_checks;
    assert(thrown);
}

static void testMoney() {
    ++g_checks;
    assert((Money::of(12, 5).toString() == "12.05"));
    ++g_checks;
    assert((Money::of(-3, 50).toString() == "-3.50"));
    ++g_checks;
    assert((Money::fromMinor(7).toString() == "0.07"));
    ++g_checks;
    assert((Money::of(10) + Money::of(0, 50) == Money::fromMinor(1050)));
    ++g_checks;
    assert((Money::of(3) * 4 == Money::of(12)));
    ++g_checks;
    assert((Money::of(1) < Money::of(2)));
    assertThrows<std::invalid_argument>([&] { (void)(Money::of(1, 100)); });

        // Q15: Money carries a currency code; existing calls default to INR.
    ++g_checks;
    assert((Money::of(10).currency() == "INR"));
    ++g_checks;
    assert((Money::fromMinor(500).currency() == "INR"));

    Money usd = Money::of(10, 50, "USD");
    ++g_checks;
    assert((usd.currency() == "USD"));
    ++g_checks;
    assert((usd.toString() == "10.50"));

    // Arithmetic with the same currency works normally.
    ++g_checks;
    assert((Money::of(10, 0, "USD") +
              Money::of(5, 50, "USD") ==
          Money::of(15, 50, "USD")));

    ++g_checks;
    assert((Money::of(10, 0, "USD") -
              Money::of(5, 0, "USD") ==
          Money::of(5, 0, "USD")));

    ++g_checks;
    assert(((Money::of(3, 0, "USD") * 4).currency() == "USD"));

    // Comparisons with the same currency work normally.
    ++g_checks;
    assert((Money::of(1, 0, "USD") < Money::of(2, 0, "USD")));
    ++g_checks;
    assert((Money::of(1, 0, "USD") <= Money::of(1, 0, "USD")));
    ++g_checks;
    assert((Money::of(2, 0, "USD") > Money::of(1, 0, "USD")));
    ++g_checks;
    assert((Money::of(2, 0, "USD") >= Money::of(2, 0, "USD")));
    ++g_checks;
    assert((Money::of(1, 0, "USD") != Money::of(2, 0, "USD")));

    // Q15: Mixing currencies must throw std::invalid_argument.
    assertThrows<std::invalid_argument>([&] { (void)(Money::of(10, 0, "INR") + Money::of(5, 0, "USD")); });

    assertThrows<std::invalid_argument>([&] { (void)(Money::of(10, 0, "INR") - Money::of(5, 0, "USD")); });

    assertThrows<std::invalid_argument>([&] { (void)(Money::of(10, 0, "INR") == Money::of(10, 0, "USD")); });

    assertThrows<std::invalid_argument>([&] { (void)(Money::of(10, 0, "INR") != Money::of(10, 0, "USD")); });

    assertThrows<std::invalid_argument>([&] { (void)(Money::of(1, 0, "INR") < Money::of(2, 0, "USD")); });

    assertThrows<std::invalid_argument>([&] { (void)(Money::of(1, 0, "INR") <= Money::of(2, 0, "USD")); });

    assertThrows<std::invalid_argument>([&] { (void)(Money::of(1, 0, "INR") > Money::of(2, 0, "USD")); });

    assertThrows<std::invalid_argument>([&] { (void)(Money::of(1, 0, "INR") >= Money::of(2, 0, "USD")); });

    // Invalid currency codes must be rejected.
    assertThrows<std::invalid_argument>([&] { (void)(Money::of(10, 0, "US")); });
    assertThrows<std::invalid_argument>([&] { (void)(Money::of(10, 0, "usd")); });
}

static void testResourcesAndCost() {
    Book b("B1", "T", {"A", "B", "C"}, "isbn", "P", 2020, Money::of(100));
    ++g_checks;
    assert((b.category() == ResourceCategory::Book));
    ++g_checks;
    assert((!b.isDigital()));
    ++g_checks;
    assert((b.costFor(3) == Money::of(300)));
    assertThrows<std::invalid_argument>([&] { (void)(b.costFor(0)); });
    ++g_checks;
    assert((joinAuthors(b.authors()) == "A, B and C"));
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

    ++g_checks;
    assert((hardcover.binding() == Binding::Hardcover));
    ++g_checks;
    assert((paperback.binding() == Binding::Paperback));

    ++g_checks;
    assert((hardcover.costFor(1) == Money::of(1200)));
    ++g_checks;
    assert((hardcover.costFor(5) == Money::of(6000)));

    ++g_checks;
    assert((paperback.costFor(1) == Money::of(1000)));
    ++g_checks;
    assert((paperback.costFor(5) == Money::of(5000)));

    assertThrows<std::invalid_argument>([&] { (void)(hardcover.costFor(0)); });
    assertThrows<std::invalid_argument>([&] { (void)(hardcover.costFor(-1)); });
    // Q5: Print resources get 10% off when buying 10 or more copies.

    // Paperback: no discount below 10 copies.
    ++g_checks;
    assert((paperback.costFor(9) == Money::of(9000)));
    ++g_checks;
    assert((paperback.costFor(10) == Money::of(9000)));
    ++g_checks;
    assert((paperback.costFor(11) == Money::of(9900)));

    // Hardcover: apply the 20% surcharge before the 10% discount.
    ++g_checks;
    assert((hardcover.costFor(9) == Money::of(10800)));
    ++g_checks;
    assert((hardcover.costFor(10) == Money::of(10800)));
    ++g_checks;
    assert((hardcover.costFor(11) == Money::of(11880)));

    ElectronicResource e("R1", "DB", "P", 2026, Money::of(10), "url",
                         LicenseModel::AnnualSubscription, Money::of(100));
    ++g_checks;
    assert((e.isDigital()));
    ++g_checks;
    assert((e.costFor(5) == Money::of(150)));
        // Q5: First 50 seats cost full price; additional seats cost half price.
    ++g_checks;
    assert((e.costFor(49) == Money::of(590)));
    ++g_checks;
    assert((e.costFor(50) == Money::of(600)));
    ++g_checks;
    assert((e.costFor(51) == Money::of(605)));
    ++g_checks;
    assert((e.costFor(60) == Money::of(650)));

    ++g_checks;
    assert((e.category() == ResourceCategory::ElectronicResource));

    // Polymorphism through a base-class reference
    const Resource& r = e;
    ++g_checks;
    assert((r.costFor(1) == Money::of(110)));
    std::ostringstream os;
    os << r;
    ++g_checks;
    assert((os.str().find("platform fee: 100.00") != std::string::npos));

    assertThrows<std::invalid_argument>([&] { (void)(Book("", "T", {}, "", "", 2000, Money::of(1))); });
    assertThrows<std::invalid_argument>([&] { (void)(Book("B", "T", {}, "", "", 2000, Money::fromMinor(-1))); });

        Journal j("J1",
              "ACM Computing Surveys",
              "0360-0300",
              4,
              "ACM",
              2026,
              Money::of(500),
              2);

    ++g_checks;
    assert((j.category() == ResourceCategory::Journal));
    ++g_checks;
    assert((!j.isDigital()));
    ++g_checks;
    assert((j.issn() == "0360-0300"));
    ++g_checks;
    assert((j.issuesPerYear() == 4));
    ++g_checks;
    assert((j.subscriptionYears() == 2));
    ++g_checks;
    assert((j.costFor(3) == Money::of(3000)));
        // Q5: Journal bulk discount applies to the total subscription cost.
    ++g_checks;
    assert((j.costFor(9) == Money::of(9000)));
    ++g_checks;
    assert((j.costFor(10) == Money::of(9000)));
    ++g_checks;
    assert((j.costFor(11) == Money::of(9900)));
    assertThrows<std::invalid_argument>([&] { (void)(j.costFor(0)); });

    assertThrows<std::invalid_argument>([&] { (void)(Journal("J2",
                "Invalid Journal",
                "1234-5678",
                12,
                "Publisher",
                2026,
                Money::of(100),
                0)); });

    std::ostringstream journalOs;
    journalOs << j;
    ++g_checks;
    assert((journalOs.str().find("issn: 0360-0300") != std::string::npos));
    ++g_checks;
    assert((journalOs.str().find("issues per year: 4") != std::string::npos));
    ++g_checks;
    assert((journalOs.str().find("subscription years: 2") != std::string::npos));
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

    ++g_checks;
    assert((ebook.category() == ResourceCategory::EBook));
    ++g_checks;
    assert((ebook.isDigital()));
    ++g_checks;
    assert((ebook.authors().size() == 2));
    ++g_checks;
    assert((ebook.authors()[0] == "Author A"));
    ++g_checks;
    assert((ebook.isbn() == "978-1234567890"));
    ++g_checks;
    assert((ebook.format() == FileFormat::EPUB));
    ++g_checks;
    assert((ebook.drmProtected()));

    // Pricing is inherited unchanged from ElectronicResource.
    ++g_checks;
    assert((ebook.costFor(5) == Money::of(550)));
        // Q5: EBook inherits the electronic seat-pricing rule.
    ++g_checks;
    assert((ebook.costFor(50) == Money::of(5050)));
    ++g_checks;
    assert((ebook.costFor(51) == Money::of(5100)));
    assertThrows<std::invalid_argument>([&] { (void)(ebook.costFor(0)); });

    std::ostringstream ebookOs;
    ebookOs << ebook;

    ++g_checks;
    assert((ebookOs.str().find("access url: https://example.com/ebook") != std::string::npos));
    ++g_checks;
    assert((ebookOs.str().find("platform fee: 50.00") != std::string::npos));
    ++g_checks;
    assert((ebookOs.str().find("authors: Author A and Author B") != std::string::npos));
    ++g_checks;
    assert((ebookOs.str().find("isbn: 978-1234567890") != std::string::npos));
    ++g_checks;
    assert((ebookOs.str().find("format: EPUB") != std::string::npos));
    ++g_checks;
    assert((ebookOs.str().find("drm protected: yes") != std::string::npos));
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

    ++g_checks;
    assert((audiobook.category() == ResourceCategory::AudioBook));
    ++g_checks;
    assert((audiobook.isDigital()));
    ++g_checks;
    assert((audiobook.narrator() == "John Smith"));
    ++g_checks;
    assert((audiobook.durationMinutes() == 180));
    ++g_checks;
    assert((audiobook.costFor(5) == Money::of(420)));
        // Q5: AudioBook also inherits the electronic seat-pricing rule.
    ++g_checks;
    assert((audiobook.costFor(50) == Money::of(4020)));
    ++g_checks;
    assert((audiobook.costFor(51) == Money::of(4060)));
    assertThrows<std::invalid_argument>([&] { (void)(audiobook.costFor(0)); });

    std::ostringstream audiobookOs;
    audiobookOs << audiobook;
    ++g_checks;
    assert((audiobookOs.str().find(
            "access url: https://example.com/audiobook") != std::string::npos));
    ++g_checks;
    assert((audiobookOs.str().find("platform fee: 20.00") != std::string::npos));
    ++g_checks;
    assert((audiobookOs.str().find("narrator: John Smith") != std::string::npos));
    ++g_checks;
    assert((audiobookOs.str().find("duration (minutes): 180") != std::string::npos));


    Thesis thesis(
        "T1",
        "Distributed Systems Research",
        "IIIT Delhi",
        "M.Tech",
        "Dr. ABC",
        "IIIT Delhi",
        2026);

    ++g_checks;
    assert((thesis.category() == ResourceCategory::Thesis));
    ++g_checks;
    assert((!thesis.isDigital()));
    ++g_checks;
    assert((thesis.university() == "IIIT Delhi"));
    ++g_checks;
    assert((thesis.degree() == "M.Tech"));
    ++g_checks;
    assert((thesis.supervisor() == "Dr. ABC"));
    ++g_checks;
    assert((thesis.unitPrice() == Money::of(0)));
    ++g_checks;
    assert((thesis.costFor(1) == Money::of(0)));
    ++g_checks;
    assert((thesis.costFor(5) == Money::of(0)));
    assertThrows<std::invalid_argument>([&] { (void)(thesis.costFor(0)); });

    std::ostringstream thesisOs;
    thesisOs << thesis;
    ++g_checks;
    assert((thesisOs.str().find("university: IIIT Delhi") != std::string::npos));
    ++g_checks;
    assert((thesisOs.str().find("degree: M.Tech") != std::string::npos));
    ++g_checks;
    assert((thesisOs.str().find("supervisor: Dr. ABC") != std::string::npos));
}

static void testCatalog() {
    Catalog c;
    c.emplace<Book>("B1", "Clean Code", std::vector<std::string>{"M"}, "i", "P", 2008,
                    Money::of(1));
    c.emplace<Book>("B2", "Clean Architecture", std::vector<std::string>{"M"}, "i", "P",
                    2017, Money::of(1));
    c.emplace<ElectronicResource>("R1", "ACM Digital Library", "ACM", 2026, Money::of(1),
                                  "url");

    ++g_checks;
    assert((c.size() == 3));
    ++g_checks;
    assert((c.contains("B1")));
    ++g_checks;
    assert((c.find("nope") == nullptr));
    assertThrows<NotFoundError>([&] { (void)(c.get("nope")); });
    assertThrows<DuplicateIdError>([&] { (void)(c.emplace<Book>("B1", "dup", std::vector<std::string>{}, "", "", 1,
                                 Money::of(1))); });

    ++g_checks;
    assert((c.searchTitle("clean").size() == 2));
        // Q13: Search resources by author (case-insensitive partial match).
    ++g_checks;
    assert((c.searchAuthor("m").size() == 2));
    ++g_checks;
    assert((c.searchAuthor("M").size() == 2));
    ++g_checks;
    assert((c.searchAuthor("unknown").empty()));

    // Q13: Search resources by ISBN/ISSN.
    ++g_checks;
    assert((c.searchIsbnIssn("i").size() == 2));
    ++g_checks;
    assert((c.searchIsbnIssn("missing").empty()));

    // Q13: Search resources by inclusive publication-year range.
    ++g_checks;
    assert((c.searchPublicationYears(2008, 2017).size() == 2));
    ++g_checks;
    assert((c.searchPublicationYears(2008, 2008).size() == 1));
    ++g_checks;
    assert((c.searchPublicationYears(2018, 2025).empty()));

    // Q13: Reject an invalid publication-year range.
    assertThrows<std::invalid_argument>([&] { (void)(c.searchPublicationYears(2020, 2000)); });
    ++g_checks;
    assert((c.byCategory(ResourceCategory::ElectronicResource).size() == 1));
    ++g_checks;
    assert((c.where([](const Resource& r) { return r.isDigital(); }).size() == 1));

    ++g_checks;
    assert((c.holdings("B1") == 0));
    c.addHoldings("B1", 3);
    ++g_checks;
    assert((c.holdings("B1") == 3));
    assertThrows<std::invalid_argument>([&] { (void)(c.addHoldings("B1", -5)); });

    c.remove("R1");
    ++g_checks;
    assert((c.size() == 2));
    assertThrows<NotFoundError>([&] { (void)(c.remove("R1")); });
}

static void testBudget() {
    Budget b(Money::of(1000));
    b.setQuota(ResourceCategory::Book, {5, Money::of(400)});

    ++g_checks;
    assert((b.check(ResourceCategory::Book, 2, Money::of(200)).empty()));
    ++g_checks;
    assert((!b.check(ResourceCategory::Book, 6, Money::of(10)).empty()));   // units
    ++g_checks;
    assert((!b.check(ResourceCategory::Book, 1, Money::of(401)).empty()));  // spend
    ++g_checks;
    assert((!b.check(ResourceCategory::ElectronicResource, 1, Money::of(1001)).empty()));  // overall
    ++g_checks;
    assert((b.check(ResourceCategory::ElectronicResource, 1, Money::of(900)).empty()));    // no quota

    b.commit(ResourceCategory::Book, 4, Money::of(300));
    ++g_checks;
    assert((b.spent() == Money::of(300)));
    ++g_checks;
    assert((*b.unitsRemaining(ResourceCategory::Book) == 1));
    ++g_checks;
    assert((*b.spendRemaining(ResourceCategory::Book) == Money::of(100)));
    ++g_checks;
    assert((!b.unitsRemaining(ResourceCategory::ElectronicResource).has_value()));

    assertThrows<QuotaExceededError>([&] { (void)(b.commit(ResourceCategory::Book, 2, Money::of(10))); });
    assertThrows<BudgetExceededError>([&] { (void)(b.commit(ResourceCategory::ElectronicResource, 1, Money::of(800))); });
    assertThrows<std::invalid_argument>([&] { (void)(b.commit(ResourceCategory::ElectronicResource, 0, Money::of(1))); });
    ++g_checks;
    assert((b.spent() == Money::of(300)));  // failed commits changed nothing
}


static void testBudgetRollover() {
    Budget currentYear(Money::of(10000));

    // Spend 6,000; 4,000 remains.
    currentYear.commit(ResourceCategory::Book, 1, Money::of(6000));

    // Carry forward 50% of the unspent amount.
    Budget nextYear = currentYear.createNextYear(50.0);

    ++g_checks;
    assert((nextYear.total() == Money::of(2000)));
    ++g_checks;
    assert((nextYear.spent() == Money::of(0)));
    ++g_checks;
    assert((nextYear.remaining() == Money::of(2000)));

    // The original budget remains unchanged.
    ++g_checks;
    assert((currentYear.total() == Money::of(10000)));
    ++g_checks;
    assert((currentYear.spent() == Money::of(6000)));
    ++g_checks;
    assert((currentYear.remaining() == Money::of(4000)));

    // Carry forward 0% and 100%.
    ++g_checks;
    assert((currentYear.createNextYear(0.0).total() == Money::of(0)));
    ++g_checks;
    assert((currentYear.createNextYear(100.0).total() == Money::of(4000)));

    // Fractional percentage.
    ++g_checks;
    assert((currentYear.createNextYear(25.5).total() == Money::of(1020)));

    // Invalid percentages must be rejected.
    assertThrows<std::invalid_argument>([&] { (void)(currentYear.createNextYear(-1.0)); });
    assertThrows<std::invalid_argument>([&] { (void)(currentYear.createNextYear(101.0)); });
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

    ++g_checks;
    assert((acq.quote("R1", 5) == Money::of(100)));
    std::string why;
    ++g_checks;
    assert((acq.canPurchase("B1", 3, &why) && why.empty()));
    ++g_checks;
    assert((!acq.canPurchase("B1", 4, &why) && !why.empty()));
    ++g_checks;
    assert((!acq.canPurchase("nope", 1, &why)));

    const auto& rec = acq.purchase("B1", 2);
    ++g_checks;
    assert((rec.approved && rec.cost == Money::of(200) && rec.orderNo == 1));
    ++g_checks;
    assert((c.holdings("B1") == 2));

    assertThrows<QuotaExceededError>([&] { (void)(acq.purchase("B1", 2)); });
    assertThrows<NotFoundError>([&] { (void)(acq.purchase("nope", 1)); });
    ++g_checks;
    assert((acq.history().size() == 1));  // exceptions don't record

    auto res = acq.processBatch({{"R1", 10}, {"R1", 100}, {"B1", 1}, {"zzz", 1}, {"B1", 0}});
    ++g_checks;
    assert((res.size() == 5));
    ++g_checks;
    assert((res[0].approved && res[0].cost == Money::of(150)));
    ++g_checks;
    assert((!res[1].approved));  // 1050 > remaining 150
    ++g_checks;
    assert((res[2].approved));
    ++g_checks;
    assert((!res[3].approved && res[3].reason.find("not found") != std::string::npos));
    ++g_checks;
    assert((!res[4].approved));
    ++g_checks;
    assert((acq.totalSpent() == Money::of(450)));
    ++g_checks;
    assert((b.spent() == acq.totalSpent()));
    ++g_checks;
    assert((c.holdings("R1") == 10 && c.holdings("B1") == 3));
    ++g_checks;
    assert((acq.history().size() == 6));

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

    ++g_checks;
    assert((successfulBatch.size() == 2));
    ++g_checks;
    assert((successfulBatch[0].approved));
    ++g_checks;
    assert((successfulBatch[1].approved));
    ++g_checks;
    assert((atomicBudget.spent() == Money::of(300)));
    ++g_checks;
    assert((atomicCatalog.holdings("A1") == 1));
    ++g_checks;
    assert((atomicCatalog.holdings("A2") == 1));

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

    ++g_checks;
    assert((rejectedBatch.size() == 2));
    ++g_checks;
    assert((!rejectedBatch[0].approved));
    ++g_checks;
    assert((!rejectedBatch[1].approved));
    ++g_checks;
    assert((rejectedBudget.spent() == Money::of(0)));
    ++g_checks;
    assert((rejectedCatalog.holdings("B1") == 0));
    ++g_checks;
    assert((rejectedAcq.totalSpent() == Money::of(0)));

    // Q11: Individually valid requests that collectively exceed the budget
    // must also reject the entire batch.
    auto overBudgetBatch = rejectedAcq.processBatch(
        {{"B1", 2}, {"B2", 2}}, true);

    ++g_checks;
    assert((overBudgetBatch.size() == 2));
    ++g_checks;
    assert((!overBudgetBatch[0].approved));
    ++g_checks;
    assert((!overBudgetBatch[1].approved));
    ++g_checks;
    assert((rejectedBudget.spent() == Money::of(0)));
    ++g_checks;
    assert((rejectedCatalog.holdings("B1") == 0));
    ++g_checks;
    assert((rejectedCatalog.holdings("B2") == 0));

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

    ++g_checks;
    assert((acq.cheapestVendor("V1") == "Vendor B"));
    ++g_checks;
    assert((acq.quote("V1", 2) == Money::of(160)));

    const auto& record = acq.purchase("V1", 2);

    ++g_checks;
    assert((record.approved));
    ++g_checks;
    assert((record.vendor == "Vendor B"));
    ++g_checks;
    assert((record.preTaxCost == Money::of(160)));
    ++g_checks;
    assert((record.cost == Money::of(160)));
    ++g_checks;
    assert((catalog.holdings("V1") == 2));

    // Q12: The order report identifies the selected vendor.
    std::ostringstream report;
    acq.printReport(report);
    ++g_checks;
    assert((report.str().find("vendor: Vendor B") != std::string::npos));

        // Q12: Updating an existing vendor replaces its previous offer.
    acq.addVendorOffer("V1", "Vendor B", Money::of(150));
    ++g_checks;
    assert((acq.cheapestVendor("V1") == "Vendor C"));
    ++g_checks;
    assert((acq.quote("V1", 1) == Money::of(100)));

    // Q12: Invalid offers are rejected.
    assertThrows<std::invalid_argument>([&] { (void)(acq.addVendorOffer("V1", "", Money::of(50))); });

    assertThrows<std::invalid_argument>([&] { (void)(acq.addVendorOffer("V1", "Vendor D", Money::of(-1))); });

    assertThrows<NotFoundError>([&] { (void)(acq.addVendorOffer("UNKNOWN", "Vendor D", Money::of(50))); });

        // Q12: Updating an existing vendor replaces its previous offer.
    acq.addVendorOffer("V1", "Vendor B", Money::of(150));
    ++g_checks;
    assert((acq.cheapestVendor("V1") == "Vendor C"));
    ++g_checks;
    assert((acq.quote("V1", 1) == Money::of(100)));

    // Q12: Invalid offers are rejected.
    assertThrows<std::invalid_argument>([&] { (void)(acq.addVendorOffer("V1", "", Money::of(50))); });

    assertThrows<std::invalid_argument>([&] { (void)(acq.addVendorOffer("V1", "Vendor D", Money::of(-1))); });

    assertThrows<NotFoundError>([&] { (void)(acq.addVendorOffer("UNKNOWN", "Vendor D", Money::of(50))); });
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

    ++g_checks;
    assert((electronicAcq.cheapestVendor("E1") == "Vendor Y"));

    // Platform fee 500 + 2 seats * 80 = 660.
    ++g_checks;
    assert((electronicAcq.quote("E1", 2) == Money::of(660)));

    const auto& electronicRecord = electronicAcq.purchase("E1", 2);
    ++g_checks;
    assert((electronicRecord.approved));
    ++g_checks;
    assert((electronicRecord.vendor == "Vendor Y"));
    ++g_checks;
    assert((electronicRecord.preTaxCost == Money::of(660)));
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
    ++g_checks;
    assert((acq.quote("B1", 2) == Money::of(200)));
    ++g_checks;
    assert((acq.quote("R1", 5) == Money::of(100)));

    // Q6: Tax-inclusive quotes.
    ++g_checks;
    assert((acq.taxFor("B1", 2) == Money::of(20)));
    ++g_checks;
    assert((acq.quoteAfterTax("B1", 2) == Money::of(220)));

    ++g_checks;
    assert((acq.taxFor("R1", 5) == Money::of(20)));
    ++g_checks;
    assert((acq.quoteAfterTax("R1", 5) == Money::of(120)));

    // Q6: Purchase records preserve all three amounts.
    const auto& bookRecord = acq.purchase("B1", 2);
    ++g_checks;
    assert((bookRecord.preTaxCost == Money::of(200)));
    ++g_checks;
    assert((bookRecord.tax == Money::of(20)));
    ++g_checks;
    assert((bookRecord.cost == Money::of(220)));

    const auto& electronicRecord = acq.purchase("R1", 5);
    ++g_checks;
    assert((electronicRecord.preTaxCost == Money::of(100)));
    ++g_checks;
    assert((electronicRecord.tax == Money::of(20)));
    ++g_checks;
    assert((electronicRecord.cost == Money::of(120)));

    // Q6: Budget spending includes tax.
    ++g_checks;
    assert((b.spent() == Money::of(340)));
    ++g_checks;
    assert((acq.totalSpent() == Money::of(340)));

    // Q6: Reports show pre-tax, tax, and post-tax totals.
    std::ostringstream report;
    acq.printReport(report);

    ++g_checks;
    assert((report.str().find("pre-tax: 200.00") != std::string::npos));
    ++g_checks;
    assert((report.str().find("tax: 20.00") != std::string::npos));
    ++g_checks;
    assert((report.str().find("total: 220.00") != std::string::npos));
    ++g_checks;
    assert((report.str().find("Pre-tax total: 300.00") != std::string::npos));
    ++g_checks;
    assert((report.str().find("Tax total: 40.00") != std::string::npos));
    ++g_checks;
    assert((report.str().find("Post-tax total spent: 340.00") !=
          std::string::npos));

    // Q6: Reject negative tax rates.
    assertThrows<std::invalid_argument>([&] { (void)(acq.setTaxRates(TaxRates{-1.0, 0.0})); });

    // Q6: Overall budget checks use the post-tax cost.
    Budget smallBudget(Money::of(219));
    AcquisitionManager limitedAcq(c, smallBudget, TaxRates{10.0, 20.0});

    std::string reason;
    ++g_checks;
    assert((!limitedAcq.canPurchase("B1", 2, &reason)));
    ++g_checks;
    assert((reason.find("overall budget exceeded") != std::string::npos));

    assertThrows<BudgetExceededError>([&] { (void)(limitedAcq.purchase("B1", 2)); });
    ++g_checks;
    assert((smallBudget.spent() == Money::of(0)));

    // Q6: Category spend quotas also use the post-tax cost.
    Budget quotaBudget(Money::of(1000));
    quotaBudget.setQuota(ResourceCategory::Book,
                        {10, Money::of(219)});

    AcquisitionManager quotaAcq(c, quotaBudget, TaxRates{10.0, 20.0});

    ++g_checks;
    assert((!quotaAcq.canPurchase("B1", 2, &reason)));
    ++g_checks;
    assert((reason.find("spend quota exceeded") != std::string::npos));

    assertThrows<QuotaExceededError>([&] { (void)(quotaAcq.purchase("B1", 2)); });
    ++g_checks;
    assert((quotaBudget.spent() == Money::of(0)));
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
    ++g_checks;
    assert((b.distinctTitlesFor(ResourceCategory::Book) == 0));

    // First title is accepted.
    ++g_checks;
    assert((acq.canPurchase("B1", 2, &reason)));
    acq.purchase("B1", 2);

    ++g_checks;
    assert((b.distinctTitlesFor(ResourceCategory::Book) == 1));

    // Repeated purchases of the same ID do not consume another title slot.
    ++g_checks;
    assert((acq.canPurchase("B1", 1, &reason)));
    acq.purchase("B1", 1);

    ++g_checks;
    assert((b.distinctTitlesFor(ResourceCategory::Book) == 1));

    // A second distinct title is accepted.
    ++g_checks;
    assert((acq.canPurchase("B2", 1, &reason)));
    acq.purchase("B2", 1);

    ++g_checks;
    assert((b.distinctTitlesFor(ResourceCategory::Book) == 2));

    // A third distinct title is rejected.
    ++g_checks;
    assert((!acq.canPurchase("B3", 1, &reason)));
    ++g_checks;
    assert((reason.find("distinct-title limit exceeded") !=
          std::string::npos));

    assertThrows<QuotaExceededError>([&] { (void)(acq.purchase("B3", 1)); });

    // Rejected purchases do not consume a title slot.
    ++g_checks;
    assert((b.distinctTitlesFor(ResourceCategory::Book) == 2));

    // Removing the limit allows another distinct title.
    b.removeTitleLimit(ResourceCategory::Book);

    ++g_checks;
    assert((!b.titleLimitFor(ResourceCategory::Book).has_value()));
    ++g_checks;
    assert((acq.canPurchase("B3", 1, &reason)));

    acq.purchase("B3", 1);

    ++g_checks;
    assert((b.distinctTitlesFor(ResourceCategory::Book) == 3));

    // A negative title limit is invalid.
    assertThrows<std::invalid_argument>([&] { (void)(b.setTitleLimit(ResourceCategory::Book, -1)); });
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

    ++g_checks;
    assert((c.holdings("B1") == 3));
    ++g_checks;
    assert((b.spent() == Money::of(330)));
    ++g_checks;
    assert((b.distinctTitlesFor(ResourceCategory::Book) == 1));

    // Cancel the first purchase.
    const PurchaseRecord& cancellation = acq.cancel(firstOrder);

    ++g_checks;
    assert((cancellation.isCancellation));
    ++g_checks;
    assert((cancellation.cancelledOrderNo == firstOrder));
    ++g_checks;
    assert((c.holdings("B1") == 1));
    ++g_checks;
    assert((b.spent() == Money::of(110)));
    ++g_checks;
    assert((acq.totalSpent() == Money::of(110)));

    // The second active purchase keeps the title counted.
    ++g_checks;
    assert((b.distinctTitlesFor(ResourceCategory::Book) == 1));

    // The original purchase remains in history and is marked cancelled.
    bool originalFound = false;

    for (const auto& rec : acq.history()) {
        if (rec.orderNo == firstOrder) {
            originalFound = true;
            ++g_checks;
    assert((rec.cancelled));
            ++g_checks;
    assert((!rec.isCancellation));
        }
    }

    ++g_checks;
    assert((originalFound));

    // The title limit still rejects a different resource.
    std::string reason;
    ++g_checks;
    assert((!acq.canPurchase("B2", 1, &reason)));

    // A purchase cannot be cancelled twice.
    assertThrows<std::invalid_argument>([&] { (void)(acq.cancel(firstOrder)); });

    // Cancel the remaining purchase of B1.
    acq.cancel(secondOrder);

    ++g_checks;
    assert((c.holdings("B1") == 0));
    ++g_checks;
    assert((b.spent() == Money::of(0)));
    ++g_checks;
    assert((acq.totalSpent() == Money::of(0)));
    ++g_checks;
    assert((b.distinctTitlesFor(ResourceCategory::Book) == 0));

    // The title slot is now available for B2.
    ++g_checks;
    assert((acq.canPurchase("B2", 1, &reason)));

    // Nonexistent orders cannot be cancelled.
    assertThrows<std::invalid_argument>([&] { (void)(acq.cancel(999)); });

    // Reports show net spending and cancellation records.
    std::ostringstream report;
    acq.printReport(report);

    ++g_checks;
    assert((report.str().find("CANCELLED") != std::string::npos));
    ++g_checks;
    assert((report.str().find("Pre-tax total: 0.00") != std::string::npos));
    ++g_checks;
    assert((report.str().find("Tax total: 0.00") != std::string::npos));
    ++g_checks;
    assert((report.str().find("Post-tax total spent: 0.00") !=
          std::string::npos));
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

    ++g_checks;
    assert((departments.hasDepartment("Computer Science")));
    ++g_checks;
    assert((departments.hasDepartment("Physics")));
    ++g_checks;
    assert((!departments.hasDepartment("Chemistry")));

    // Each department starts with its own independent budget.
    ++g_checks;
    assert((departments.budgetFor("Computer Science").spent() == Money::of(0)));
    ++g_checks;
    assert((departments.budgetFor("Physics").spent() == Money::of(0)));

    // Purchase for Computer Science.
    const auto& csPurchase =
        departments.purchase("Computer Science", "B1", 2);

    ++g_checks;
    assert((csPurchase.approved));
    ++g_checks;
    assert((csPurchase.cost == Money::of(200)));
    ++g_checks;
    assert((departments.budgetFor("Computer Science").spent() ==
          Money::of(200)));

    // Physics spending remains unchanged.
    ++g_checks;
    assert((departments.budgetFor("Physics").spent() == Money::of(0)));

    // Physics can purchase independently, despite the CS purchase.
    const auto& physicsPurchase =
        departments.purchase("Physics", "B2", 1);

    ++g_checks;
    assert((physicsPurchase.approved));
    ++g_checks;
    assert((physicsPurchase.cost == Money::of(200)));
    ++g_checks;
    assert((departments.budgetFor("Physics").spent() == Money::of(200)));

    // The shared catalog reflects purchases from both departments.
    ++g_checks;
    assert((c.holdings("B1") == 2));
    ++g_checks;
    assert((c.holdings("B2") == 1));

    // A purchase exceeding Physics' remaining budget is rejected.
    std::string reason;
    ++g_checks;
    assert((!departments.canPurchase("Physics", "B2", 1, &reason)));
    ++g_checks;
    assert((!reason.empty()));

    // Unknown departments are handled without throwing in canPurchase().
    ++g_checks;
    assert((!departments.canPurchase("Chemistry", "B1", 1, &reason)));
    ++g_checks;
    assert((reason.find("department not found") != std::string::npos));

    // Duplicate department names are rejected.
    assertThrows<std::invalid_argument>([&] { (void)(departments.addDepartment("Physics", Money::of(100))); });

    // Empty department names are rejected.
    assertThrows<std::invalid_argument>([&] { (void)(departments.addDepartment("", Money::of(100))); });

    // Unknown departments are rejected by budgetFor().
    assertThrows<std::invalid_argument>([&] { (void)(departments.budgetFor("Chemistry")); });

    // Batch requests are charged to their respective departments.
    const auto batchResults = departments.processBatch({
        {"Computer Science", "B1", 1},
        {"Physics", "B1", 1},
        {"Chemistry", "B1", 1}
    });

    ++g_checks;
    assert((batchResults.size() == 3));
    ++g_checks;
    assert((batchResults[0].approved));
    ++g_checks;
    assert((batchResults[1].approved));
    ++g_checks;
    assert((!batchResults[2].approved));

    ++g_checks;
    assert((departments.budgetFor("Computer Science").spent() ==
          Money::of(300)));
    ++g_checks;
    assert((departments.budgetFor("Physics").spent() ==
          Money::of(300)));

    // Each department maintains its own purchase history.
    ++g_checks;
    assert((departments.acquisitionFor("Computer Science").history().size() ==
          2));
    ++g_checks;
    assert((departments.acquisitionFor("Physics").history().size() == 2));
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

    ++g_checks;
    assert((lending.borrowedCount("P1", "B1") == 1));
    ++g_checks;
    assert((lending.borrowedCount("P2", "B1") == 1));
    ++g_checks;
    assert((lending.totalBorrowed("B1") == 2));

    // No copies remain available.
    assertThrows<std::runtime_error>([&] { (void)(lending.borrow("P3", "B1")); });

    // Returning a copy makes it available again.
    lending.returnItem("P1", "B1");
    ++g_checks;
    assert((lending.borrowedCount("P1", "B1") == 0));
    ++g_checks;
    assert((lending.totalBorrowed("B1") == 1));

    lending.borrow("P3", "B1");
    ++g_checks;
    assert((lending.totalBorrowed("B1") == 2));

    // A patron cannot return a copy they did not borrow.
    assertThrows<std::runtime_error>([&] { (void)(lending.returnItem("P1", "B1")); });

    // Electronic resources: opening and closing sessions.
    lending.openSession("P1", "R1");
    lending.openSession("P2", "R1");

    ++g_checks;
    assert((lending.sessionCount("P1", "R1") == 1));
    ++g_checks;
    assert((lending.sessionCount("P2", "R1") == 1));
    ++g_checks;
    assert((lending.totalSessions("R1") == 2));

    // All licensed seats are occupied.
    assertThrows<std::runtime_error>([&] { (void)(lending.openSession("P3", "R1")); });

    // Closing a session frees a seat.
    lending.closeSession("P1", "R1");
    ++g_checks;
    assert((lending.sessionCount("P1", "R1") == 0));
    ++g_checks;
    assert((lending.totalSessions("R1") == 1));

    lending.openSession("P3", "R1");
    ++g_checks;
    assert((lending.totalSessions("R1") == 2));

    // A patron cannot close a session they did not open.
    assertThrows<std::runtime_error>([&] { (void)(lending.closeSession("P1", "R1")); });

    // Enforce the distinction between physical and electronic resources.
    assertThrows<std::invalid_argument>([&] { (void)(lending.openSession("P1", "B1")); });
    assertThrows<std::invalid_argument>([&] { (void)(lending.borrow("P1", "R1")); });

    // Invalid patron IDs and unknown resource IDs.
    assertThrows<std::invalid_argument>([&] { (void)(lending.borrow("", "B1")); });
    assertThrows<NotFoundError>([&] { (void)(lending.openSession("P1", "UNKNOWN")); });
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
std::cout << g_checks << "/" << g_checks << " checks passed\n";
return 0;
}
