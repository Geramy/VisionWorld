import SwiftUI

/// Writes into the text field that is open on the glasses, or says something to people nearby.
struct TypingCard: View {
    let model: GlassesText

    var body: some View {
        if let label = model.label {
            card(Text(verbatim: label)) { GlassesFieldEditor(model: model).id(label) }
        } else if model.maySpeak {
            card(Text("Say something to people nearby")) { SayEditor(model: model) }
        }
    }

    private func card(_ title: Text, @ViewBuilder content: () -> some View) -> some View {
        VStack(spacing: 12) {
            title.font(.headline)
            content()
        }
        .padding(16)
        .background(Backdrop.panel, in: .rect(cornerRadius: 32))
    }
}

private struct GlassesFieldEditor: View {
    let model: GlassesText
    @State private var typed = ""
    /// What `typed` was written for.
    @State private var turns = 0

    var body: some View {
        if model.hidesText {
            Text("There is text in this field on your glasses.").font(.callout)
            Button("Go on writing here", systemImage: "keyboard", action: model.open)
                .buttonStyle(.homeMain)
        } else {
            TypingField(text: $typed, prompt: "Type here", hasManyLines: model.hasManyLines, finish: finish)
                .onChange(of: model.turns, initial: true) { take() }
                // More than the glasses can take does not go in here either.
                .onChange(of: typed) { if !model.type(typed, at: turns) { take() } }
            switch model.button {
            case .send: Button("Send", systemImage: "arrow.up", action: finish).buttonStyle(.homeMain)
            case .done: Button("Done", action: finish).buttonStyle(.homeMain)
            case .none: EmptyView()
            }
        }
    }

    private func take() {
        typed = model.text
        turns = model.turns
    }

    private func finish() { model.submit(typed, at: turns) }
}

private struct SayEditor: View {
    @Bindable var model: GlassesText

    var body: some View {
        TypingField(text: $model.draft, prompt: "Message", hasManyLines: true, finish: {})
            .disabled(model.isSaying)
        Button("Send", systemImage: "arrow.up", action: model.say)
            .buttonStyle(.homeMain)
            .disabled(model.isSaying || model.draft.trimmingCharacters(in: .whitespacesAndNewlines).isEmpty)
        if let problem { Text(problem).font(.footnote) }
    }

    private var problem: LocalizedStringKey? {
        switch model.answer {
        case .notNow: "That could not be sent. It may be too long, or nobody could get it just now."
        case .notAllowed: "Your glasses do not let this phone write to people nearby."
        default: nil
        }
    }
}
