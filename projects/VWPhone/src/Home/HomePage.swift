import SwiftUI

/// The first thing on the screen. It chooses nothing that the app can find out itself.
struct HomePage: View {
    let entrance: Entrance
    let model: ModeModel
    let showGlasses: () -> Void

    var body: some View {
        ZStack {
            Backdrop()
            ScrollView {
                VStack(spacing: 24) {
                    Text("Nexus Vision World").font(.largeTitle.bold())
                    if model.mode == .companion {
                        companion
                    } else {
                        player
                    }
                    if model.offersToPair {
                        OfferCard(pair: showGlasses, decline: model.decline)
                    }
                    actions
                    if model.explainsPermission {
                        Text("To use this phone with your glasses, turn on Local Network for Nexus Vision World in Settings.")
                            .font(.footnote)
                    }
                }
                .multilineTextAlignment(.center)
                .frame(maxWidth: 480)
                .padding(24)
                .frame(maxWidth: .infinity)
            }
            .scrollBounceBehavior(.basedOnSize)
            .defaultScrollAnchor(.center, for: .alignment)
            .scrollDismissesKeyboard(.interactively)
        }
        .foregroundStyle(.white)
        .animation(.default, value: model.mode)
        .animation(.default, value: model.offersToPair)
    }

    private var companion: some View {
        VStack(spacing: 16) {
            Situation(symbol: "vision.pro", title: "Your glasses are here",
                      detail: model.text.isInWorld ? "When a text field is open in the world, you can type into it here." : "Choose Enter on your glasses to go into the world.")
            TypingCard(model: model.text)
            if SeenInTheWorld.isPossible { SeenInTheWorld().font(.callout) }
        }
    }

    private var player: some View {
        VStack(spacing: 20) {
            Text(entrance.farewell ?? entrance.server.welcome)
            WaitingFile(importing: entrance.engine.importing)
            NameField()
            Button("Enter") {
                model.play()
                entrance.enter()
            }
            .buttonStyle(HomeButtonStyle(isMain: !model.offersToPair))
        }
    }

    private var actions: some View {
        VStack(spacing: 12) {
            Button("My glasses", systemImage: "vision.pro", action: showGlasses)
            if model.mode == .companion {
                Button("Play on this \(DeviceWords.name)", systemImage: "gamecontroller", action: model.play)
            } else {
                AvatarButton(entrance: entrance)
            }
            SettingsButton(entrance: entrance)
        }
        .buttonStyle(.homeSide)
    }
}
