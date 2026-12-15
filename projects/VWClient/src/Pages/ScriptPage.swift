import SwiftUI

extension MenuPage {
    static let script = MenuPage(
        "script", title: "Script", symbol: "chevron.left.forwardslash.chevron.right",
        isOnlyInWorld: true, isListed: false
    ) { ScriptPage() }
}

private enum ScriptTab: String, CaseIterable, Identifiable {
    case code = "Code"
    case ai = "AI Helper"
    case console = "Console"
    var id: String { rawValue }
}

private struct AiTurn: Identifiable {
    let id = UUID()
    let isAssistant: Bool
    let text: String
    let proposedSource: String
}

/// In-world Luau Script IDE and server-side AI helper (`api.nexus-projects.ai`).
private struct ScriptPage: View {
    @Environment(Entrance.self) private var entrance
    @State private var tab: ScriptTab = .code
    @State private var draft = ""
    @State private var prompt = ""
    @State private var loadedThing: UInt64 = 0; @State private var lastRevision: UInt64 = 0
    @State private var lastAiReply = ""; @State private var turns: [AiTurn] = []
    @State private var dictation = ScriptVoiceDictation()
    @State private var isImporting = false; @State private var importError = ""

    var body: some View {
        TimelineView(.periodic(from: .now, by: 0.4)) { _ in
            let editor = entrance.engine.scriptEditor
            content(editor)
                .onChange(of: editor.revision) { _, _ in sync(editor) }
                .onAppear { sync(editor) }
                .onDisappear { dictation.stop() }
                .fileImporter(isPresented: $isImporting, allowedContentTypes: ScriptFileImport.allowedTypes) {
                    handleImport($0, editor: editor)
                }
        }
    }

    @ViewBuilder
    private func content(_ editor: VWScriptEditor) -> some View {
        if !entrance.engine.isConnected {
            NotConnectedView(about: "Connect to a world to edit object scripts.")
        } else if !editor.isKnown {
            VStack(spacing: 12) { ProgressView(); Text("Loading object script...").foregroundStyle(.secondary) }
                .frame(maxWidth: .infinity, maxHeight: .infinity)
        } else if !editor.canEdit {
            ContentUnavailableView("No script permission", systemImage: "lock.fill",
                description: Text(verbatim: editor.notice.isEmpty ? "Only the owner may edit this script." : editor.notice))
        } else {
            VStack(spacing: 12) {
                header(editor)
                Picker("Section", selection: $tab) {
                    ForEach(ScriptTab.allCases) { Text($0.rawValue).tag($0) }
                }
                .pickerStyle(.segmented)
                switch tab {
                case .code: codePane(editor)
                case .ai: aiPane(editor)
                case .console: consolePane(editor)
                }
            }
            #if os(visionOS)
            .padding(18)
            .background(RoundedRectangle(cornerRadius: 20, style: .continuous).fill(.ultraThickMaterial)
                .overlay(RoundedRectangle(cornerRadius: 20, style: .continuous).fill(Color.black.opacity(0.45)))
                .overlay(RoundedRectangle(cornerRadius: 20, style: .continuous).strokeBorder(.white.opacity(0.16))))
            .padding(12)
            #else
            .padding(14)
            #endif
        }
    }

    private func header(_ editor: VWScriptEditor) -> some View {
        HStack {
            Label(editor.isRunning ? "Running" : "Stopped",
                  systemImage: editor.isRunning ? "play.circle.fill" : "stop.circle")
                .foregroundStyle(editor.isRunning ? .green : .secondary)
            Spacer()
            if editor.memoryBytes > 0 { Text("\(editor.memoryBytes / 1024) kB").font(.caption.monospaced()).foregroundStyle(.secondary) }
            if !editor.notice.isEmpty { Text(verbatim: editor.notice).font(.caption).foregroundStyle(.secondary).lineLimit(1) }
        }
    }

    private func codePane(_ editor: VWScriptEditor) -> some View {
        VStack(alignment: .leading, spacing: 10) {
            TextEditor(text: $draft)
                .font(.system(.body, design: .monospaced))
                .scrollContentBackground(.hidden)
                .padding(10)
                .background(.black.opacity(0.35), in: .rect(cornerRadius: 14))
                .frame(minHeight: 240)
            if !editor.diagnostics.isEmpty {
                ScrollView {
                    VStack(alignment: .leading, spacing: 6) {
                        ForEach(Array(editor.diagnostics.enumerated()), id: \.offset) { _, d in
                            Label {
                                Text(verbatim: "Line \(d.line) [\(d.code)]: \(d.message)")
                                    .font(.caption.monospaced())
                            } icon: {
                                Image(systemName: d.isError ? "xmark.octagon.fill" : "exclamationmark.triangle.fill")
                            }
                            .foregroundStyle(d.isError ? .red : .orange)
                        }
                    }
                    .frame(maxWidth: .infinity, alignment: .leading)
                }
                .frame(maxHeight: 100)
            }
            if !importError.isEmpty {
                Text(verbatim: importError).font(.caption).foregroundStyle(.orange)
            }
            HStack(spacing: 8) {
                Button("Import…") { isImporting = true }
                Button("Check") { editor.check(draft) }
                Spacer()
                Button("Save & Run") { editor.saveAndRun(draft) }.buttonStyle(.borderedProminent)
            }
            if editor.isRunning || editor.canUndo {
                HStack(spacing: 8) {
                    if editor.isRunning { Button("Stop", role: .destructive) { editor.stop() } }
                    if editor.canUndo { Button("Undo") { editor.undo() } }
                }
            }
        }
    }

