import SwiftUI

extension MenuPage {
    static let avatar = MenuPage(
        "avatar", title: "Avatar", symbol: "figure.stand", isOnlyInWorld: true
    ) { AvatarPage() }
}

/// Changes how the player looks, while the figure beside the window shows it.
private struct AvatarPage: View {
    @Environment(Entrance.self) private var entrance
    @State private var state: VWLookState?
    @State private var reach = ""
    @State private var part = LookPart.body

    private var editor: VWAvatarEditor { entrance.engine.avatarEditor }

    var body: some View {
        Group {
            if let state {
                choices(in: state)
            } else {
                ContentUnavailableView(
                    "Getting the clothes out", systemImage: "hanger",
                    description: Text("This takes a moment."))
            }
        }
        .task {
            while !editor.begin(), !Task.isCancelled {
                try? await Task.sleep(for: .milliseconds(250))
            }
            state = editor.state
            while !Task.isCancelled {
                reach = editor.reach
                try? await Task.sleep(for: .milliseconds(500))
            }
        }
        .onDisappear { editor.end() }
    }

    private func choices(in state: VWLookState) -> some View {
        Form {
            Section {
                TurnStrip { editor.turn(by: $0) }
            } footer: {
                Text("Your figure stands beside this page.")
            }
            Section("Start from") {
                PersonRow(people: editor.people, chosen: state.person) { person in
                    change { $0.choose(person: person) }
                }
            }
            if state.sliderGroups.isEmpty {
                colors(in: state)
            } else {
                Picker("Change", selection: $part) {
                    ForEach(LookPart.allCases, id: \.self) { Text($0.title) }
                }
                .pickerStyle(.segmented)
                switch part {
                case .body, .face: sliders(in: state.sliderGroups.filter { $0.isOfFace == (part == .face) })
                case .colors: colors(in: state)
                }
            }
            Section {
                Button("Surprise me", systemImage: "dice") { change { $0.surprise() } }
                Button("Take all my changes off", systemImage: "arrow.counterclockwise") { change { $0.reset() } }
            } footer: {
                Text(reach)
            }
        }
        .showsWhenThereIsMore()
        .safeAreaInset(edge: .bottom) { finishing(state) }
    }

    private func colors(in state: VWLookState) -> some View {
        ForEach(state.choices, id: \.part) { choice in
            Section(LocalizedStringKey(choice.title)) {
                ColorRow(colors: choice.colors.map(\.uint32Value), chosen: choice.chosen.uint32Value) { color in
                    change { $0.choose(color: color, part: choice.part) }
                }
            }
        }
    }

    private func sliders(in groups: [VWSliderGroup]) -> some View {
        Section {
            ForEach(groups, id: \.title) { group in
                DisclosureGroup(LocalizedStringKey(group.title)) {
                    ForEach(group.sliders, id: \.number) { slider in
                        LookSliderRow(slider: slider) { amount, isDragging in
                            change { $0.slide(slider.number, to: amount, isDragging: isDragging) }
                        }
                    }
                }
            }
        }
    }

    private func finishing(_ state: VWLookState) -> some View {
        HStack(spacing: 16) {
            Button("Undo", systemImage: "arrow.uturn.backward") { change { $0.undo() } }
                .labelStyle(.iconOnly)
                .disabled(!state.canUndo)
            Spacer()
            Button("Cancel") { change { $0.cancel() } }
                .disabled(!state.isChanged)
            Button("Save") { change { $0.save() } }
                .buttonStyle(.borderedProminent)
                .disabled(!state.isChanged)
        }
        .padding(.horizontal, 24)
        .padding(.vertical, 16)
        .background(.regularMaterial)
    }

    private func change(_ step: (VWAvatarEditor) -> Void) {
        step(editor)
        state = editor.state
    }
}

private enum LookPart: CaseIterable {
    case body, face, colors

    var title: LocalizedStringKey {
        switch self {
        case .body: "Body"
        case .face: "Face"
        case .colors: "Colors"
        }
    }
}

private struct PersonRow: View {
    let people: [String]
    let chosen: String
    let choose: (String) -> Void

    var body: some View {
        LazyVGrid(columns: Array(repeating: GridItem(.flexible(), spacing: 12), count: 4), spacing: 12) {
            ForEach(people, id: \.self) { person in
                Button(person.capitalized) { choose(person) }
                    .buttonStyle(.bordered)
                    .tint(person == chosen ? .accentColor : nil)
                    .accessibilityAddTraits(person == chosen ? .isSelected : [])
            }
        }
        .padding(.vertical, 4)
    }
}
