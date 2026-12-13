import SwiftUI

/// Knows whether the player is using the window with a page at this moment. Such a page must not
/// close to come in front of them.
@MainActor
final class PageUse {
    private let touches = TouchCount()
    private weak var window: UIWindow?

    /// Whether a hand is on it, it asks something, somebody writes, or it holds words that they
    /// have not sent yet. Those may also come from a phone, which no field has the cursor for.
    var isInUse: Bool {
        guard let window else { return false }
        return touches.isPressed || window.rootViewController?.presentedViewController != nil
            || Self.hasWords(in: window)
    }

    fileprivate func watch(_ window: UIWindow) {
        self.window = window
        window.addGestureRecognizer(touches)
    }

    private static func hasWords(in view: UIView) -> Bool {
        let words = (view as? UITextField)?.text ?? (view as? UITextView)?.text ?? ""
        return !words.isEmpty || view.isFirstResponder && view is UITextInput
            || view.subviews.contains(where: hasWords)
    }
}

/// Goes behind the page, to tell which window it is in.
struct PageUseView: UIViewRepresentable {
    let use: PageUse

    func makeUIView(context: Context) -> Finder { Finder(use: use) }
    func updateUIView(_ finder: Finder, context: Context) {}

    final class Finder: UIView {
        private let use: PageUse

        init(use: PageUse) {
            self.use = use
            super.init(frame: .zero)
            isUserInteractionEnabled = false
        }

        @available(*, unavailable)
        required init?(coder: NSCoder) { nil }

        override func didMoveToWindow() {
            super.didMoveToWindow()
            window.map(use.watch)
        }
    }
}

/// Counts the fingers on a view and leaves them to everybody else.
private final class TouchCount: UIGestureRecognizer {
    private var count = 0
    var isPressed: Bool { count > 0 }

    init() {
        super.init(target: nil, action: nil)
        cancelsTouchesInView = false
        delaysTouchesEnded = false
    }

    override func touchesBegan(_ touches: Set<UITouch>, with event: UIEvent) { count += touches.count }
    override func touchesEnded(_ touches: Set<UITouch>, with event: UIEvent) { lose(touches) }
    override func touchesCancelled(_ touches: Set<UITouch>, with event: UIEvent) { lose(touches) }
    override func reset() { count = 0 }
    override func canPrevent(_ other: UIGestureRecognizer) -> Bool { false }
    override func canBePrevented(by other: UIGestureRecognizer) -> Bool { false }

    private func lose(_ touches: Set<UITouch>) {
        count -= touches.count
        if count <= 0 {
            state = .failed
        }
    }
}
