import AppKit
import SwiftUI

/// Where the world is drawn in a window of a Mac.
struct WorldSurface: NSViewRepresentable {
    let entrance: Entrance

    func makeNSView(context: Context) -> WorldView { WorldView(entrance: entrance) }
    func updateNSView(_ view: WorldView, context: Context) {
        if entrance.menu.isOpen {
            view.freeMouse()
        }
    }
    static func dismantleNSView(_ view: WorldView, coordinator: ()) { view.close() }
}

final class WorldView: NSView {
    private let entrance: Entrance
    private let metal = CAMetalLayer()
    private let mouse: CapturedMouse
    private var engine: VWScreenEngine { entrance.engine }

    init(entrance: Entrance) {
        self.entrance = entrance
        mouse = CapturedMouse(engine: entrance.engine)
        super.init(frame: .zero)
        wantsLayer = true
        layer = metal
        addTrackingArea(NSTrackingArea(
            rect: .zero, options: [.activeInKeyWindow, .inVisibleRect, .mouseMoved], owner: self))
        NotificationCenter.default.addObserver(
            self, selector: #selector(settingsChanged), name: UserDefaults.didChangeNotification, object: nil)
    }

    required init?(coder: NSCoder) { nil }

    func close() {
        freeMouse()
        engine.leave()
    }

    func freeMouse() { mouse.free() }

    // MARK: Window

    override var isFlipped: Bool { true }
    override var acceptsFirstResponder: Bool { true }
    override func acceptsFirstMouse(for event: NSEvent?) -> Bool { true }

    override func viewDidMoveToWindow() {
        super.viewDidMoveToWindow()
        guard let window else { return }
        window.makeFirstResponder(self)
        fit()
        engine.enter(in: metal)
        #if VW_DEVELOPMENT
        ScriptedInput.begin(with: self)
        #endif
    }

    override func layout() {
        super.layout()
        fit()
    }

    override func viewDidChangeBackingProperties() {
        super.viewDidChangeBackingProperties()
        fit()
    }

    /// How sharp the picture is may have changed. Any thread may change a setting.
    @objc nonisolated private func settingsChanged() {
        Task { @MainActor in fit() }
    }

    private func fit() {
        guard let window, bounds.width > 0, bounds.height > 0 else { return }
        metal.contentsScale = window.backingScaleFactor
        let pixels = convertToBacking(bounds).size
        let finer = VWGraphics.screenScale
        metal.drawableSize = CGSize(width: (pixels.width * finer).rounded(), height: (pixels.height * finer).rounded())
        let safe = safeAreaInsets
        engine.show(size: bounds.size, left: safe.left, right: safe.right, top: safe.top, bottom: safe.bottom)
    }

    override func resignFirstResponder() -> Bool {
        engine.releaseKeys()
        freeMouse()
        return super.resignFirstResponder()
    }

    // MARK: Mouse

    private enum Button { static let left: Int64 = 1, right: Int64 = 2 }

    private func spot(of event: NSEvent) -> CGPoint {
        mouse.isCaptured ? CGPoint(x: bounds.midX, y: bounds.midY) : convert(event.locationInWindow, from: nil)
    }

    override func mouseDown(with event: NSEvent) {
        window?.makeFirstResponder(self)
        let asksForOptions = event.modifierFlags.contains(.control)
        engine.finger(Button.left, downAt: spot(of: event), asksForOptions: asksForOptions)
    }
    override func mouseDragged(with event: NSEvent) { moved(Button.left, event) }
    override func mouseUp(with event: NSEvent) { engine.fingerUp(Button.left) }

    override func rightMouseDown(with event: NSEvent) {
        engine.finger(Button.right, downAt: spot(of: event), asksForOptions: true)
    }
    override func rightMouseDragged(with event: NSEvent) { moved(Button.right, event) }
    override func rightMouseUp(with event: NSEvent) { engine.fingerUp(Button.right) }

    override func mouseMoved(with event: NSEvent) { mouse.moved(event) }

    private func moved(_ button: Int64, _ event: NSEvent) {
        if mouse.isCaptured {
            mouse.moved(event)
        } else {
            engine.finger(button, movedTo: spot(of: event))
        }
    }

    /// Two fingers on a trackpad.
    override func scrollWheel(with event: NSEvent) {
        engine.turn(right: event.scrollingDeltaX, down: event.scrollingDeltaY)
    }

    // MARK: Keyboard

    override func keyDown(with event: NSEvent) {
        // The system does not say when a key goes up that went down with Command.
        guard !event.modifierFlags.contains(.command) else { return }
        if let key = WorldKeys.walking[event.keyCode] {
            engine.key(key, isDown: true)
        } else if !event.isARepeat {
            press(event.keyCode)
        }
    }

    override func keyUp(with event: NSEvent) {
        if let key = WorldKeys.walking[event.keyCode] {
            engine.key(key, isDown: false)
        }
    }

    override func flagsChanged(with event: NSEvent) {
        engine.key(.run, isDown: event.modifierFlags.contains(.shift))
    }

    private func press(_ code: UInt16) {
        switch code {
        case WorldKeys.space: engine.jump()
        case WorldKeys.c: mouse.isCaptured ? freeMouse() : mouse.capture()
        case WorldKeys.escape: mouse.isCaptured ? freeMouse() : entrance.toggleMenu()
        default: break
        }
    }
}
