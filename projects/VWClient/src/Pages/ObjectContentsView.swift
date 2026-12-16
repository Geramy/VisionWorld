import SwiftUI

/// Scripts tab inside Object Edit Mode: displays a clean list box of scripts attached to the
/// object. Clicking a script opens `ObjectScriptDetailView` to read, edit, run, inspect console
/// output, and chat with the AI helper.
struct ObjectContentsView: View {
    let editor: VWScriptEditor
    let canEditObject: Bool

    @State private var draft = ""
    @State private var scriptName = "main.luau"
    @State private var loadedThing: UInt64 = 0
    @State private var isOpeningScript = false
    @State private var isImporting = false
    @State private var importError = ""

    private var hasScript: Bool { !editor.source.isEmpty || !draft.isEmpty }
    private var canWrite: Bool { canEditObject && editor.canEdit }

    var body: some View {
        Group {
            if isOpeningScript && hasScript {
                ObjectScriptDetailView(
                    editor: editor,
                    scriptName: scriptName,
                    canWrite: canWrite,
                    draft: $draft,
                    onImport: { isImporting = true },
                    onBack: { isOpeningScript = false }
                )
            } else {
                listBoxView
            }
        }
        .onAppear { sync() }
        .onChange(of: editor.revision) { _, _ in sync() }
        .fileImporter(isPresented: $isImporting, allowedContentTypes: ScriptFileImport.allowedTypes) { result in
            do {
                let url = try result.get()
                let text = try ScriptFileImport.load(url: url)
                draft = text
                scriptName = Self.resolvedName(source: text, fallback: url.lastPathComponent)
                importError = ""
                isOpeningScript = true
                editor.check(text)
            } catch {
                importError = error.localizedDescription
            }
        }
    }

    private var listBoxView: some View {
        VStack(alignment: .leading, spacing: 10) {
            HStack(spacing: 8) {
                Label("Object Scripts", systemImage: "scroll.fill")
                    .font(.subheadline.bold())
                    .foregroundStyle(.cyan)
                Spacer()
                if canWrite {
                    Button {
                        draft = ScriptTemplates.blank
                        scriptName = "main.luau"
                        isOpeningScript = true
                    } label: {
                        Label("New", systemImage: "plus")
                    }
                    Button {
                        draft = ScriptTemplates.helicopterTwoSeat
                        scriptName = "helicopter.luau"
                        isOpeningScript = true
                    } label: {
                        Label("Helicopter", systemImage: "airplane")
                    }
                    Button { isImporting = true } label: {
                        Label("Import…", systemImage: "square.and.arrow.down")
                    }
                }
            }
            .buttonStyle(.bordered)
            .controlSize(.small)

            if !importError.isEmpty {
                Text(verbatim: importError).font(.caption).foregroundStyle(.orange)
            }

            VStack(spacing: 0) {
                if !editor.isKnown {
                    HStack(spacing: 8) {
                        ProgressView()
                        Text("Loading scripts...").font(.callout).foregroundStyle(.secondary)
                    }
                    .frame(maxWidth: .infinity, minHeight: 160)
                } else if !hasScript {
                    VStack(spacing: 10) {
                        Image(systemName: "doc.text.magnifyingglass")
                            .font(.title2)
                            .foregroundStyle(.secondary)
                        Text("No scripts in this object")
                            .font(.callout.bold())
                        Text(canWrite
                             ? "Create a new Luau script, load the 2-seat Helicopter script, or import a .luau file."
                             : "This object has no attached script.")
                            .font(.caption)
                            .foregroundStyle(.secondary)
                            .multilineTextAlignment(.center)
                            .frame(maxWidth: 320)
                    }
                    .padding(24)
                    .frame(maxWidth: .infinity, minHeight: 180)
                } else {
                    scriptRow
                    Spacer(minLength: 0)
                }
            }
            .frame(maxWidth: .infinity, maxHeight: .infinity, alignment: .topLeading)
            .background(.black.opacity(0.32), in: .rect(cornerRadius: 12))
            .overlay(RoundedRectangle(cornerRadius: 12).strokeBorder(.white.opacity(0.14)))
        }
    }

    private var scriptRow: some View {
        let code = draft.isEmpty ? editor.source : draft
        let lines = max(1, code.split(omittingEmptySubsequences: false, whereSeparator: \.isNewline).count)
        return HStack(spacing: 12) {
            Button {
                if draft.isEmpty { draft = editor.source }
                isOpeningScript = true
            } label: {
                HStack(spacing: 10) {
                    Image(systemName: "chevron.left.forwardslash.chevron.right")
                        .font(.callout.bold())
                        .foregroundStyle(.cyan)
                        .frame(width: 28, height: 28)
                        .background(.cyan.opacity(0.16), in: .rect(cornerRadius: 7))
                    VStack(alignment: .leading, spacing: 2) {
                        Text(verbatim: scriptName).font(.callout.monospaced().bold()).foregroundStyle(.primary)
                        HStack(spacing: 8) {
                            Label(editor.isRunning ? "Running" : "Stopped",
                                  systemImage: editor.isRunning ? "play.circle.fill" : "stop.circle")
                                .foregroundStyle(editor.isRunning ? .green : .secondary)
                            Text("\(lines) lines").foregroundStyle(.secondary)
                            if editor.memoryBytes > 0 {
                                Text("\(editor.memoryBytes / 1024) kB").foregroundStyle(.secondary)
                            }
                        }
                        .font(.caption)
                    }
                    Spacer()
                    Text(canWrite ? "Open" : "Read").font(.caption).foregroundStyle(.secondary)
                    Image(systemName: "chevron.right").font(.caption.bold()).foregroundStyle(.secondary)
                }
                .contentShape(Rectangle())
            }
            .buttonStyle(.plain)

            if canWrite {
                if editor.isRunning {
                    Button("Stop", role: .destructive) { editor.stop() }
                        .buttonStyle(.bordered).controlSize(.small)
                } else {
                    Button("Run") { editor.saveAndRun(code) }
                        .buttonStyle(.borderedProminent).controlSize(.small)
                }
            }
        }
        .padding(.horizontal, 12)
        .padding(.vertical, 10)
        .background(.white.opacity(0.04))
        .overlay(alignment: .bottom) { Divider().opacity(0.4) }
    }

    private func sync() {
        guard editor.isKnown else { return }
        if editor.thingId != loadedThing {
            loadedThing = editor.thingId
            draft = editor.source
            scriptName = Self.resolvedName(source: editor.source, fallback: "main.luau")
            isOpeningScript = false
            importError = ""
        } else if draft.isEmpty && !editor.source.isEmpty {
            draft = editor.source
            scriptName = Self.resolvedName(source: editor.source, fallback: scriptName)
        }
    }

    private static func resolvedName(source: String, fallback: String) -> String {
        for line in source.split(separator: "\n", maxSplits: 8) {
            let trimmed = line.trimmingCharacters(in: .whitespaces)
            if trimmed.hasPrefix("-- @name ") {
                let name = String(trimmed.dropFirst(9)).trimmingCharacters(in: .whitespaces)
                if !name.isEmpty { return name }
            }
        }
        return fallback.isEmpty ? "main.luau" : fallback
    }
}
