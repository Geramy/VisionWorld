import SwiftUI

private enum ScriptDetailTab: String, CaseIterable, Identifiable {
    case code = "Code"
    case ai = "AI Helper"
    case console = "Console"
    var id: String { rawValue }
}

private struct ScriptAiTurn: Identifiable {
    let id = UUID()
    let isAssistant: Bool
    let text: String
    let proposedSource: String
}

/// Full read/write Luau script editor opened by clicking a script in Edit Mode's Scripts list box.
struct ObjectScriptDetailView: View {
    let editor: VWScriptEditor
    let scriptName: String
    let canWrite: Bool
    @Binding var draft: String
    let onImport: () -> Void
    let onBack: () -> Void

    @State private var tab: ScriptDetailTab = .code
    @State private var prompt = ""
    @State private var lastAiReply = ""
    @State private var turns: [ScriptAiTurn] = []
    @State private var dictation = ScriptVoiceDictation()

    var body: some View {
        VStack(alignment: .leading, spacing: 10) {
            headerBar
            if canWrite {
                Picker("Editor View", selection: $tab) {
                    ForEach(ScriptDetailTab.allCases) { Text($0.rawValue).tag($0) }
                }
                .pickerStyle(.segmented)
            }
            switch tab {
            case .code: codePane
            case .ai: aiPane
            case .console: consolePane
            }
        }
        .onChange(of: editor.revision) { _, _ in syncAiReply() }
        .onDisappear { dictation.stop() }
    }

    private var headerBar: some View {
        HStack(spacing: 8) {
            Button(action: onBack) {
                Label("Scripts", systemImage: "chevron.left")
            }
            .buttonStyle(.bordered)
            .controlSize(.small)

            Text(verbatim: scriptName)
                .font(.callout.monospaced().bold())
                .lineLimit(1)

            Label(editor.isRunning ? "Running" : "Stopped",
                  systemImage: editor.isRunning ? "play.circle.fill" : "stop.circle")
                .font(.caption.bold())
                .padding(.horizontal, 8).padding(.vertical, 3)
                .background((editor.isRunning ? Color.green : Color.secondary).opacity(0.18), in: Capsule())
                .foregroundStyle(editor.isRunning ? .green : .secondary)

            Spacer()

            if editor.memoryBytes > 0 {
                Text("\(editor.memoryBytes / 1024) kB")
                    .font(.caption.monospaced())
                    .foregroundStyle(.secondary)
            }
            if !canWrite {
                Label("Read Only", systemImage: "lock.fill")
                    .font(.caption)
                    .foregroundStyle(.secondary)
            }
        }
    }

    private var codePane: some View {
        VStack(alignment: .leading, spacing: 8) {
            if canWrite {
                TextEditor(text: $draft)
                    .font(.system(.callout, design: .monospaced))
                    .scrollContentBackground(.hidden)
                    .padding(10)
                    .frame(maxWidth: .infinity, maxHeight: .infinity)
                    .background(.black.opacity(0.36), in: .rect(cornerRadius: 12))
                    .overlay(RoundedRectangle(cornerRadius: 12).strokeBorder(.white.opacity(0.14)))
            } else {
                ScrollView {
                    Text(verbatim: draft.isEmpty ? editor.source : draft)
                        .font(.system(.callout, design: .monospaced))
                        .textSelection(.enabled)
                        .frame(maxWidth: .infinity, alignment: .leading)
                        .padding(10)
                }
                .frame(maxWidth: .infinity, maxHeight: .infinity)
                .background(.black.opacity(0.36), in: .rect(cornerRadius: 12))
                .overlay(RoundedRectangle(cornerRadius: 12).strokeBorder(.white.opacity(0.14)))
            }

            if !editor.diagnostics.isEmpty {
                ScrollView {
                    VStack(alignment: .leading, spacing: 4) {
                        ForEach(Array(editor.diagnostics.enumerated()), id: \.offset) { _, d in
                            Label("Line \(d.line): \(d.message)",
                                  systemImage: d.isError ? "xmark.octagon.fill" : "exclamationmark.triangle.fill")
                                .font(.caption.monospaced())
                                .foregroundStyle(d.isError ? .red : .orange)
                        }
                    }
                    .frame(maxWidth: .infinity, alignment: .leading)
                }
                .frame(maxHeight: 80)
                .padding(8)
                .background(.black.opacity(0.28), in: .rect(cornerRadius: 8))
            }

            if canWrite {
                HStack(spacing: 8) {
                    Button("Import…", action: onImport)
                    Button("Check") { editor.check(draft) }
                    if editor.canUndo { Button("Undo") { editor.undo() } }
                    Spacer()
                    if !editor.notice.isEmpty {
                        Text(verbatim: editor.notice).font(.caption).foregroundStyle(.secondary).lineLimit(1)
                    }
                    if editor.isRunning {
                        Button("Stop", role: .destructive) { editor.stop() }
                    }
                    Button("Save & Run") { editor.saveAndRun(draft) }
                        .buttonStyle(.borderedProminent)
                }
                .buttonStyle(.bordered)
                .controlSize(.small)
            }
        }
    }

