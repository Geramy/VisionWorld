import GameController
import SwiftUI

struct EntranceView: View {
    let engine: VWClientEngine

    @Environment(\.openImmersiveSpace) private var openImmersiveSpace
    @Environment(\.dismissImmersiveSpace) private var dismissImmersiveSpace

    // Remembered between launches. "-ServerAddress 192.168.1.20" sets it for one.
    @AppStorage(VisionWorldApp.serverAddressKey) private var serverAddress = ""
    @AppStorage("DarkenEdges") private var darkensEdges = true
    @AppStorage("WalkWithRightHand") private var walksWithRightHand = false
    @State private var isInside = false
    @State private var isChanging = false

    var body: some View {
        VStack(spacing: 24) {
            Text("Vision World")
                .font(.extraLargeTitle)
            if isInside {
                TimelineView(.periodic(from: .now, by: 0.5)) { _ in
                    Text(engine.connectionText)
                }
                .foregroundStyle(.secondary)
                Text("Pinch with your \(walkingHand) hand and move it to walk. Move it further to run. Pinch and drag sideways with your other hand to turn.")
                    .foregroundStyle(.secondary)
                    .fixedSize(horizontal: false, vertical: true)
            } else {
                Text("Type the address of a server to meet others, or leave it empty to explore on your own.")
                    .foregroundStyle(.secondary)
            }
            TextField("Server address, such as 192.168.1.20", text: $serverAddress)
                .textFieldStyle(.roundedBorder)
                .textInputAutocapitalization(.never)
                .autocorrectionDisabled()
                .keyboardType(.URL)
                .disabled(isInside || isChanging)
            Toggle("Walk with the right hand", isOn: $walksWithRightHand)
                .disabled(isInside || isChanging)
            Toggle("Darken the edges while moving", isOn: $darkensEdges)
            Button(isInside ? "Leave" : "Enter", action: toggle)
                .font(.title2)
                .disabled(isChanging)
        }
        .multilineTextAlignment(.center)
        .padding(48)
        .frame(width: 560)
        .handlesGameControllerEvents(matching: .gamepad)
        .onAppear {
            // Launch with "-EnterOnLaunch YES" to test the world without a tap.
            if UserDefaults.standard.bool(forKey: "EnterOnLaunch"), !isInside {
                toggle()
            }
        }
    }

    private var walkingHand: String { walksWithRightHand ? "right" : "left" }

    private func toggle() {
        isChanging = true
        Task {
            if isInside {
                await dismissImmersiveSpace()
                isInside = false
            } else {
                isInside = await openImmersiveSpace(id: VisionWorldApp.worldSpace) == .opened
            }
            isChanging = false
        }
    }
}
