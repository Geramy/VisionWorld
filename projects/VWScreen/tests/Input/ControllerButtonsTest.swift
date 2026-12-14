import GameController

@main @MainActor
struct ControllerButtonsTest {
    static func main() async {
        // Snapshots accept input in a test without a connected controller.
        let startup = GCController.withExtendedGamepad()
        var menuPresses = 0
        var microphonePresses = 0
        let menu = ControllerMenuButton(current: startup) { menuPresses += 1 }
        let microphone = MicrophoneKeys(current: startup) { microphonePresses += 1 }
        let presses = { (menuPresses, microphonePresses) }

        guard let first = startup.extendedGamepad else { fatalError("Missing extended gamepad") }
        await expectPress(first.buttonMenu, counts: (1, 0), read: presses)
        await expectPress(first.buttonX, counts: (1, 1), read: presses)

        let next = GCController.withExtendedGamepad()
        NotificationCenter.default.post(name: .GCControllerDidBecomeCurrent, object: next)
        guard let second = next.extendedGamepad else { fatalError("Missing extended gamepad") }
        await expectPress(second.buttonMenu, counts: (2, 1), read: presses)
        await expectPress(second.buttonX, counts: (2, 2), read: presses)

        withExtendedLifetime((menu, microphone)) {}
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
