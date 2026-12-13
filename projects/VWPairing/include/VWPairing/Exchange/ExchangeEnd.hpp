#pragma once

namespace vw::pairing {

/// Why an exchange is over.
enum class ExchangeEnd {
    /// It is not.
    None,
    Paired,
    /// The person said no, closed the page, or typed wrong numbers three times.
    Declined,
    TooLate,
    /// The connection broke off.
    Lost,
    /// Something came that does not belong there. Somebody may have meddled.
    Meddled,
    /// It went well, but the system did not keep the pair.
    NotKept
};

/// One exchange may take this long, in seconds.
inline constexpr double kExchangeSeconds = 120.0;

}  // namespace vw::pairing
