import SwiftUI

extension MenuPage {
    static let avatar = MenuPage(
        "avatar", title: "Avatar", symbol: "figure.stand", isOnlyInWorld: true
    ) { AvatarPage() }
}

/// Changes how the player looks, while the figure beside the window shows it.
private struct AvatarPage: View {
    @Environment(Entrance.self) private var entrance
    @State private var model: LookModel?

    var body: some View {
        Group {
            if let model, let state = model.state {
                choices(of: model, in: state)
            } else {
                ContentUnavailableView(
                    "Getting the clothes out", systemImage: "hanger",
                    description: Text("This takes a moment."))
            }
        }
        .task {
            let model = LookModel(editor: entrance.engine.avatarEditor)
            self.model = model
            await model.run()
        }
        .onDisappear { model?.end() }
    }

    private func choices(of model: LookModel, in state: VWLookState) -> some View {
        Form {
            Section {
                Group {
                    TurnStrip { entrance.engine.avatarEditor.turn(by: $0) }
                    PersonRow(people: model.people, chosen: state.person) { person in
                        model.change { $0.choose(person: person) }
                    }
                    LookPartPicker(model: model)
                }
                .listRowInsets(EdgeInsets(top: 6, leading: 20, bottom: 6, trailing: 20))
            }
            LookSections(model: model, state: state)
            Section {
                Button("Surprise me", systemImage: "dice") { model.change { $0.surprise() } }
                Button("Take all my changes off", systemImage: "arrow.counterclockwise") { model.change { $0.reset() } }
            } footer: {
                Text(model.reach)
            }
        }
        .environment(\.defaultMinListRowHeight, 44)
        .showsWhenThereIsMore()
        .safeAreaInset(edge: .bottom) { finishing(model, state) }
    }

    private func finishing(_ model: LookModel, _ state: VWLookState) -> some View {
        HStack(spacing: 16) {
            Button("Undo", systemImage: "arrow.uturn.backward") { model.change { $0.undo() } }
                .labelStyle(.iconOnly)
                .disabled(!state.canUndo)
            Spacer()
            Button("Cancel") { model.change { $0.cancel() } }
                .disabled(!state.isChanged)
            Button("Save") { model.change { $0.save() } }
                .buttonStyle(.borderedProminent)
                .disabled(!state.isChanged)
        }
        .padding(.horizontal, 24)
        .padding(.vertical, 16)
        .background(.regularMaterial)
    }
}

private struct PersonRow: View {
    let people: [String]
    let chosen: String
    let choose: (String) -> Void

    var body: some View {
        ScrollViewReader { row in
            ScrollView(.horizontal, showsIndicators: false) {
                HStack(spacing: 12) {
                    ForEach(people, id: \.self) { person in
                        Button(person.capitalized) { choose(person) }
                            .buttonStyle(.bordered)
                            .tint(person == chosen ? .accentColor : nil)
                            .accessibilityAddTraits(person == chosen ? .isSelected : [])
                    }
                }
            }
            .onAppear { row.scrollTo(chosen, anchor: .center) }
        }
        .accessibilityLabel("Start from")
    }
}
