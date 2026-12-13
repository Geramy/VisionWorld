#include <VWNexusNet/Keeper/KeeperLicence.hpp>

#include <fstream>
#include <iterator>
#include <stdexcept>

namespace vw::nexus {

std::string KeeperLicence::read(OwnerCertificate::TimePoint now) const {
    std::ifstream file{file_, std::ios::binary};
    std::string der{std::istreambuf_iterator<char>{file}, {}};
    if (OwnerCertificate::holder_of(der, founder_, OwnerCertificate::Purpose::Keeper, now) !=
        own_) {
        throw std::runtime_error("the first keeper has not signed for this one, or not for long "
                                 "enough: " +
                                 file_.string());
    }
    return der;
}

}  // namespace vw::nexus
