#include "bookmgmt/EBook.h"

#include <ostream>
#include <sstream>
#include <utility>

namespace bookmgmt {

const char* fileFormatName(FileFormat format) {
    switch (format) {
        case FileFormat::PDF:
            return "PDF";
        case FileFormat::EPUB:
            return "EPUB";
        case FileFormat::HTML:
            return "HTML";
    }
    return "Unknown";
}

EBook::EBook(std::string id,
             std::string title,
             std::vector<std::string> authors,
             std::string isbn,
             FileFormat format,
             bool drmProtected,
             std::string publisher,
             int year,
             Money pricePerSeat,
             std::string accessUrl,
             LicenseModel license,
             Money platformFee)
    : ElectronicResource(std::move(id),
                         std::move(title),
                         std::move(publisher),
                         year,
                         pricePerSeat,
                         std::move(accessUrl),
                         license,
                         platformFee),
      authors_(std::move(authors)),
      isbn_(std::move(isbn)),
      format_(format),
      drmProtected_(drmProtected) {
}

void EBook::printDetails(std::ostream& os) const {
    ElectronicResource::printDetails(os);

    os << "  authors: ";

    for (std::size_t i = 0; i < authors_.size(); ++i) {
        if (i > 0) {
            if (i == authors_.size() - 1) {
                os << " and ";
            } else {
                os << ", ";
            }
        }
        os << authors_[i];
    }

    os << "\n"
       << "  isbn: " << isbn_ << "\n"
       << "  format: " << fileFormatName(format_) << "\n"
       << "  drm protected: " << (drmProtected_ ? "yes" : "no") << "\n";
}

/*
 * Design note:
 * An EBook is also conceptually a kind of Book, so authors and ISBN
 * information is duplicated between Book and EBook.
 *
 * This duplication could be reduced by extracting the common book-related
 * data and behaviour into a separate reusable class or component, such as
 * a BookMetadata class containing authors and ISBN. Both Book and EBook
 * could then reuse that common representation.
 */

}  // namespace bookmgmt