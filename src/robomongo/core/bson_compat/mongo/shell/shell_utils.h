#pragma once
// shell_utils compatibility shim
namespace mongo {
namespace shell_utils {

class MongoProgramScope {
public:
    MongoProgramScope() {}
};

}  // namespace shell_utils
}  // namespace mongo