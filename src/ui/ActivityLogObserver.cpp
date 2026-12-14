#include "ActivityLogObserver.h"

#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>

using namespace std;

namespace pixelforge {

string ActivityLogObserver::currentTimestamp() {
    const auto now = chrono::system_clock::now();
    const time_t tt = chrono::system_clock::to_time_t(now);
    tm localTm{};
    localtime_s(&localTm, &tt);
    ostringstream oss;
    oss << setfill('0')
        << setw(2) << localTm.tm_hour << ':'
        << setw(2) << localTm.tm_min << ':'
        << setw(2) << localTm.tm_sec;
    return oss.str();
}

void ActivityLogObserver::onDocumentChanged(const DocumentEvent& event) {
    if (entries_.size() >= kMaxEntries) {
        entries_.erase(entries_.begin());
    }
    entries_.push_back(ActivityLogEntry{
        currentTimestamp(),
        event.type,
        event.summary,
        event.renderTimeMs
    });
    ++notificationCount_;
}

void ActivityLogObserver::clear() {
    entries_.clear();
}

}  // namespace pixelforge
