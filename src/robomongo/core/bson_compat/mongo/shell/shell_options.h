#pragma once
// shell_options compatibility shim
namespace mongo {

struct ShellGlobalParams {
    bool enableIPv6 = false;
    bool hasBinary = false;
};

extern ShellGlobalParams shellGlobalParams;

}  // namespace mongo