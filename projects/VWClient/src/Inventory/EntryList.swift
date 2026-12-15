import SwiftUI

/// The open folder as a list or as tiles.
struct EntryList: View {
    @Environment(Entrance.self) private var entrance
    let model: InventoryModel
    let view: VWInventoryView
    let showsTiles: Bool

    /// The one whose options are asked for by a tap, as it has nothing to open.
    @State private var tapped: VWEntry?

    private var optionsForController: VWEntry? {
        view.entries.first { $0.number == entrance.menu.inventoryControllerEntry }
    }

    private var controllerRows: [String] {
        if let entry = optionsForController {
            return ["items"] + entry.choices.map { "option-\($0.rawValue)" }
        }
        return view.entries.map { "entry-\($0.number)" }
    }

    var body: some View {
        Group {
            if let entry = optionsForController {
                controllerOptions(entry)
            } else if showsTiles {
                ScrollView {
                    LazyVGrid(columns: [GridItem(.adaptive(minimum: 120), spacing: 12)], spacing: 12) {
                        ForEach(view.entries, id: \.number) { entry in
                            cell(entry) { EntryTile(entry: entry, isChosen: isChosen(entry)) }
                                .buttonStyle(.plain)
                                .buttonBorderShape(.roundedRectangle(radius: 20))
                        }
                    }
                    .padding(.horizontal, 24)
                    .padding(.vertical, 12)
                }
            } else {
                List(view.entries, id: \.number) { entry in
                    cell(entry) {
                        EntryRow(entry: entry, isChosen: isChosen(entry)) { model.choose($0, for: [entry]) }
                    }
                }
                #if !os(visionOS)
                .scrollContentBackground(.hidden)
                #endif
            }
        }
        .controllerMenuNavigation(entrance.menu, page: MenuPage.inventory.id,
                                  rows: controllerRows)
        .onChange(of: optionsForController?.number) { _, number in
            if number == nil { entrance.menu.inventoryControllerEntry = nil }
        }
        .showsWhenThereIsMore()
        .confirmationDialog(
            tapped?.name ?? "", isPresented: Binding { tapped != nil } set: { _ in tapped = nil },
            titleVisibility: .visible, presenting: tapped
        ) { entry in
            EntryOptionButtons(options: entry.choices) { model.choose($0, for: [entry]) }
        }
    }

    private func cell(_ entry: VWEntry, @ViewBuilder label: () -> some View) -> some View {
        let open = {
            if !model.tap(entry) { tapped = entry }
        }
        return Button(action: open, label: label)
        .controllerMenuAction("entry-\(entry.number)") {
            if !model.tap(entry) { entrance.menu.inventoryControllerEntry = entry.number }
        }
        .contextMenu {
            EntryOptionButtons(options: entry.choices) { model.choose($0, for: [entry]) }
        }
    }

    private func controllerOptions(_ entry: VWEntry) -> some View {
        let close = { entrance.menu.inventoryControllerEntry = nil }
        return Form {
            Button("Back to items", action: close).controllerMenuAction("items", activate: close)
            Section {
                EntryOptionButtons(options: entry.choices, usesController: true) {
                    close()
                    model.choose($0, for: [entry])
                }
            } header: {
                Text(verbatim: entry.name)
            }
        }
    }

    /// Nothing while the player is not choosing.
    private func isChosen(_ entry: VWEntry) -> Bool? {
        entry.isHome ? nil : model.chosen.map { $0.contains(entry.number) }
    }
}

private struct EntryRow: View {
    let entry: VWEntry
    let isChosen: Bool?
    let choose: (VWEntryOption) -> Void

    var body: some View {
        HStack(spacing: 16) {
            entry.picture
                .font(.title2)
                .frame(width: 36)
            VStack(alignment: .leading, spacing: 2) {
                Text(verbatim: entry.name).lineLimit(2)
                entry.details?
                    .font(.callout)
                    .foregroundStyle(.secondary)
                    .lineLimit(1)
            }
            Spacer()
            if let isChosen {
                ChosenMark(isChosen: isChosen)
            } else if !entry.isHome {
                Menu("Options", systemImage: "ellipsis") {
                    EntryOptionButtons(options: entry.choices, choose: choose)
                }
                .labelStyle(.iconOnly)
                .buttonStyle(.borderless)
            }
        }
        .frame(minHeight: 52)
        .contentShape(.rect)
    }
}

private struct EntryTile: View {
    let entry: VWEntry
    let isChosen: Bool?

    var body: some View {
        VStack(spacing: 8) {
            entry.picture
                .font(.system(size: 40))
                .frame(height: 52)
            Text(verbatim: entry.name)
                .font(.callout)
                .multilineTextAlignment(.center)
                .lineLimit(2, reservesSpace: true)
        }
        .padding(12)
        .frame(maxWidth: .infinity)
        .background(.white.opacity(0.08), in: .rect(cornerRadius: 20))
        .overlay(alignment: .topTrailing) {
            if let isChosen {
                ChosenMark(isChosen: isChosen).padding(8)
            }
        }
        .lightsUpWhenMeant(in: .rect(cornerRadius: 20))
    }
}

private struct ChosenMark: View {
    let isChosen: Bool

    var body: some View {
        Image(systemName: isChosen ? "checkmark.circle.fill" : "circle")
            .font(.title2)
            .accessibilityLabel(isChosen ? "Chosen" : "Not chosen")
    }
}
