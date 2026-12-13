import SwiftUI

/// Lets the player say something and hear it the way others would. The microphone is off until
/// they ask for it, and off again as soon as they have finished.
struct VoiceStep: View {
    let finish: (WelcomeEnd) -> Void

    @Environment(Entrance.self) private var entrance
    @State private var state = VWEchoState.off
    @State private var level: CGFloat = 0

    private var echo: VWOwnEcho { entrance.engine.ownEcho }

    var body: some View {
        VStack(spacing: 24) {
            ScrollView {
                VStack(spacing: 16) {
                    Text("Your voice")
                        .font(.largeTitle.bold())
                        .accessibilityAddTraits(.isHeader)
                    Text("In the world, people near you can hear you. Say a sentence and listen how you sound to them.")
                        .foregroundStyle(Welcome.sideWords)
                    sign
                    Text(words).font(.title3).frame(minHeight: 52)
                    Text("What you say here stays on this \(DeviceWords.name), is played to you once and is then forgotten.")
                        .font(.callout)
                        .foregroundStyle(Welcome.sideWords)
                        .fixedSize(horizontal: false, vertical: true)
                    button.buttonStyle(.bordered)
                    Label("Your microphone is off whenever you come in. You switch it on yourself with the button that shows a microphone.",
                          systemImage: "mic.slash")
                        .font(.callout)
                        .foregroundStyle(Welcome.sideWords)
                }
                .multilineTextAlignment(.center)
                .frame(maxWidth: 520)
                .frame(maxWidth: .infinity)
                .padding(4)
            }
            .scrollBounceBehavior(.basedOnSize)
            .showsWhenThereIsMore(darkens: false)
            WelcomeButtons(finish: finish)
        }
        .padding(24)
        .hasWayOut { finish(.leave) }
        .task {
            while !Task.isCancelled {
                state = echo.state
                level = CGFloat(echo.level)
                try? await Task.sleep(for: .milliseconds(50))
            }
        }
        .task { await WelcomeDrill.run { finish(.next) } }
        .onDisappear { echo.stop() }
    }

    private var sign: some View {
        ZStack {
            Circle()
                .fill(.tint.opacity(0.25))
                .frame(width: 90 + 40 * level, height: 90 + 40 * level)
            Image(systemName: symbol)
                .font(.system(size: 38))
                .contentTransition(.symbolEffect(.replace))
        }
        .frame(width: 130, height: 130)
        .animation(.linear(duration: 0.08), value: level)
        .accessibilityHidden(true)
    }

    private var symbol: String {
        switch state {
        case .listening: "mic.fill"
        case .playing: "ear"
        case .heard: "checkmark"
        default: "mic.slash"
        }
    }

    private var words: LocalizedStringKey {
        switch state {
        case .asking: "One moment"
        case .listening: "Speak now. The microphone goes off when you stop."
        case .playing: "This is how others hear you."
        case .heard: "That was you. The microphone is off again."
        case .nothingHeard: "Nothing could be heard. Come closer or speak up, and try again."
        case .refused: "The microphone is not allowed. You can change that in the settings of your \(DeviceWords.name), or go on without it."
        case .failed: "The sound does not start right now. You can go on without it."
        default: "The microphone is off."
        }
    }

    @ViewBuilder private var button: some View {
        if state == .listening || state == .playing || state == .asking {
            Button("Stop", systemImage: "stop.fill") { echo.stop() }
        } else {
            Button(state == .heard ? "Try again" : "Hear yourself", systemImage: "mic") { echo.start() }
        }
    }
}
