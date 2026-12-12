import SwiftUI

struct EntranceView: View {
    @Environment(\.openImmersiveSpace) private var openImmersiveSpace
    @Environment(\.dismissImmersiveSpace) private var dismissImmersiveSpace

    @State private var isInside = false
    @State private var isChanging = false

    var body: some View {
        VStack(spacing: 24) {
            Text("Vision World")
                .font(.extraLargeTitle)
            Text("An early look at the land. Nobody else is here yet.")
                .foregroundStyle(.secondary)
            Button(isInside ? "Leave" : "Enter", action: toggle)
                .font(.title2)
                .disabled(isChanging)
        }
        .padding(48)
        .frame(width: 560)
        .onAppear {
            // Launch with "-EnterOnLaunch YES" to test the world without a tap.
            if UserDefaults.standard.bool(forKey: "EnterOnLaunch"), !isInside {
                toggle()
            }
        }
    }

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
