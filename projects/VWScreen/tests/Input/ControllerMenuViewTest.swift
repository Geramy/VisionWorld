import AppKit
import CoreGraphics
import SwiftUI

@main @MainActor
struct ControllerMenuViewTest {
    static func main() {
        guard CGSessionCopyCurrentDictionary() != nil, CGMainDisplayID() != 0 else {
            print("No macOS window session for the controller menu test")
            exit(77)
        }
        let app = NSApplication.shared
        app.setActivationPolicy(.accessory)
        let window = NSWindow(contentRect: NSRect(x: 0, y: 0, width: 240, height: 180),
                              styleMask: [.titled], backing: .buffered, defer: false)
        window.isExcludedFromWindowsMenu = true
        window.contentView = NSHostingView(rootView: ControllerMenuTestView())
        window.setFrameOrigin(NSPoint(x: -10000, y: -10000))
        window.orderBack(nil)
        withExtendedLifetime(window) { app.run() }
    }
}

@MainActor
private struct ControllerMenuTestView: View {
    private let rows = (0..<40).map { "row-\($0)" }
    @State private var input: ControllerMenuInput?
    @State private var number = 0
    @State private var activated: String?
    @State private var speed = "normal"

    var body: some View {
        Group {
            if activated == nil {
                List {
                    ForEach(rows, id: \.self) { id in
                        Button(id) { activated = id }
                            .controllerMenuAction(id) { activated = id }
                    }
                }
                .controllerMenuNavigation(rows: rows, isActive: true, input: input)
            } else {
                Form {
                    Picker("Speed", selection: $speed) {
                        Text("Slow").tag("slow")
                        Text("Normal").tag("normal")
                        Text("Fast").tag("fast")
                    }
                    .controllerMenuPicker("speed", selection: $speed, choices: ["slow", "normal", "fast"])
                }
                .controllerMenuNavigation(rows: ["speed"], isActive: true, input: input)
            }
        }
        .frame(width: 240, height: 180)
        .task { await replay() }
    }

    private func replay() async {
        try? await Task.sleep(for: .milliseconds(300))
        for _ in 0..<25 { await send(.down) }
        await send(.accept)
        precondition(activated == rows[25], "The controller did not activate the row beyond the initial viewport")
        precondition(speed == "normal", "Opening a page must not also activate its first control")

        await send(.right)
        precondition(speed == "fast", "Right must change the selected picker")
        await send(.right)
        precondition(speed == "fast", "Direction presses must stay within the picker")
        await send(.accept)
        precondition(speed == "slow", "A must choose the next picker value")
        checkBack()
        print("Activated row 25 of 40, changed a nested picker, and backed out of local details")
        exit(0)
    }

    private func checkBack() {
        var pages = ["inventory"]
        var detail: Int? = 42
        var isOpen = true
        func back() {
            controllerMenuBack(hasDetail: detail != nil, hasPage: !pages.isEmpty,
                               closeDetail: { detail = nil },
                               popPage: { pages.removeLast() }, closeMenu: { isOpen = false })
        }
        back()
        precondition(detail == nil && pages == ["inventory"] && isOpen, "B must close item options first")
        back()
        precondition(pages.isEmpty && isOpen, "B must return to the menu from the inventory")
        back()
        precondition(!isOpen, "B must close the root menu")
    }

    private func send(_ command: ControllerMenuButton.Command) async {
        number += 1
        input = ControllerMenuInput(number: number, command: command)
        try? await Task.sleep(for: .milliseconds(60))
    }
}
