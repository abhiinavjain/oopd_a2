# OOPD Assignment 2 — My Design Choices

In this document, I have explained the main choices I made while designing the classes and features for the assignment. I have tried to explain not only what I added, but also why I chose that approach.

## 1. Overall design

### 1.1 Class tree

```text
                         Resource
                       (base class)
                      /            \
                   Book        ElectronicResource
                                  |
                                 EBook

             Journal, AudioBook and Thesis
             are also specialised resources
```

The exact inheritance of `AudioBook` and `Thesis` should match the final code. I have kept the diagram simple here so that it can be updated if their base classes differ.

I used a common `Resource` base class because all items in the catalogue share some information and behaviour. For example, each resource needs common details and must be searchable in the catalogue. At the same time, different types of resources can have different fields and prices.

I chose inheritance where it helps represent a real relationship between classes. I did not want every resource to have all the fields of a book, because fields such as ISBN or book-specific details do not make sense for every type.

### 1.2 How the main classes work together

```text
                   AcquisitionManager
                           |
             -----------------------------
             |                           |
          Catalog                      Budget
             |
         Resources

                   LendingManager
                           |
                Uses catalogue information
                to manage loans and sessions
```

I kept these responsibilities separate because each class has a different job:

- `Catalog` stores resources and provides lookup and search operations.
- `Budget` checks spending limits and quotas.
- `AcquisitionManager` manages quotations, purchases, and purchase history.
- `LendingManager` manages print loans and electronic sessions.

I chose this structure so that one class does not have to handle everything. For example, the lending code should not need to manage purchase budgets, and the catalogue should not need to keep track of which patron has borrowed a copy.

### 1.3 Purchase flow

```text
Purchase request
      |
Find the resource
      |
Calculate the price
      |
Apply discounts and taxes
      |
Check budget and quotas
      |
Complete the purchase
      |
Update holdings and history
```

I want the program to check the required conditions before making a purchase. If a purchase is rejected, it should not change the budget, holdings, or quota counts. This keeps the program's state consistent.

## General choices I followed

- **Encapsulation:** I kept information and behaviour with the class that is responsible for it.
- **Inheritance:** I used a common base class for shared resource behaviour and specialised classes for extra details.
- **Polymorphism:** I used the common resource interface so that the acquisition code can work with different resource types without checking every type separately.
- **Separate responsibilities:** I kept catalogue, budget, acquisition, and lending operations separate.
- **Validation:** I checked invalid input rather than allowing invalid data to enter the system.
- **Compatibility:** Where the assignment did not ask for a behaviour change, I tried to keep the existing behaviour working.

---

## Q1. Journal

I made `Journal` a specialised resource and added journal-specific information such as ISSN, issues per year, and subscription duration.

**Why I chose this:** A journal is a catalogue resource, but it is not a book. I therefore wanted it to use the common resource features without giving it book-specific fields.

I gave it its own category so that the program can identify journal purchases separately. This is also useful when the budget has a separate quota for journals.

I kept the journal cost calculation inside the `Journal` class. The total depends on the subscription price, number of copies, and subscription duration. I chose this approach because the class that knows the journal's pricing rule should calculate its cost. The acquisition manager can then request the cost without knowing the formula for every resource type.

I also validate the subscription duration so that an invalid duration is not accepted. In `printDetails()`, I reuse the common details and add the journal-specific fields instead of printing all the common fields again.

**Cases I would test:** default duration, a multi-year subscription, multiple copies, invalid duration, category recognition, and printed details.

## Q2. EBook

I made `EBook` derive from `ElectronicResource` and added e-book information such as authors, ISBN, file format, and DRM status.

**Why I chose this:** An e-book is accessed electronically, so I wanted to reuse the common electronic-resource behaviour instead of implementing the same behaviour again.

I reused the inherited pricing where it already matched the required behaviour. This avoids keeping two copies of the same pricing logic, which could become different if one copy is updated later.

