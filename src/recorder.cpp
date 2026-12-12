#include "il/recorder.h"

#include <charconv>
#include <fstream>
#include <stdexcept>
#include <string>

namespace il {

Recorder::Recorder(Strategy& inner) : inner_(inner) {}

ThreadId Recorder::pick(const std::vector<ThreadId>& enabled) {
    const ThreadId choice = inner_.pick(enabled);
    choices_.push_back(choice);
    return choice;
}

bool Recorder::hasMoreSchedules() const { return inner_.hasMoreSchedules(); }

const std::vector<ThreadId>& Recorder::choices() const { return choices_; }

void saveSchedule(const std::filesystem::path& path, const std::vector<ThreadId>& schedule) {
    std::ofstream out(path);
    if (!out) throw std::runtime_error("cannot write schedule file: " + path.string());

    out << "# interleave schedule v1\n"
        << "# one line per decision point: the thread that was given the token\n";
    for (ThreadId id : schedule) out << id << '\n';

    if (!out) throw std::runtime_error("failed while writing schedule file: " + path.string());
}

std::vector<ThreadId> loadSchedule(const std::filesystem::path& path) {
    std::ifstream in(path);
    if (!in) throw std::runtime_error("cannot open schedule file: " + path.string());

    std::vector<ThreadId> schedule;
    std::string line;
    for (int lineNo = 1; std::getline(in, line); ++lineNo) {
        if (!line.empty() && line.back() == '\r') line.pop_back();  // CRLF from Windows editors
        if (line.empty() || line.front() == '#') continue;

        // from_chars, not stoul: it rejects "12abc" and " 12" instead of
        // quietly reading the leading digits, and it does not throw on its own.
        ThreadId id{};
        const char* first = line.data();
        const char* last = line.data() + line.size();
        const auto [end, err] = std::from_chars(first, last, id);
        if (err != std::errc{} || end != last) {
            throw std::runtime_error(path.string() + ":" + std::to_string(lineNo) +
                                     ": not a thread id: '" + line + "'");
        }
        schedule.push_back(id);
    }
    return schedule;
}

}  // namespace il
