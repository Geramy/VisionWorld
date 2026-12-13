import SwiftUI

/// The first thing on the screen. It chooses nothing that the app can find out itself.
struct HomePage: View {
    let entrance: Entrance
    let model: ModeModel
    let scan: () -> Void

    var body: some View {
        ZStack {
            Backdrop()
            ScrollView {
                VStack(spacing: 24) {
                    Text("Vision World").font(.largeTitle.bold())
                    if model.mode == .companion {
                        companion
                    } else {
                        player
                    }
                    if model.offer != .none {
                        OfferCard(model: model)
                    }
                    actions
                    if model.explainsPermission {
                        Text("To use this phone with your glasses, turn on Local Network for Vision World in Settings.")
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
        Situation(symbol: "vision.pro", title: "This phone helps your glasses",
                  detail: "You stay in the world with your glasses.")
    }

    private var player: some View {
        VStack(spacing: 20) {
            Text(entrance.server.welcome)
            OpenWorldWarning()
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
            Button(action: scan) {
                Label("Scan something", systemImage: "cube.transparent").wideButton()
            }
            Button {
                model.choose(model.mode == .companion ? .player : .companion)
            } label: {
                Text(model.mode == .companion ? "Play on this phone" : "Help my glasses").wideButton()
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
