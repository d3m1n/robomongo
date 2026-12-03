#pragma once
// SSL options compatibility for legacy mongo:: namespace
#include <string>
#include <atomic>

namespace mongo {

class SSLParams {
public:
    enum SSLMode {
        SSLMode_disabled = 0,
        SSLMode_allowSSL = 1,
        SSLMode_preferSSL = 2,
        SSLMode_requireSSL = 3
    };

    std::atomic<SSLMode> sslMode{SSLMode_allowSSL};
    std::string sslPEMKeyFile;
    std::string sslPEMKeyPassword;
    std::string sslCAFile;
    std::string sslCRLFile;
    bool sslAllowInvalidCertificates = false;
    bool sslAllowInvalidHostnames = false;
    bool sslFIPSMode = false;
};

extern SSLParams sslGlobalParams;

struct serverGlobalParamsType {
    int port = 27017;
    int maxConns = 0;
    bool quiet = false;
};

extern serverGlobalParamsType serverGlobalParams;

}  // namespace mongo