I gave e-books their own category because the system may need to apply a separate quota to them. I also call the parent's `printDetails()` and then print the extra e-book information. This lets me reuse the existing output and add only what is new.

**About duplication between `Book` and `EBook`:** Both classes may need some of the same bibliographic information, such as authors and ISBN. If I were refactoring this part, I would move only the genuinely shared information or behaviour into a common abstraction. I would still keep physical-book pricing and electronic-resource pricing separate, because the two do not necessarily follow the same rules.

**Cases I would test:** supported file formats, DRM information, category, inherited pricing, and the combined printed details.

## Q3. AudioBook and Thesis

I added audiobook-specific information such as narrator and duration, and thesis-specific information such as university, degree, and supervisor.

**Why I chose this:** These details apply only to these resource types, so I did not want to add them to the common `Resource` class. Doing so would make unrelated resource types carry fields they do not need.

I wanted both types to work with the common catalogue and acquisition operations. Their base classes should reflect their actual relationship to other classes, rather than being chosen only to reuse a few lines of code.

If a thesis has special pricing, I would handle that through the resource pricing interface. This means the acquisition manager can ask for the price in the same way for every resource, rather than checking whether the resource is a thesis.

**Cases I would test:** resource category, the extra fields, printed details, and any special pricing behaviour.

## Q4. Hardcover pricing

I applied a 20% increase to the price of a hardcover book.

**Why I chose this:** I wanted the hardcover rule to be handled in the pricing logic instead of repeating it in the quotation and purchase code. That way, both places use the same calculation and show the same amount.

I also wanted the increase to apply only to hardcover books, not to every resource.

**Cases I would test:** a normal book, a hardcover book, and an order containing more than one copy.

## Q5. Bulk discounts

I handled the two discount rules separately:

- Print items get a 10% discount when at least 10 copies are bought in one order.
- For electronic resources, the first 50 seats are charged at the full price, and each additional seat costs half the normal price.

**Why I chose this:** The rules work differently. The print discount depends on reaching a quantity threshold. The electronic discount applies only to the seats after the first 50. For example, for 52 seats, I would charge the first 50 at full price and the remaining 2 at half price.

I wanted quotation and purchase to use the same calculation. Otherwise, the quoted price could differ from the amount actually charged.

**Cases I would test:** print orders below, at, and above 10 copies; electronic orders at and above 50 seats; and platform fees where applicable.

## Q6. Configurable taxes

I added separate configurable tax rates for print and electronic resources. I also kept pre-tax cost, tax, and post-tax cost separate in the report.

**Why I chose this:** Tax rates may change, so I did not want them fixed in different parts of the code. Keeping the rates configurable makes them easier to update. Showing the tax separately also makes it easier to understand how the final price was calculated.

I check the budget and category quota against the post-tax amount because that is the amount the department actually has to pay. A purchase might fit within the limit before tax but go over it after tax. I also reject invalid tax rates, such as negative rates under this design.

**Cases I would test:** both tax rates, report calculations, invalid rates, and purchases that exceed a budget or quota only after tax. A rejected purchase should not change the amount already spent.

## Q7. Limit on distinct titles

I treated the title limit as a limit on different titles, not on the total number of copies.

**Why I chose this:** If the library buys 10 copies of the same title, it has bought 10 copies but only one distinct title. If it buys one copy each of 10 different titles, it has 10 distinct titles.

I track this separately for each category because different categories may have different limits. Before accepting a purchase, the system needs to know whether the title is already counted or whether it adds a new title.

I also considered cancellation. If one order is cancelled, the title should not automatically be removed from the count if another active purchase still includes that title.

**Cases I would test:** the first title, extra copies of an existing title, a new title, exceeding the limit, and the effect of cancellation.

## Q8. Cancellation

I kept the original approved purchase in the history and added a separate cancellation record.

**Why I chose this:** I did not want cancellation to erase what happened earlier. Keeping both records makes it possible to see that a purchase was made and then cancelled.

