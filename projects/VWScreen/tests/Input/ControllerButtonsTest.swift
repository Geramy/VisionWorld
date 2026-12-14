import GameController

@main @MainActor
struct ControllerButtonsTest {
    static func main() async {
        // Snapshots accept input in a test without a connected controller.
        let startup = GCController.withExtendedGamepad()
        var menuPresses = 0
        var microphonePresses = 0
        var commands: [ControllerMenuButton.Command] = []
        let notifications = NotificationCenter()
        let menu = ControllerMenuButton(current: startup, notifications: notifications,
                                        command: { commands.append($0) }) { menuPresses += 1 }
        let microphone = MicrophoneKeys(current: startup) { microphonePresses += 1 }
        let presses = { (menuPresses, microphonePresses) }

        guard let first = startup.extendedGamepad else { fatalError("Missing extended gamepad") }
        await expectPress(first.buttonMenu, counts: (1, 0), read: presses)
        await expectPress(first.buttonX, counts: (1, 1), read: presses)
        await expectNavigation(first, read: { commands })

        let next = GCController.withExtendedGamepad()
        notifications.post(name: .GCControllerDidBecomeCurrent, object: next)
        NotificationCenter.default.post(name: .GCControllerDidBecomeCurrent, object: next)
        guard let second = next.extendedGamepad else { fatalError("Missing extended gamepad") }
        await expectPress(second.buttonMenu, counts: (2, 1), read: presses)
        await expectPress(second.buttonX, counts: (2, 2), read: presses)
        commands.removeAll()
        await expectNavigation(second, read: { commands })
        first.buttonA.setValue(1)
        first.dpad.setValueForXAxis(0, yAxis: -1)
        try? await Task.sleep(for: .milliseconds(20))
        precondition(commands.count == 8, "The old controller still navigates the menu")

        withExtendedLifetime((menu, microphone)) {}
    }

    private static func expectNavigation(
        _ pad: GCExtendedGamepad, read: () -> [ControllerMenuButton.Command]
    ) async {
        let pushes: [(GCControllerDirectionPad, Float, Float, ControllerMenuButton.Command)] = [
            (pad.dpad, 0, 1, .up), (pad.dpad, 0, -1, .toolbar), (pad.leftThumbstick, 0, -1, .down),
            (pad.rightThumbstick, 1, 0, .right), (pad.rightThumbstick, -1, 0, .left)
        ]
        var expected: [ControllerMenuButton.Command] = []
        for (direction, x, y, command) in pushes {
            precondition(direction.valueChangedHandler != nil, "Missing menu direction handler")
            direction.setValueForXAxis(x, yAxis: y)
            expected.append(command)
            await expectCommands(expected, read: read)
            // Small changes while holding a stick should not select another row.
            direction.setValueForXAxis(x * 0.8, yAxis: y * 0.8)
            direction.setValueForXAxis(0, yAxis: 0)
        }
        let buttons: [(GCControllerButtonInput, ControllerMenuButton.Command)] = [
            (pad.buttonA, .accept), (pad.buttonB, .back), (pad.buttonY, .target)
        ]
        for (button, command) in buttons {
            button.setValue(1)
            expected.append(command)
            await expectCommands(expected, read: read)
            button.setValue(0)
        }
        try? await Task.sleep(for: .milliseconds(20))
        precondition(read() == expected, "Releasing menu controls must do nothing")
    }

    private static func expectCommands(
        _ expected: [ControllerMenuButton.Command], read: () -> [ControllerMenuButton.Command]
    ) async {
        let deadline = ContinuousClock.now + .seconds(1)
        while read().count < expected.count, ContinuousClock.now < deadline {
            try? await Task.sleep(for: .milliseconds(1))
        }
        precondition(read() == expected, "Unexpected controller menu commands: \(read())")
    }

    private static func expectPress(
        _ button: GCControllerButtonInput, counts: (Int, Int), read: () -> (Int, Int)
    ) async {
        precondition(button.pressedChangedHandler != nil, "Missing controller button handler")
        let before = read()
        button.setValue(1)
        let deadline = ContinuousClock.now + .seconds(1)
        while read() == before && ContinuousClock.now < deadline {
            try? await Task.sleep(for: .milliseconds(1))
        }
        precondition(read() == counts, "Unexpected menu and microphone press counts")

        button.setValue(0)
        try? await Task.sleep(for: .milliseconds(20))
        precondition(read() == counts, "Releasing a button must do nothing")
    }
}
