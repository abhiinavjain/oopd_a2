#pragma once

#include <string>

#include "bookmgmt/Resource.h"

namespace bookmgmt {

// Thesis is derived from Resource because it is a general catalog resource.
// The assignment does not give it digital-resource or electronic licensing
// behavior, so the base Resource class is the suitable choice.
class Thesis : public Resource {
public:
    Thesis(std::string id,
           std::string title,
           std::string university,
           std::string degree,
           std::string supervisor,
           std::string publisher,
           int year,
           Money unitPrice = Money{});

    const std::string& university() const { return university_; }
    const std::string& degree() const { return degree_; }
    const std::string& supervisor() const { return supervisor_; }

    ResourceCategory category() const override {
        return ResourceCategory::Thesis;
    }

protected:
    void printDetails(std::ostream& os) const override;

private:
    std::string university_;
    std::string degree_;
    std::string supervisor_;
};

}  // namespace bookmgmt