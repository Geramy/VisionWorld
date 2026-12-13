import SwiftUI

/// Where a note is read and written. The text stays until the server has kept it.
struct NoteEditor: View {
    let model: InventoryModel
    @State var note: NoteDraft

    @Environment(\.dismiss) private var dismiss
    @FocusState private var isNaming: Bool
    @State private var isSaving = false
    @State private var asksToDrop = false
    @State private var problem: String?

    var body: some View {
        NavigationStack {
            VStack(alignment: .leading, spacing: 12) {
                if !note.isLocked {
                    TextField("Name", text: $note.name)
                        .font(.title3)
                        .padding(.horizontal, 20)
                        .frame(minHeight: 52)
                        .background(.black.opacity(0.35), in: .rect(cornerRadius: 20))
                        .focused($isNaming)
                }
                text
                if let problem {
                    Label(LocalizedStringKey(problem), systemImage: "exclamationmark.circle")
                        .foregroundStyle(.orange)
                } else if note.bytesLeft < 200 {
                    Text(note.bytesLeft < 0 ? "The note is too long." : "The note is nearly full.")
                        .foregroundStyle(.secondary)
                }
            }
            .padding(24)
            .navigationTitle(note.isLocked ? Text(verbatim: note.name) : Text(note.number == nil ? "New note" : "Note"))
            .fitsASheet()
            .toolbar {
                ToolbarItem(placement: .cancellationAction) {
                    Button(note.isLocked || !note.hasChanged ? "Close" : "Cancel", action: close)
                }
                if !note.isLocked {
                    ToolbarItem(placement: .confirmationAction) {
                        Button("Save", action: save)
                            .disabled(!note.hasChanged || note.bytesLeft < 0 || isSaving)
                    }
                }
            }
        }
        .interactiveDismissDisabled(note.hasChanged)
        .confirmationDialog("Keep what you wrote?", isPresented: $asksToDrop) {
            Button("Save", action: save)
            Button("Do not save", role: .destructive) { dismiss() }
        }
    }

    @ViewBuilder
    private var text: some View {
        if note.isLocked {
            ScrollView {
                Text(verbatim: note.text)
                    .font(.title3)
                    .frame(maxWidth: .infinity, alignment: .leading)
            }
        } else {
            TextEditor(text: $note.text)
                .font(.title3)
                .scrollContentBackground(.hidden)
                .padding(12)
                .background(.black.opacity(0.35), in: .rect(cornerRadius: 20))
                .phoneMayType(into: $note.text, PhoneField(label: "Note", hasManyLines: true))
                .phoneMayType(
                    into: $note.name, while: isNaming,
                    PhoneField(label: "Name of the note", button: .done, press: { isNaming = false }))
        }
    }

    private func close() {
        if note.isLocked || !note.hasChanged {
            dismiss()
        } else {
            asksToDrop = true
        }
    }

    private func save() {
        isSaving = true
        Task {
            problem = await model.keep(note.named)
            isSaving = false
            if problem == nil {
                dismiss()
            }
        }
    }
}