A purchase can affect more than the money spent. It may also use quota capacity, count towards the distinct-title limit, and increase catalogue holdings. Therefore, cancellation should reverse all the effects that apply to that purchase, not just refund the money.

I also wanted to prevent the same purchase from being cancelled twice. Otherwise, the system could refund the same amount more than once.

**Cases I would test:** refund amount, restored quota, reduced holdings, preserved original record, new cancellation record, and attempts to cancel an invalid or already-cancelled purchase.

## Q9. Department budgets

I gave each department its own budget and quota information, and made the purchase request identify the department.

**Why I chose this:** One department's purchases should not reduce another department's available budget. Keeping the information separate also makes departmental reports more useful.

I reused the existing budget rules for each department instead of creating a different set of rules. This helps keep quota and spending checks consistent.

**Cases I would test:** a purchase charged to one department, the updated balance for that department, and confirmation that the other departments remain unchanged. I would also test invalid department identifiers.

## Q10. Year-end rollover

I added a configurable percentage for carrying some of the unspent budget into the next year.

**Why I chose this:** The amount carried forward should depend on what is left after spending, not on the original allocation. I separated the percentage from the calculation so that the policy can be changed without rewriting the whole calculation.

The basic idea is:

```text
Unspent amount = Current allocation - Amount spent
Carry-forward = Unspent amount × Rollover percentage
Next year's allocation = Next year's base allocation + Carry-forward
```

I would keep the previous year's records so that starting a new year does not remove the old year's information.

**Cases I would test:** no spending, partial spending, zero rollover, the maximum allowed percentage, and preservation of the previous year's records.

## Q11. All-or-nothing batch processing

I added an all-or-nothing option for batch purchases.

**Why I chose this:** In this mode, I want either every request in the batch to succeed or none of them to be committed. If one request fails, the program should not keep the earlier purchases from that same batch.

I also considered that requests must be checked together. Two requests might each fit within the budget when checked separately but exceed the budget when combined. The checks should include quotas, title limits, missing resources, and the effect of earlier requests in the same batch.

I would pre-check the whole batch or use a reliable rollback method. Whichever method is used, a failed batch should not leave changes in spending, quotas, holdings, title counts, or purchase history.

**Cases I would test:** a batch where all requests succeed, a batch with one invalid request, and a batch where the requests together exceed a limit. After a failed atomic batch, I would check that no purchase from it remains committed.

## Q12. Vendors

I allowed a resource to have multiple vendor offers, with each offer containing the vendor and its price. The system selects the cheapest offer and records the selected vendor with the purchase.

**Why I chose this:** The resource and the vendor offer represent different things. The catalogue describes the item, while a vendor offer describes where I can buy it and at what price. Keeping these separate avoids storing the same title as multiple catalogue resources just because it is available from different vendors.

I wanted the quotation and purchase to use the same cheapest-vendor rule. This keeps the quoted price consistent with the final purchase. Recording the vendor also makes it clear where the item was purchased from.

**Cases I would test:** multiple offers for one title, selection of the cheapest offer, price for multiple copies, and vendor information in the order record and report.

## Q13. Catalogue searches

I added searches for author, ISBN/ISSN, and a publication-year range to the catalogue.

**Why I chose this:** The catalogue owns the resources, so I wanted it to handle searching too. A user may know the author's name, an identifier, or only an approximate publication period. Supporting different search methods makes the catalogue more useful.

I used a year range so that users do not have to search one year at a time. I also wanted the results to refer to the resources stored in the catalogue rather than create separate copies of them.

**Cases I would test:** matching an identifier, author search, the start and end of a year range, no matches, and searches across different resource types. Searching should not change the catalogue.

## Q14. Lending

```text
Catalog
   |
LendingManager
   |-------------------------|
   |                         |
Print loans             Electronic sessions
Available copies        Licensed-seat limit
```

I created a separate `LendingManager` for borrowing print resources and managing electronic sessions.

**Why I chose this:** Lending is different from storing resource information. The catalogue needs to know what resources exist, while the lending manager needs to know which copies are borrowed or how many electronic seats are in use.

