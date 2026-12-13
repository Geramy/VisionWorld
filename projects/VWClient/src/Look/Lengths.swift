import Foundation

/// Writes lengths in the units of the device's region, the same ones everywhere.
enum Lengths {
    /// Roughly, as on road signs.
    static func distance(metres: Double) -> String {
        Measurement(value: metres, unit: UnitLength.meters)
            .formatted(.measurement(width: .abbreviated, usage: .road))
    }

    /// Such as "32 x 32 m" or "105 x 105 ft".
    static func square(metresWide: Double) -> String {
        let side = Measurement(value: metresWide, unit: UnitLength.meters).converted(to: unit)
        let whole = FloatingPointFormatStyle<Double>.number.precision(.fractionLength(0))
        let last = side.formatted(
            .measurement(width: .abbreviated, usage: .asProvided, numberFormatStyle: whole))
        return "\(side.value.formatted(whole)) x \(last)"
    }

    /// Those that road signs there have for short ways.
    private static var unit: UnitLength {
        switch Locale.current.measurementSystem {
        case .us: .feet
        case .uk: .yards
        default: .meters
        }
    }
}
