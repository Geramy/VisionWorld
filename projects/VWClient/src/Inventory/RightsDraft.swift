import SwiftUI

/// What the next owner of something may do, while the player changes it.
struct RightsDraft: Identifiable {
    let entries: [VWEntry]
    var rights: VWEntryRights

    var id: VWEntryNumber { entries.first?.number ?? 0 }
    /// Nobody can pass on more than they have. A folder passes on what its things allow.
    var most: VWEntryRights {
        entries.filter { $0.kind != .folder }.reduce([.copy, .change, .giveAway]) {
            $0.intersection($1.allowed)
        }
    }

    init(entries: [VWEntry]) {
        self.entries = entries
        rights = entries.reduce([.copy, .change, .giveAway]) { $0.intersection($1.nextOwner) }
    }
}

struct RightsSheet: View {
    let model: InventoryModel
    @State var draft: RightsDraft

    @Environment(\.dismiss) private var dismiss

    var body: some View {
        NavigationStack {
            Form {
                Section {
                    toggle("Copy it", .copy)
                    toggle("Change it", .change)
                    toggle("Give it away", .giveAway)
                } header: {
                    Text("Whoever gets this from you may")
                } footer: {
                    Text("It does not change what you may do with it yourself.")
                }
            }
            .navigationTitle(draft.entries.count == 1 ? Text(verbatim: draft.entries[0].name) : Text("\(draft.entries.count) things"))
            .fitsASheet()
            .toolbar {
                ToolbarItem(placement: .cancellationAction) { Button("Cancel") { dismiss() } }
                ToolbarItem(placement: .confirmationAction) {
                    Button("Save") {
                        model.allow(draft.rights, of: draft.entries)
                        dismiss()
                    }
                }
            }
        }
    }

    private func toggle(_ title: LocalizedStringKey, _ right: VWEntryRights) -> some View {
        Toggle(title, isOn: Binding {
            draft.rights.contains(right)
        } set: { isOn in
            if isOn { draft.rights.insert(right) } else { draft.rights.remove(right) }
        })
        .disabled(!draft.most.contains(right))
    }
}
