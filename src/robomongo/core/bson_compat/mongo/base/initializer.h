#pragma once
// initializer compatibility shim
#include <string>

namespace mongo {

inline int runGlobalInitializersOrDie(int argc, char* argv[], char** envp) { return 0; }

}  // namespace mongo