For print resources, I check how many copies are available before allowing a loan. For electronic resources, I check the number of active sessions against the licensed-seat limit. I keep these checks separate because a physical copy and an electronic seat have different limits.

I also check invalid returns, attempts to open too many sessions, attempts to close a session that does not exist, and requests for unknown resources.

**Cases I would test:** successful borrow and return, no copies available, invalid return, sessions within and over the limit, closing a session, and unknown resources.

## Q15. Currency-aware Money

I updated `Money` so that it stores the amount in minor units along with a currency code. I kept the existing factory methods available and used INR as the default currency.

**Why I chose this:** Storing money in integer minor units helps avoid common floating-point rounding problems. Keeping the old factory methods working also helps preserve compatibility with the existing code.

I validate the currency code when creating a `Money` object. I also do not allow arithmetic or comparisons between different currencies. For example, comparing 100 INR with 100 USD using only their numeric amounts would be misleading. Since there is no exchange-rate rule in this design, I throw an exception instead of silently mixing the currencies.

I kept `toString()` in the existing numeric format so that adding currency support does not unexpectedly change old output.

**Cases I would test:** default INR currency, an explicitly supplied currency, invalid currency codes, arithmetic with the same currency, mixed-currency operations, and compatibility with the old API and output.

## Q16. Replacing test macros with `assert`

I replaced the custom check macros with the standard C++ `assert` facility and used a helper for checking exceptions.

**Why I chose this:** The assignment asks for standard assertions, so I wanted the tests to use `assert` rather than custom macros. Exception tests need a little extra handling because I must check that the expected type of exception was thrown, not just that some exception occurred.

I kept a counter so that the test program can print how many checks passed. One important point is that `assert` is disabled when `NDEBUG` is defined. Because of this, I need to run the tests in a build configuration where assertions are enabled.

**Cases I would test:** a normal true assertion, the expected exception, no exception, the wrong exception type, and the complete test executable.

---

## Conclusion

I separated the responsibilities of resources, catalogue storage, budgets, purchases, and lending so that each part has a clear job. I used inheritance and virtual functions where they help different resource types work through a common interface.

I also tried to keep the system consistent. The quotation and purchase should calculate the same price, rejected operations should not leave partial changes, cancellation should reverse the effects of the original purchase, and operations should not silently mix different currencies. These are the main reasons behind the design choices described above.

## Prompts I Used While Completing the Assignment

I used AI as a helper while working through the assignment. I worked on the questions one by one, checked the existing code before making changes, and asked for tests and explanations along the way. The prompts below are organised versions of the instructions for each part of the work, not a word-for-word export of every earlier chat message.

### Main prompt used before starting

> I am working on OOPD Assignment 2 for the C++17 BookManagement project. First, read the assignment PDF and inspect the existing project structure and code. Treat the assignment PDF as the main source for the requirements. Do not guess how the existing code works. Explain the current design and identify the right places to make changes before editing anything.
>
> I want to solve the assignment one question at a time, from Q1 to Q16. For every question, explain the design choice in simple English, implement the change in the existing style, add tests for normal cases and edge cases, update the demo if needed, and run the build and tests. Preserve existing behaviour unless the assignment asks for a change. Keep the code compatible with C++17 and warning-free with `-Wall -Wextra`. Do not remove or rewrite unrelated code. After each step, explain what changed and why.

### Q1 — Journal

> Implement Q1 from the assignment PDF in the existing BookManagement project. Add a `Journal` resource with the journal-specific fields and behaviour required by the assignment. Follow the existing `Resource` design and inspect the extension points before choosing the implementation. Validate the subscription duration, implement the correct cost calculation, and make sure the journal has the correct category and printed details. Add tests for normal use, multiple copies, invalid duration, category, and output. Update the demo if useful, then build and run all tests. Explain the changes in simple English.

### Q2 — EBook

