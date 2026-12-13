#include <VWPublicWorld/Person/TestPerson.hpp>

#include <VWPublicWorld/Person/Sha256.hpp>

#include <stdlib.h>

#include <algorithm>

namespace vw::publicworld {

TestPerson TestPerson::random() {
    Secret secret;
    arc4random_buf(secret.data(), secret.size());
    return TestPerson{secret};
}

PersonProof TestPerson::proof() const {
    PersonProof proof;
    proof.person.bytes = Sha256::of(secret_);
    std::ranges::copy(secret_, proof.signature.begin());
    return proof;
}

bool TestPerson::is_good(const PersonProof& proof) {
    Secret secret;
    std::copy_n(proof.signature.begin(), secret.size(), secret.begin());
    return TestPerson{secret}.proof() == proof;
}

}  // namespace vw::publicworld
