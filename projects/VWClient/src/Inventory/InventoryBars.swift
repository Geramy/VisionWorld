import SwiftUI

/// The way to the open folder. A tap on a step goes back to it.
struct PathBar: View {
    let model: InventoryModel
    let path: [VWFolderStep]

    var body: some View {
        VStack(spacing: 0) {
            ScrollView(.horizontal, showsIndicators: false) {
                HStack(spacing: 4) {
                    step(Text("All"), leadsTo: 0, isHere: path.isEmpty)
                    ForEach(path, id: \.number) { folder in
                        Image(systemName: "chevron.right")
                            .font(.caption)
                            .foregroundStyle(.secondary)
                            .accessibilityHidden(true)
                        step(Text(verbatim: folder.name), leadsTo: folder.number,
                             isHere: folder.number == path.last?.number)
                    }
                }
                .padding(.horizontal, 16)
                .padding(.vertical, 8)
            }
            .defaultScrollAnchor(.trailing)
            .defaultScrollAnchor(.leading, for: .alignment)
            Divider()
        }
    }

    private func step(_ name: Text, leadsTo folder: VWEntryNumber, isHere: Bool) -> some View {
        Button { model.open(folder) } label: {
            name.fontWeight(isHere ? .bold : .regular).lineLimit(1)
        }
        .buttonStyle(.borderless)
        .disabled(isHere)
    }
}

/// What can be done with the chosen entries.
struct ChoiceBar: View {
    let model: InventoryModel
    let view: VWInventoryView

    var body: some View {
        let chosen = view.entries.filter { model.chosen?.contains($0.number) == true }
        let options = view.options(for: Set(chosen.map { NSNumber(value: $0.number) }))
            .compactMap { VWEntryOption(rawValue: $0.intValue) }
        HStack(spacing: 12) {
            Text(chosen.isEmpty ? "Choose things" : "\(chosen.count) chosen")
            Spacer()
            ForEach(options, id: \.rawValue) { option in
                Button(LocalizedStringKey(option.name), systemImage: option.symbol, role: option.role) {
                    model.choose(option, for: chosen)
                }
                .labelStyle(.iconOnly)
                .help(LocalizedStringKey(option.name))
            }
            Button("Done") { model.chosen = nil }
        }
        .barLook()
    }
}

/// While entries are on their way to another folder.
struct CarryBar: View {
    let model: InventoryModel
    let carried: InventoryModel.Carried
    let canPutDown: Bool

    var body: some View {
        HStack(spacing: 12) {
            VStack(alignment: .leading) {
                if carried.entries.count == 1, let entry = carried.entries.first {
                    Text(verbatim: entry.name).lineLimit(1)
                } else {
                    Text("\(carried.entries.count) things")
                }
                Text("Open the folder for it")
                    .font(.caption)
                    .foregroundStyle(.secondary)
            }
            Spacer()
            Button("Cancel") { model.carried = nil }
            Button(carried.isCopy ? "Copy here" : "Put here") { model.putDown() }
                .buttonStyle(.borderedProminent)
                .disabled(!canPutDown)
        }
        .barLook()
    }
}

private extension View {
    func barLook() -> some View {
        padding(.horizontal, 24)
            .padding(.vertical, 12)
            .background(.regularMaterial)
    }
}