> Implement Q2 from the assignment PDF. Add `EBook` using the existing resource hierarchy and avoid unnecessary duplication between `Book` and `EBook`. First inspect which fields and behaviours can safely be reused and which should stay different. Add the required e-book details, category, pricing behaviour, and output. Keep the existing public API working unless the assignment requires a change. Add tests for the new behaviour and for compatibility with the existing tests. Build and run the full test suite, then explain why this design makes sense.

### Q3 — AudioBook and Thesis

> Implement Q3 from the assignment PDF by adding `AudioBook` and `Thesis`. Inspect the existing classes and the exact requirements before deciding their base classes. Keep type-specific fields in the relevant classes instead of adding unrelated fields to the common base class. Implement the required pricing, category, and printed details. Add tests for their fields and behaviour, including edge cases, and update the demo. Build and run all tests. Explain the inheritance choices and why you made them.

### Q4 — Hardcover price increase

> Implement Q4 according to the assignment PDF: a hardcover book costs 20% more. Find the existing pricing path and apply the increase in one appropriate place so that quotation and purchase use the same calculation. Make sure the increase applies only to hardcover books and does not affect other resource types. Add tests comparing regular and hardcover prices, including multiple copies. Run the full test suite and explain the change.

### Q5 — Bulk discounts

> Implement Q5 from the assignment PDF. Add the specified bulk-discount rules for print resources and electronic resources. Pay close attention to the quantity thresholds and to how electronic seats beyond the stated threshold are priced. Keep price calculation consistent between quotes and purchases. Add boundary tests just below, at, and above each threshold, along with tests for multiple quantities and any applicable fees. Build and run all tests, then explain the calculations with a small example.

### Q6 — Configurable tax rates

> Implement Q6 from the assignment PDF. Add configurable tax rates for the required resource groups and report pre-tax cost, tax, and post-tax cost separately. Inspect how budgets and quotas are currently checked, then ensure that the required checks use the post-tax amount. Validate tax-rate inputs. Add tests for the tax calculations, invalid rates, and cases where an order fits before tax but exceeds a budget or quota after tax. Make sure a rejected purchase does not partially change the system. Run all tests and explain the result.

### Q7 — Maximum number of distinct titles

> Implement Q7 from the assignment PDF. Add the maximum number of distinct titles allowed per category. Treat a distinct title differently from the number of copies: buying more copies of a title already counted should not count as a new title. Check the existing purchase and holdings logic before deciding how to track titles. Consider repeated purchases and cancellations so that a title is counted correctly. Add tests for an existing title, a new title, reaching the limit, exceeding it, and cancellation. Run the full test suite and explain the design.

### Q8 — Purchase cancellation

> Implement Q8 from the assignment PDF. Add cancellation so that it reverses the effects of the original purchase, including the applicable refund, quota usage, holdings, and title counts. Keep the original purchase record and add a separate cancellation record instead of deleting history. Prevent an invalid purchase or the same purchase from being cancelled more than once. Add tests for successful cancellation, each restored value, preserved history, and invalid or repeated cancellation. Check that rejected cancellation attempts do not change the state. Build and run all tests, then explain the behaviour.

### Q9 — Department budgets and quotas

> Implement Q9 from the assignment PDF. Support separate budgets and quotas for departments. Inspect the current budget and acquisition design and reuse its existing rules where possible instead of duplicating them. Make sure each purchase is charged to the correct department and that one department's spending does not change another department's balance. Add tests for independent budgets, quotas, department-specific purchases, and invalid department identifiers. Run all tests and explain how the responsibilities are separated.

### Q10 — Year-end budget rollover

> Implement Q10 from the assignment PDF. Add the configurable rollover percentage for unspent budget. Use the actual unspent amount when calculating the carry-forward, validate the percentage according to the assignment's rules, and keep previous-year information available. Add tests for no spending, partial spending, zero rollover, the permitted percentage boundaries, and the next year's allocation. Run the full test suite and explain the formula with an example.

### Q11 — All-or-nothing batch purchases

