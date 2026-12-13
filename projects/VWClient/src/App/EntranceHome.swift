import SwiftUI

/// What the window shows outside the world.
struct EntranceHome: View {
    let entrance: Entrance
    /// Whether this is the window that the player used last.
    let isInUse: Bool

    @Environment(\.openImmersiveSpace) private var openImmersiveSpace
    @Environment(\.scenePhase) private var scenePhase
    @AppStorage("DisplayName") private var displayName = ""
    @AppStorage("WasAskedHowToLook") private var wasAskedHowToLook = false
    @State private var isChoosing = false
    @State private var entersAfterChoice = false
    @FocusState private var isNaming: Bool

    private var shouldEnter: Bool { entrance.entersByItself && scenePhase == .active && isInUse }

    var body: some View {
        if isChoosing {
            FirstLook { person in
                wasAskedHowToLook = true
                isChoosing = false
                if let person { entrance.engine.avatarEditor.start(as: person) }
                if entersAfterChoice {
                    Task { await entrance.enter(openImmersiveSpace) }
                }
            }
        } else {
            home
        }
    }

    private var home: some View {
        ScrollView {
            VStack(spacing: 32) {
                VStack(spacing: 12) {
                    Text("Nexus Vision World")
                        .font(.extraLargeTitle)
                        .accessibilityAddTraits(.isHeader)
                    Text(entrance.problem ?? entrance.farewell ?? entrance.server.welcome)
                        .foregroundStyle(.secondary)
                    OpenWorldWarning()
                }
                TextField("Your name, which others see", text: $displayName)
                    .textFieldStyle(.roundedBorder)
                    .textContentType(.nickname)
                    .autocorrectionDisabled()
                    .submitLabel(.done)
                    .focused($isNaming)
                    .onChange(of: isNaming, initial: true) { _, isTyping in
                        if !isTyping { showTheNameOthersSee() }
                    }
                    .frame(maxWidth: 360)
                    .disabled(entrance.stage != .outside)
                Button {
                    showTheNameOthersSee()
                    enter()
                } label: {
                    Text("Enter")
                        .font(.title2)
                        .frame(minWidth: 200, minHeight: 60)
                }
                .disabled(entrance.stage != .outside)
                VStack(spacing: 12) {
                    if !FirstLook.people.isEmpty {
                        Button {
                            entersAfterChoice = false
                            isChoosing = true
                        } label: {
                            MenuRow(title: MenuPage.avatar.title, symbol: MenuPage.avatar.symbol)
                        }
                        .buttonBorderShape(.roundedRectangle)
                        .disabled(entrance.stage != .outside)
                    }
                    ForEach(MenuPages.atTheEntrance) { page in
                        NavigationLink(value: page.id) {
                            MenuRow(title: page.title, symbol: page.symbol)
                        }
                        .buttonBorderShape(.roundedRectangle)
                    }
                }
            }
            .multilineTextAlignment(.center)
            .padding(48)
        }
        .scrollBounceBehavior(.basedOnSize)
        .frame(maxHeight: .infinity)
        // The system refuses to open the world while nobody looks, so wait for that
        // and try again until it works.
        .task(id: shouldEnter) {
            while shouldEnter, !Task.isCancelled {
                await entrance.enter(openImmersiveSpace)
                try? await Task.sleep(for: .seconds(2))
            }
        }
    }

    private func enter() {
        entersAfterChoice = true
        isChoosing = !wasAskedHowToLook && !entrance.engine.avatarEditor.hasChosen && !FirstLook.people.isEmpty
        if !isChoosing {
            Task { await entrance.enter(openImmersiveSpace) }
        }
    }

    /// Not while they type, as the space before the next word would go.
    private func showTheNameOthersSee() {
        guard !displayName.isEmpty else { return }
        displayName = VWClientEngine.nameOthersSee(for: displayName)
    }
}
