/// Where keys are on a keyboard, whatever is printed on them.
enum WorldKeys {
    static let walking: [UInt16: VWWalkKey] = [
        13: .forward, 1: .back, 0: .left, 2: .right,
        126: .forward, 125: .back, 123: .left, 124: .right,
    ]
    static let space: UInt16 = 49
    static let c: UInt16 = 8
    static let escape: UInt16 = 53
}
