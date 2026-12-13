import SwiftUI

extension View {
    /// The questions of the inventory page, and what went wrong.
    func asks(_ model: InventoryModel) -> some View { modifier(InventoryQuestions(model: model)) }
}

private struct InventoryQuestions: ViewModifier {
    @Bindable var model: InventoryModel
    @State private var typed = ""

    func body(content: Content) -> some View {
        content
            .alert(title, isPresented: isAsked(needsName: true), presenting: model.question) { question in
                TextField("Name", text: $typed)
                Button("Cancel", role: .cancel) {}
                Button(isRenaming ? "Rename" : "Keep") { answer(question, typed) }
                    .disabled(typed.trimmingCharacters(in: .whitespacesAndNewlines).isEmpty)
            }
            .confirmationDialog(
                title, isPresented: isAsked(needsName: false), titleVisibility: .visible,
                presenting: model.question
            ) { question in
                Button("Delete for good", role: .destructive) { answer(question, "") }
            } message: { _ in
                Text("Nobody can bring it back.")
            }
            .alert("Inventory", isPresented: Binding { model.problem != nil } set: { _ in model.problem = nil }) {
                Button("OK") {}
            } message: {
                Text(LocalizedStringKey(model.problem ?? ""))
            }
            .onChange(of: needsName) { typed = suggestion }
            .phoneMayType(
                into: $typed, while: needsName == true,
                PhoneField(label: "Name", receiver: "\(String(describing: model.question))", button: .done, press: finish))
    }

    private var needsName: Bool? {
        switch model.question {
        case .newFolder, .place, .rename: true
        case .remove, .emptyTrash: false
        case nil: nil
        }
    }
    private var isRenaming: Bool {
        if case .rename = model.question { true } else { false }
    }
    private var suggestion: String {
        switch model.question {
        case .rename(let entry): entry.name
        case .place: String(localized: "My place")
        default: ""
        }
    }
    private var title: Text {
        switch model.question {
        case .newFolder: Text("Name of the folder")
        case .place: Text("Name of this place")
        case .rename: Text("New name")
        case .remove(let entries) where entries.count == 1:
            Text("Delete \u{201C}\(entries[0].name)\u{201D}?")
        case .remove(let entries): Text("Delete \(entries.count) things?")
        case .emptyTrash: Text("Empty the trash?")
        case nil: Text(verbatim: "")
        }
    }

    private func isAsked(needsName wanted: Bool) -> Binding<Bool> {
        Binding { needsName == wanted } set: { isAsked in
            if !isAsked, needsName == wanted { model.question = nil }
        }
    }

    private func finish() {
        if let question = model.question, needsName == true,
            !typed.trimmingCharacters(in: .whitespacesAndNewlines).isEmpty {
            answer(question, typed)
        }
    }

    private func answer(_ question: InventoryModel.Question, _ name: String) {
        switch question {
        case .newFolder: model.makeFolder(name)
        case .place: model.keepPlace(name)
        case .rename(let entry): model.rename(entry, to: name)
        case .remove(let entries): model.remove(entries)
        case .emptyTrash: model.emptyTrash()
        }
        model.question = nil
    }
}