    private func aiPane(_ editor: VWScriptEditor) -> some View {
        VStack(alignment: .leading, spacing: 10) {
            Text("Prompts and this object's script go to the server's AI helper (api.nexus-projects.ai). Drafts are never published until you press Apply.")
                .font(.caption)
                .foregroundStyle(.secondary)
            ScrollView {
                VStack(alignment: .leading, spacing: 10) {
                    ForEach(turns) { turn in
                        VStack(alignment: .leading, spacing: 6) {
                            Text(turn.isAssistant ? "AI Helper" : "You")
                                .font(.caption.bold())
                                .foregroundStyle(turn.isAssistant ? .cyan : .secondary)
                            Text(verbatim: turn.text)
                                .font(.callout)
                            if !turn.proposedSource.isEmpty {
                                HStack {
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
                            }
                        }
                        .padding(10)
                        .frame(maxWidth: .infinity, alignment: .leading)
                        .background(.black.opacity(0.25), in: .rect(cornerRadius: 12))
                    }
                    if editor.aiStatus == .working {
                        HStack(spacing: 8) {
                            ProgressView()
                            Text("Writing and checking Luau...").font(.callout).foregroundStyle(.secondary)
                        }
                    }
                }
            }
            if let problem = dictation.problem {
                Text(verbatim: problem).font(.caption).foregroundStyle(.orange)
            }
            HStack(spacing: 8) {
                TextField("Describe what this object should do...", text: $prompt).textFieldStyle(.roundedBorder)
                Button(dictation.isListening ? "Stop" : "Talk") { dictation.toggle { prompt = $0 } }
                Button("Ask AI") { sendPrompt(editor) }
                    .buttonStyle(.borderedProminent)
                    .disabled(prompt.trimmingCharacters(in: .whitespacesAndNewlines).isEmpty || editor.aiStatus == .working)
            }
        }
    }

    private func consolePane(_ editor: VWScriptEditor) -> some View {
        VStack(alignment: .leading, spacing: 8) {
            ScrollView {
                VStack(alignment: .leading, spacing: 4) {
                    if editor.consoleLines.isEmpty {
                        Text("No console output yet. Use print(...) in your script.").foregroundStyle(.secondary)
                    } else {
                        ForEach(Array(editor.consoleLines.enumerated()), id: \.offset) { _, line in
                            Text(verbatim: line).font(.caption.monospaced()).frame(maxWidth: .infinity, alignment: .leading)
                        }
                    }
                }
            }
            .padding(10).background(.black.opacity(0.35), in: .rect(cornerRadius: 12))
            Button("Refresh") { editor.reload() }
        }
    }

    private func handleImport(_ result: Result<URL, Error>, editor: VWScriptEditor) {
        do {
            let text = try ScriptFileImport.load(url: try result.get())
            draft = text
            importError = ""
            editor.check(text)
        } catch {
            importError = error.localizedDescription
        }
    }

    private func sendPrompt(_ editor: VWScriptEditor) {
        dictation.stop()
        let asked = prompt.trimmingCharacters(in: .whitespacesAndNewlines)
        guard !asked.isEmpty else { return }
        let history = turns.suffix(6).map { ($0.isAssistant ? "assistant:" : "user:") + $0.text }
        turns.append(AiTurn(isAssistant: false, text: asked, proposedSource: ""))
        prompt = ""
        editor.askAi(asked, source: draft, history: history)
    }

    private func sync(_ editor: VWScriptEditor) {
        guard editor.isKnown else { return }
        if editor.thingId != loadedThing {
            loadedThing = editor.thingId
            draft = editor.source
            importError = ""
            turns = []
            lastAiReply = ""
        } else if editor.revision != lastRevision && !editor.source.isEmpty && draft.isEmpty {
            draft = editor.source
        }
        lastRevision = editor.revision
        if (editor.aiStatus == .ready || editor.aiStatus == .error) && !editor.aiReply.isEmpty && editor.aiReply != lastAiReply {
            lastAiReply = editor.aiReply
            turns.append(AiTurn(isAssistant: true, text: editor.aiReply, proposedSource: editor.aiProposedSource))
        }
    }
}
