import GameController
import SwiftUI

struct EntranceView: View {
    let entrance: Entrance

    @Environment(\.openImmersiveSpace) private var openImmersiveSpace
    @Environment(\.dismissImmersiveSpace) private var dismissImmersiveSpace
    @Environment(\.openWindow) private var openWindow
    @Environment(\.dismissWindow) private var dismissWindow
    @Environment(\.dismiss) private var dismiss
    @Environment(\.scenePhase) private var scenePhase
    @State private var window = UUID()

    // Remembered between launches.
    @AppStorage("DarkenEdges") private var darkensEdges = true
    @AppStorage("WalkWithRightHand") private var walksWithRightHand = false

    private var isInside: Bool { entrance.stage == .inside }
    private var walkingHand: String { walksWithRightHand ? "right" : "left" }
    private var instructions: String {
        "Pinch with your \(walkingHand) hand and push it forward to walk where you look. Push further to run."
    }
    private var isSpare: Bool { entrance.windows.isSpare(window) }
    private var shouldEnter: Bool {
        entrance.entersByItself && scenePhase == .active && entrance.windows.current == window
    }

    var body: some View {
        VStack(spacing: 24) {
            Text("Vision World")
                .font(.extraLargeTitle)
            Group {
                if isInside {
                    TimelineView(.periodic(from: .now, by: 0.5)) { _ in
                        Text(entrance.engine.connectionText)
                    }
                    Text(instructions)
                } else {
                    Text(entrance.problem ?? "Step into a world that you share with everyone else. Press the Digital Crown to leave it.")
                }
            }
            .foregroundStyle(.secondary)
            .fixedSize(horizontal: false, vertical: true)
            Toggle("Walk with the right hand", isOn: $walksWithRightHand)
                .disabled(entrance.stage != .outside)
            Toggle("Darken the edges while moving", isOn: $darkensEdges)
            Button(isInside ? "Leave" : "Enter") {
                Task {
                    if isInside {
                        await entrance.leave(dismissImmersiveSpace)
                    } else {
                        await entrance.enter(openImmersiveSpace)
                    }
                }
            }
            .font(.title2)
            .disabled(entrance.stage == .opening || entrance.stage == .leaving)
        }
        .multilineTextAlignment(.center)
        .padding(48)
        .frame(width: 560)
        .handlesGameControllerEvents(matching: .gamepad)
        .onChange(of: scenePhase, initial: true) {
            VWClientEngine.log("The window is \(scenePhase)")
            entrance.windows.window(window, isShown: scenePhase != .background)
            if scenePhase == .active {
                entrance.windows.use(window)
            }
        }
        .onAppear {
            entrance.windows.use(open: openWindow, close: dismissWindow)
            entrance.startDrill(leave: dismissImmersiveSpace)
        }
        .onDisappear { entrance.windows.window(window, isShown: false) }
        .onChange(of: isSpare) {
            if isSpare {
                dismiss()
            }
        }
        // The system refuses to open the world while nobody looks, so wait for that
        // and try again until it works.
        .task(id: shouldEnter) {
            while shouldEnter, !Task.isCancelled {
                await entrance.enter(openImmersiveSpace)
                try? await Task.sleep(for: .seconds(2))
            }
        }
    }
}
