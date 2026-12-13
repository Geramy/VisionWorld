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
                    if model.offer != .none {
                        OfferCard(model: model, pair: showGlasses)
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
        .tint(.white)
        .animation(.default, value: model.mode)
        .animation(.default, value: model.offer)
    }

    private var companion: some View {
        Situation(symbol: "vision.pro", title: "Your glasses are here",
                  detail: "Go on with them, or play on this \(DeviceWords.name).")
    }

    private var player: some View {
        VStack(spacing: 20) {
            Text(entrance.farewell ?? entrance.server.welcome)
            WaitingFile(importing: entrance.engine.importing)
            NameField()
            Button {
                model.choose(.player)
                entrance.enter()
            } label: {
                Text("Enter").wideButton().foregroundStyle(Backdrop.night)
            }
            .buttonStyle(.glassProminent)
        }
    }

    private var actions: some View {
        VStack(spacing: 12) {
            Button(action: showGlasses) {
                Label("My glasses", systemImage: "vision.pro").wideButton()
            }
            if model.mode == .companion {
                Button { model.choose(.player) } label: {
                    Text("Play on this \(DeviceWords.name)").wideButton()
                }
            }
            if model.mode != .companion {
                AvatarButton(entrance: entrance)
            }
            SettingsButton(entrance: entrance)
        }
        .buttonStyle(.glass)
    }
}

private extension View {
    func wideButton() -> some View {
        font(.headline).frame(maxWidth: .infinity, minHeight: 36)
    }
}
