import SwiftUI
import UIKit

/// Where the world is drawn on a phone or a tablet.
struct WorldSurface: UIViewRepresentable {
    let entrance: Entrance

    func makeUIView(context: Context) -> WorldView { WorldView(entrance: entrance) }
    func updateUIView(_ view: WorldView, context: Context) {
        if !entrance.menu.isOpen {
            // A text field in the menu may have had the keyboard.
            view.becomeFirstResponder()
        }
    }
    static func dismantleUIView(_ view: WorldView, coordinator: ()) { view.close() }
}

final class WorldView: UIView {
    let entrance: Entrance
    private var engine: VWScreenEngine { entrance.engine }
    private var fingers: [UITouch: Int64] = [:]
    private var lastFinger: Int64 = 0

    override class var layerClass: AnyClass { CAMetalLayer.self }
    private var metal: CAMetalLayer { layer as! CAMetalLayer }

    init(entrance: Entrance) {
        self.entrance = entrance
        super.init(frame: .zero)
        isMultipleTouchEnabled = true
        for name in [UIApplication.willResignActiveNotification, UIApplication.didBecomeActiveNotification] {
            NotificationCenter.default.addObserver(self, selector: #selector(changeActivity), name: name, object: nil)
        }
        NotificationCenter.default.addObserver(
            self, selector: #selector(settingsChanged), name: UserDefaults.didChangeNotification, object: nil)
        let scroll = UIPanGestureRecognizer(target: self, action: #selector(scrolled))
        scroll.allowedScrollTypesMask = .all
        scroll.allowedTouchTypes = []
        addGestureRecognizer(scroll)
    }

    required init?(coder: NSCoder) { nil }

    func close() { engine.leave() }

    // MARK: Window

    override func didMoveToWindow() {
        super.didMoveToWindow()
        guard window != nil else { return }
        fit()
        engine.enter(in: metal)
        becomeFirstResponder()
        #if VW_DEVELOPMENT
        ScriptedInput.begin(with: self)
        #endif
    }

    override func layoutSubviews() {
        super.layoutSubviews()
        fit()
    }

    override func safeAreaInsetsDidChange() {
        super.safeAreaInsetsDidChange()
        fit()
    }

    /// How sharp the picture is may have changed. Any thread may change a setting.
    @objc nonisolated private func settingsChanged() {
        Task { @MainActor in fit() }
    }

    private func fit() {
        guard let window, bounds.width > 0, bounds.height > 0 else { return }
        let scale = window.traitCollection.displayScale
        metal.contentsScale = scale
        let pixels = scale * VWGraphics.screenScale
        metal.drawableSize = CGSize(width: (bounds.width * pixels).rounded(), height: (bounds.height * pixels).rounded())
        let safe = safeAreaInsets
        engine.show(size: bounds.size, left: safe.left, right: safe.right, top: safe.top, bottom: safe.bottom)
    }

    /// The system stops apps that draw while nobody sees them.
    @objc private func changeActivity(_ news: Notification) {
        let isLeaving = news.name == UIApplication.willResignActiveNotification
        engine.isPaused = isLeaving
        if isLeaving {
            engine.releaseKeys()
        }
    }

    // MARK: Fingers, and the pointer of a trackpad or a mouse

    override func touchesBegan(_ touches: Set<UITouch>, with event: UIEvent?) {
        for touch in touches {
            lastFinger += 1
            fingers[touch] = lastFinger
            let isRightClick = event?.buttonMask.contains(.secondary) ?? false
            engine.finger(lastFinger, downAt: touch.location(in: self), asksForOptions: isRightClick)
        }
    }

    override func touchesMoved(_ touches: Set<UITouch>, with event: UIEvent?) {
        for touch in touches {
            guard let finger = fingers[touch] else { continue }
            engine.finger(finger, movedTo: touch.location(in: self))
        }
    }

    override func touchesEnded(_ touches: Set<UITouch>, with event: UIEvent?) { lift(touches) }
    override func touchesCancelled(_ touches: Set<UITouch>, with event: UIEvent?) { lift(touches) }

    private func lift(_ touches: Set<UITouch>) {
        for touch in touches {
            if let finger = fingers.removeValue(forKey: touch) {
                engine.fingerUp(finger)
            }
        }
    }

    @objc private func scrolled(_ pan: UIPanGestureRecognizer) {
        let moved = pan.translation(in: self)
        pan.setTranslation(.zero, in: self)
        engine.turn(right: moved.x, down: moved.y)
    }

    // MARK: Keyboard

    override var canBecomeFirstResponder: Bool { true }

    override func pressesBegan(_ presses: Set<UIPress>, with event: UIPressesEvent?) {
        if !change(presses, isDown: true) {
            super.pressesBegan(presses, with: event)
        }
    }
    override func pressesEnded(_ presses: Set<UIPress>, with event: UIPressesEvent?) {
        if !change(presses, isDown: false) {
            super.pressesEnded(presses, with: event)
        }
    }
    override func pressesCancelled(_ presses: Set<UIPress>, with event: UIPressesEvent?) {
        engine.releaseKeys()
        super.pressesCancelled(presses, with: event)
    }

    /// False when none of the keys is for the world.
    private func change(_ presses: Set<UIPress>, isDown: Bool) -> Bool {
        var isOurs = false
        for code in presses.compactMap({ $0.key?.keyCode }) {
            if let key = WorldKeys.walking[code] {
                engine.key(key, isDown: isDown)
                isOurs = true
            } else if code == .keyboardSpacebar || code == .keyboardEscape {
                isOurs = true
                if isDown {
                    code == .keyboardSpacebar ? engine.jump() : entrance.toggleMenu()
                }
            }
        }
        return isOurs
    }
}
