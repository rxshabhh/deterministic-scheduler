#pragma once

#include <string>

namespace il {

// What went wrong in one run.
struct Bug {
    enum class Kind { AssertionFailure, Deadlock };
    Kind        kind;
    std::string message;
};

}  // namespace il
