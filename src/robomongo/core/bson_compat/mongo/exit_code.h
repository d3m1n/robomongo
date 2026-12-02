#pragma once
// exit_code compatibility shim
namespace mongo {

enum ExitCode {
    EXIT_CLEAN = 0,
    EXIT_BADOPTIONS = 1,
    EXIT_ABRUPT = 2,
    EXIT_KILL = 4,
    EXIT_NEED_SHUTDOWN = 12,
    EXIT_NEED_UPGRADE = 14
};

}  // namespace mongo