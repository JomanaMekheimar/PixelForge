#pragma once

#include "../patterns/observer/IDocumentObserver.h"

#include <cstddef>
#include <string>
#include <vector>

using namespace std;

namespace pixelforge {

struct ActivityLogEntry {
    string timestamp;
    DocumentEventType type;
    string summary;
    double renderTimeMs = 0.0;
};

/// @brief Observer Pattern (#3): Records every document notification in an auditable UI event feed.
class ActivityLogObserver final : public IDocumentObserver {
public:
    void onDocumentChanged(const DocumentEvent& event) override;

    const vector<ActivityLogEntry>& entries() const { return entries_; }
    size_t notificationCount() const { return notificationCount_; }
    void clear();

private:
    static string currentTimestamp();

    vector<ActivityLogEntry> entries_;
    size_t notificationCount_ = 0;
    static constexpr size_t kMaxEntries = 200;
};

}  // namespace pixelforge
