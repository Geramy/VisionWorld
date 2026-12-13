import SwiftUI

/// Whether rude words of others are covered. Only an adult may switch that off.
struct RudeWordsSection: View {
    @Environment(Entrance.self) private var entrance
    @AppStorage("ShowRudeWords") private var showsThem = false
    @State private var isAsking = false

    var body: some View {
        Section {
            Toggle("Cover rude words", isOn: covers)
        } footer: {
            Text("Dots stand for insults and other rude words that people write, in English. In a conversation you can show them one by one.")
        }
        .confirmationDialog("Are you 18 or older?", isPresented: $isAsking, titleVisibility: .visible) {
            Button("I am 18 or older") { entrance.engine.chat.coversRudeWords = false }
            Button("No", role: .cancel) {}
        } message: {
            Text("Only adults may see rude words.")
        }
    }

    private var covers: Binding<Bool> {
        Binding(get: { !showsThem }) { isOn in
            if isOn {
                entrance.engine.chat.coversRudeWords = true
            } else {
                isAsking = true
            }
        }
    }
}