> Implement Q11 from the assignment PDF. Add an all-or-nothing mode for batch processing: either every request in the batch is committed or none of them is. Inspect the existing `processBatch` logic and choose a safe approach, such as validating the complete batch before committing it or using reliable rollback. Check combined effects as well as each request individually, including budget, tax, quotas, distinct-title limits, and missing resources. A failed batch must not leave partial changes in spending, holdings, quotas, title counts, or committed purchase history. Add tests for a successful batch and batches that fail for different reasons. Run all tests and explain how consistency is maintained.

### Q12 — Vendors and cheapest offer

> Implement Q12 from the assignment PDF. Support multiple vendor offers for a resource and select the cheapest eligible offer according to the assignment requirements. Keep vendor offers separate from the resource's catalogue identity. Make sure the quote and purchase use a consistent vendor-selection and pricing rule, and record the selected vendor in the purchase information or history. Add tests with multiple vendors, different prices, multiple copies, and the recorded vendor. Include any tie-handling required by the specification. Build and run all tests, then explain the design.

### Q13 — Catalogue searches

> Implement Q13 from the assignment PDF. Add catalogue searches for author, ISBN/ISSN, and a publication-year range, following the exact requirements for the resource types and fields. Reuse the existing catalogue structure and return references to the stored resources rather than unnecessary copies. Handle boundary years and searches with no results. Add tests for successful matches, no matches, year-range boundaries, and different resource types. Build and run all tests and explain how the search methods work.

### Q14 — Lending

> Implement Q14 from the assignment PDF by adding a `LendingManager` for print-resource loans and electronic-resource sessions. Inspect the catalogue and resource interfaces before implementing it. For print resources, check available copies and handle borrowing and returning. For electronic resources, enforce the licensed-seat limit and manage active sessions. Reject invalid operations, such as borrowing when no copy is available, returning something that was not borrowed, exceeding the seat limit, or closing a session that does not exist. Add tests for normal use, limits, and invalid operations. Register the source and tests in CMake, update the demo, build, and run `ctest --test-dir build --output-on-failure`. Explain why lending is separate from the catalogue.

### Q15 — Currency-aware Money

> Implement Q15 from the assignment PDF by extending `Money` to support a currency code. Preserve the existing API and behaviour wherever the assignment allows it. Store amounts in minor units, validate the currency code according to the requirements, and make arithmetic and comparisons between different currencies throw `std::invalid_argument` rather than silently mixing them. Keep the existing `toString()` output compatible unless the assignment explicitly requires a change. Add tests for the default currency, explicit currencies, invalid codes, same-currency arithmetic and comparisons, mixed-currency operations, and old API compatibility. Build and run the full test suite and explain the reasoning.

### Q16 — Replace custom test macros with `assert`

> Implement Q16 from the assignment PDF. Replace the custom `CHECK` and `CHECK_THROWS` macros with standard C++ `assert` checks while keeping the tests' meanings the same. For exception tests, make sure the expected exception type is checked; catching a different exception must not count as success. Keep a useful total check count if possible. Inspect the build configuration because assertions are disabled when `NDEBUG` is defined. Run the test executable and the complete CTest suite, and explain the changes and any limitation of using `assert`.

### Final review prompt

> Review the completed Q1–Q16 implementation against the assignment PDF. Do not assume a requirement is complete just because the code compiles. Check the public behaviour, validation, pricing calculations, budget and quota updates, cancellation, batch atomicity, vendor selection, search results, lending limits, currency handling, and tests. Check that the demo includes examples of the new features, CMake includes the required source files, and the project builds under C++17 with `-Wall -Wextra`. Run the available tests and report any failures honestly. Do not make unrelated changes. Finally, help me write `ANSWERS.md` in first person and simple English, explaining what I did and why I chose each design.

### How I used these prompts

I used the prompts as a guide to work through the assignment in small steps. For each question, the important parts were to read the requirement, understand the existing code, make a focused change, add tests, run the build, and explain the reason for the design. I still needed to check the implementation and test results rather than assuming that generated code was correct.
