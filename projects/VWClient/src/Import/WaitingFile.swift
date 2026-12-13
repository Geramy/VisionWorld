import SwiftUI

/// Outside the world: says that a file waits there, which the player opened from the Files app.
struct WaitingFile: View {
    let importing: VWImport
    @State private var view: VWImportView?

    var body: some View {
        VStack {
            if let view, view.stage != .nothing {
                HStack(spacing: 12) {
                    Label {
                        words(view)
                    } icon: {
                        Image(systemName: view.stage == .failed ? "exclamationmark.triangle" : "cube")
                    }
                    Button("Take it away", systemImage: "xmark.circle.fill") { importing.takeAway() }
                        .labelStyle(.iconOnly)
                        .buttonStyle(.borderless)
                }
            }
        }
        .task {
            while !Task.isCancelled {
                view = importing.view
                try? await Task.sleep(for: .milliseconds(250))
            }
        }
    }

    private func words(_ view: VWImportView) -> Text {
        switch view.stage {
        case .failed: Text("\(Text(verbatim: view.name)): \(Text(LocalizedStringKey(view.problem ?? "")))")
        case .shown: Text("\(Text(verbatim: view.name)) waits for you in the world")
        default: Text("Opening \(Text(verbatim: view.name))")
        }
    }
}