    private var aiPane: some View {
        VStack(alignment: .leading, spacing: 8) {
            Text("Ask the server AI helper to write or update this Luau script. Drafts only run when you press Apply.")
                .font(.caption)
                .foregroundStyle(.secondary)
            ScrollView {
                VStack(alignment: .leading, spacing: 8) {
                    ForEach(turns) { turn in
                        VStack(alignment: .leading, spacing: 6) {
                            Text(turn.isAssistant ? "AI Helper" : "You")
                                .font(.caption.bold())
                                .foregroundStyle(turn.isAssistant ? .cyan : .secondary)
                            Text(verbatim: turn.text).font(.callout)
                            if !turn.proposedSource.isEmpty {
                                HStack(spacing: 8) {
                                    Button("Apply to Editor") {
                                        draft = turn.proposedSource
                                        tab = .code
                                    }
                                    Button("Apply & Run") {
                                        draft = turn.proposedSource
                                        editor.saveAndRun(turn.proposedSource)
                                        tab = .code
                                    }
                                    .buttonStyle(.borderedProminent)
                                }
                                .buttonStyle(.bordered)
                                .controlSize(.small)
                            }
                        }
                        .padding(10)
                        .frame(maxWidth: .infinity, alignment: .leading)
                        .background(.black.opacity(0.28), in: .rect(cornerRadius: 10))
                    }
                    if editor.aiStatus == .working {
                        HStack(spacing: 8) {
                            ProgressView()
                            Text("Writing and checking Luau...").font(.callout).foregroundStyle(.secondary)
                        }
                    }
                }
            }
            .frame(maxWidth: .infinity, maxHeight: .infinity)
            if let problem = dictation.problem {
                Text(verbatim: problem).font(.caption).foregroundStyle(.orange)
            }
            HStack(spacing: 8) {
                TextField("Describe what this object should do...", text: $prompt).textFieldStyle(.roundedBorder)
                Button(dictation.isListening ? "Stop" : "Talk") { dictation.toggle { prompt = $0 } }
                Button("Ask AI") { sendPrompt() }
                    .buttonStyle(.borderedProminent)
                    .disabled(prompt.trimmingCharacters(in: .whitespacesAndNewlines).isEmpty || editor.aiStatus == .working)
            }
            .controlSize(.small)
        }
    }

    private var consolePane: some View {
        ScrollView {
            VStack(alignment: .leading, spacing: 4) {
                if editor.consoleLines.isEmpty {
                    Text("No console output yet. Use print(...) in your script.")
                        .font(.callout)
                        .foregroundStyle(.secondary)
                } else {
                    ForEach(Array(editor.consoleLines.enumerated()), id: \.offset) { _, line in
                        Text(verbatim: line)
                            .font(.caption.monospaced())
                            .textSelection(.enabled)
                            .frame(maxWidth: .infinity, alignment: .leading)
                    }
                }
            }
            .padding(10)
        }
        .frame(maxWidth: .infinity, maxHeight: .infinity)
        .background(.black.opacity(0.36), in: .rect(cornerRadius: 12))
        .overlay(RoundedRectangle(cornerRadius: 12).strokeBorder(.white.opacity(0.14)))
    }

    private func sendPrompt() {
        let q = prompt.trimmingCharacters(in: .whitespacesAndNewlines)
        guard !q.isEmpty else { return }
        dictation.stop()
        prompt = ""
        let history = turns.map { $0.text }
        turns.append(ScriptAiTurn(isAssistant: false, text: q, proposedSource: ""))
        editor.askAi(q, source: draft, history: history)
    }

    private func syncAiReply() {
        if editor.aiStatus != .working && !editor.aiReply.isEmpty && editor.aiReply != lastAiReply {
            lastAiReply = editor.aiReply
            turns.append(ScriptAiTurn(isAssistant: true, text: editor.aiReply, proposedSource: editor.aiProposedSource))
        }
    }
}
