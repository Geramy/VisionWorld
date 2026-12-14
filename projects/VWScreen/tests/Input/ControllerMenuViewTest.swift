import AppKit
import CoreGraphics
import GameController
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
    @State private var path: [String] = []
    @State private var speed = "normal"
    @State private var controllerIsActive = false
    @State private var visit = 0

    var body: some View {
        NavigationStack(path: $path) {
            List {
                ForEach(rows, id: \.self) { id in
                    NavigationLink(id, value: id)
                        .controllerMenuAction(id) { path.append(id) }
                }
            }
            .controllerMenuNavigation(rows: rows, isActive: controllerIsActive && path.isEmpty, input: input)
            .navigationDestination(for: String.self) { _ in
                Form {
                    Picker("Speed", selection: $speed) {
                        Text("Slow").tag("slow")
                        Text("Normal").tag("normal")
                        Text("Fast").tag("fast")
                    }
                    .controllerMenuPicker("speed", selection: $speed, choices: ["slow", "normal", "fast"])
                }
                .controllerMenuNavigation(rows: ["speed"], isActive: controllerIsActive, input: input)
            }
        }
        .id(visit)
        .frame(width: 240, height: 180)
        .task { await replay() }
    }

    private func replay() async {
        let snapshot = GCController.withExtendedGamepad()
        guard let pad = snapshot.extendedGamepad else { fatalError("Missing gamepad") }
        let listener = ControllerMenuButton(current: snapshot, notifications: NotificationCenter(),
                                            command: receive) { controllerIsActive = true }
        try? await Task.sleep(for: .milliseconds(300))

        // A menu opened by touch has no controller selection yet.
        await checkDownAndAccept(pad)
        path = []
        input = nil
        controllerIsActive = false
        visit += 1
        try? await Task.sleep(for: .milliseconds(300))

        pad.buttonMenu.setValue(1)
        await waitForView()
        pad.buttonMenu.setValue(0)
        precondition(controllerIsActive && path.isEmpty, "Menu should only open the root list")
        await checkDownAndAccept(pad)
        path = []
        input = nil
        visit += 1
        try? await Task.sleep(for: .milliseconds(300))

        for _ in 0..<25 { await send(.down) }
        await send(.accept)
        precondition(path == [rows[25]], "The controller did not activate the row beyond the initial viewport")
        precondition(speed == "normal", "Opening a page must not also activate its first control")

        await send(.right)
        precondition(speed == "fast", "Right must change the selected picker")
        await send(.right)
        precondition(speed == "fast", "Direction presses must stay within the picker")
        await send(.accept)
        precondition(speed == "slow", "A must choose the next picker value")
        checkBack()
        withExtendedLifetime(listener) {}
        print("Down selected after both menu opening routes, A activated, and nested navigation passed")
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

    private func checkDownAndAccept(_ pad: GCExtendedGamepad) async {
        pad.dpad.setValueForXAxis(0, yAxis: -1)
        await waitForView()
        pad.dpad.setValueForXAxis(0, yAxis: 0)
        precondition(path.isEmpty, "D-pad Down must move selection without opening a row")
        pad.buttonA.setValue(1)
        await waitForView()
        pad.buttonA.setValue(0)
        precondition(path == [rows[1]], "A must open the row selected with Down")
    }

    private func receive(_ command: ControllerMenuButton.Command) {
        controllerIsActive = true
        number += 1
        input = ControllerMenuInput(number: number, command: command == .toolbar ? .down : command)
    }

    private func send(_ command: ControllerMenuButton.Command) async {
        receive(command)
        await waitForView()
    }

    private func waitForView() async { try? await Task.sleep(for: .milliseconds(60)) }
}
