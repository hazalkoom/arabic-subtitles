// status.hpp - the one error-reporting type used across module boundaries.
// Rule: no exceptions cross a module boundary. Functions that can fail return Status.
#pragma once
#include <string>

namespace subs {

enum class ErrorCode { Ok = 0, BadInput, BufferTooSmall, NotFound, OutOfMemory, Cancelled, Internal };

struct Status {
    ErrorCode code = ErrorCode::Ok;
    std::string message;

    bool ok() const { return code == ErrorCode::Ok; }
    static Status error(ErrorCode c, std::string msg) { return Status{c, std::move(msg)}; }
};

}  // namespace subs
