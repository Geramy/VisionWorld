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
        let turn: (Float) -> Void = { entrance.engine.avatarEditor.turn(by: $0) }
        let person = Binding(get: { state.person }, set: { name in model.change { $0.choose(person: name) } })
        let parts = LookPartPicker(model: model)
        let details = LookSections(model: model, state: state)
        let surprise = { model.change { $0.surprise() } }
        let reset = { model.change { $0.reset() } }
        let rows = ["turn"] + (model.people.isEmpty ? [] : ["person"])
            + (parts.choices.isEmpty ? [] : ["part"]) + details.controllerRows
            + ["surprise", "reset"] + (state.canUndo ? ["undo"] : []) + (state.isChanged ? ["cancel", "save"] : [])
        return Form {
            Section {
                Group {
                    TurnStrip(turn: turn)
                        .controllerMenuAction("turn", adjust: { turn(Float($0) * .pi / 4) }) { turn(.pi / 4) }
                    PersonRow(people: model.people, chosen: state.person) { person.wrappedValue = $0 }
                        .controllerMenuPicker("person", selection: person, choices: model.people)
                    parts
                }
                .listRowInsets(EdgeInsets(top: 6, leading: 20, bottom: 6, trailing: 20))
            }
            details
            Section {
                Button("Surprise me", systemImage: "dice", action: surprise)
                    .controllerMenuAction("surprise", activate: surprise)
                Button("Take all my changes off", systemImage: "arrow.counterclockwise", action: reset)
                    .controllerMenuAction("reset", activate: reset)
            } footer: {
                Text(model.reach)
            }
        }
        .environment(\.defaultMinListRowHeight, 44)
        .showsWhenThereIsMore()
        .safeAreaInset(edge: .bottom) { finishing(model, state) }
        .controllerMenuNavigation(entrance.menu, page: MenuPage.avatar.id, rows: rows)
    }

    private func finishing(_ model: LookModel, _ state: VWLookState) -> some View {
        let undo = { model.change { $0.undo() } }
        let cancel = { model.change { $0.cancel() } }
        let save = { model.change { $0.save() } }
        return HStack(spacing: 16) {
            Button("Undo", systemImage: "arrow.uturn.backward", action: undo)
                .labelStyle(.iconOnly)
                .controllerMenuAction("undo", activate: undo)
                .disabled(!state.canUndo)
            Spacer()
            Button("Cancel", action: cancel)
                .controllerMenuAction("cancel", activate: cancel)
                .disabled(!state.isChanged)
            Button("Save", action: save)
                .buttonStyle(.borderedProminent)
                .controllerMenuAction("save", activate: save)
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
