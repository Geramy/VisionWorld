import UIKit

/// Where keys are on a keyboard, whatever is printed on them.
enum WorldKeys {
    static let walking: [UIKeyboardHIDUsage: VWWalkKey] = [
        .keyboardW: .forward, .keyboardS: .back, .keyboardA: .left, .keyboardD: .right,
        .keyboardUpArrow: .forward, .keyboardDownArrow: .back,
        .keyboardLeftArrow: .left, .keyboardRightArrow: .right,
        .keyboardLeftShift: .run, .keyboardRightShift: .run,
    ]
}
