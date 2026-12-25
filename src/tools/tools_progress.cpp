#include "tools/tools_progress.h"

#include <cmath>

#include "tools/tools_common.h"

#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif

std::string FormatToolElapsed(std::chrono::steady_clock::duration elapsed) {
    const double seconds = std::chrono::duration<double>(elapsed).count();
    char buffer[64] = {};
    if (seconds < 1.0) {
        std::snprintf(buffer, sizeof(buffer), "%dms", static_cast<int>(std::llround(seconds * 1000.0)));
    } else {
        std::snprintf(buffer, sizeof(buffer), "%.3fs", seconds);
    }
    return buffer;
}

bool IsToolOutputTerminal(FILE* output) {
    if (output == nullptr) {
        return false;
    }
#ifdef _WIN32
    return _isatty(_fileno(output)) != 0;
#else
    return isatty(fileno(output)) != 0;
#endif
}

ToolFileProgress::ToolFileProgress(
    FILE* output, std::string_view label, std::chrono::steady_clock::time_point started, bool enabled
) : output_(output), label_(label), started_(started), enabled_(enabled && IsToolOutputTerminal(output)) {}

ToolFileProgress::~ToolFileProgress() { Clear(); }

void ToolFileProgress::Update(size_t completedFiles, size_t totalFiles, bool scanning) {
    if (!enabled_) {
        return;
    }
    const auto now = std::chrono::steady_clock::now();
    if (
        previousLength_ != 0 &&
        (scanning || completedFiles != totalFiles) &&
        now - lastUpdate_ < std::chrono::milliseconds(50)
    ) {
        return;
    }
    const std::string progress = label_ +
        " completed " + FormatCount(static_cast<int>(completedFiles)) +
        "/" + FormatCount(static_cast<int>(totalFiles)) +
        (scanning ? "+ files (scanning) in " : " files in ") +
        FormatToolElapsed(now - started_);
    const std::string padding(previousLength_ > progress.size() ? previousLength_ - progress.size() : 0, ' ');
    std::fprintf(output_, "\r%s%s", progress.c_str(), padding.c_str());
    std::fflush(output_);
    previousLength_ = progress.size();
    lastUpdate_ = now;
}

void ToolFileProgress::Finish() { Clear(); }

void ToolFileProgress::Clear() {
    if (!enabled_ || previousLength_ == 0) {
        return;
    }
    std::fprintf(output_, "\r%s\r", std::string(previousLength_, ' ').c_str());
    std::fflush(output_);
    previousLength_ = 0;
}
