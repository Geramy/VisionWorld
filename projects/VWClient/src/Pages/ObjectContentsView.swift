import SwiftUI

/// Object Inventory ("Contents") folder tab inside Edit Mode: shows scripts living inside the
/// object, supports importing `.luau` files, creating starter/helicopter scripts, running/stopping,
/// and editing code + console right inside the object.
struct ObjectContentsView: View {
    let editor: VWScriptEditor
    let canEditObject: Bool

    @State private var draft = ""
    @State private var loadedThing: UInt64 = 0
    @State private var showEditor = false
    @State private var isImporting = false
    @State private var importError = ""
    @State private var aiPrompt = ""

    private static let helicopterStarter = """
--!strict
-- Vision World Helicopter Script (clickable CabinDoor, CyclicStick, CollectiveLever + GLB animations)
object:setRotorcraft(22000, 4500, 3500, 2500)
local doorOpen, engineRunning = false, false
local collective, pitch, roll, yaw = 0.0, 0.0, 0.0, 0.0

object:onPartClick("CabinDoor", function(_player, _partName, _partId)
    doorOpen = not doorOpen
    object:playAnimation(if doorOpen then "OpenDoor" else "CloseDoor", false, 1.0)
    object:setPartSolid("CabinDoor", not doorOpen)
end)

object:onPartClick("CyclicStick", function(_player, _partName, _partId)
    engineRunning = not engineRunning
    if engineRunning then
        object:playAnimation("SpinRotors", true, 3.0)
        object:setPartTransform("CyclicStick", 0, 0, 0, -12, 0, 0)
        collective = 0.48
    else
        object:stopAnimation("SpinRotors")
        object:setPartTransform("CyclicStick", 0, 0, 0, 0, 0, 0)
        collective = 0.0
    end
    object:setRotorControls(collective, pitch, roll, yaw)
end)

object:onPartClick("CollectiveLever", function(_player, _partName, _partId)
    collective = if collective < 0.4 then 0.50 elseif collective < 0.7 then 0.80 else 0.0
    object:setPartTransform("CollectiveLever", 0, 0, 0, -collective * 35, 0, 0)
    object:setRotorControls(collective, pitch, roll, yaw)
end)

function onMessage(name: string, value: Value)
    if typeof(value) ~= "number" then return end
    if name == "heli_collective" then collective = value
    elseif name == "heli_pitch" then pitch = value
    elseif name == "heli_roll" then roll = value
    elseif name == "heli_yaw" then yaw = value
    end
    object:setRotorControls(collective, pitch, roll, yaw)
end
"""

    var body: some View {
        VStack(alignment: .leading, spacing: 12) {
            GroupBox {
                VStack(alignment: .leading, spacing: 10) {
                    HStack {
                        Label("Contents (Object Inventory)", systemImage: "folder.fill")
                            .font(.subheadline.bold())
                            .foregroundStyle(.yellow)
                        Spacer()
                        if canEditObject && editor.canEdit {
                            Button { isImporting = true } label: {
                                Label("Import .luau…", systemImage: "square.and.arrow.down")
                            }
                            .buttonStyle(.bordered)
                        }
                    }

                    if !editor.isKnown {
                        HStack(spacing: 8) {
                            ProgressView()
                            Text("Loading object contents...").font(.caption).foregroundStyle(.secondary)
                        }
                    } else if editor.source.isEmpty && draft.isEmpty {
                        VStack(alignment: .leading, spacing: 8) {
                            Text("This object's Contents folder is empty. Import a .luau script or create one to run inside this object.")
                                .font(.caption)
                                .foregroundStyle(.secondary)
                            if canEditObject && editor.canEdit {
                                HStack(spacing: 8) {
                                    Button("New Script") {
                                        draft = "-- Runs inside this object\nfunction onTick(dt)\nend\n"
                                        showEditor = true
                                    }
                                    Button("New Helicopter Script") {
                                        draft = Self.helicopterStarter
                                        showEditor = true
                                    }
                                    .buttonStyle(.borderedProminent)
                                }
                            }
                        }
                    } else {
                        scriptRow
                    }
                }
                .padding(.top, 2)
            }

            if !importError.isEmpty {
                Text(verbatim: importError).font(.caption).foregroundStyle(.orange)
            }

            if showEditor && canEditObject && editor.canEdit {
                editorPane
            }
        }
        .onAppear { sync() }
        .onChange(of: editor.revision) { _, _ in sync() }
        .fileImporter(isPresented: $isImporting, allowedContentTypes: ScriptFileImport.allowedTypes) { result in
            do {
                let text = try ScriptFileImport.load(url: try result.get())
                draft = text
                importError = ""
                showEditor = true
                editor.check(text)
            } catch {
                importError = error.localizedDescription
            }
        }
    }

    private var scriptRow: some View {
        HStack(spacing: 10) {
            Image(systemName: "doc.text.fill").foregroundStyle(.cyan)
            VStack(alignment: .leading, spacing: 2) {
                Text("main.luau").font(.callout.monospaced().bold())
                HStack(spacing: 8) {
                    Label(editor.isRunning ? "Running" : "Stopped",
                          systemImage: editor.isRunning ? "play.circle.fill" : "stop.circle")
                        .font(.caption)
                        .foregroundStyle(editor.isRunning ? .green : .secondary)
                    if editor.memoryBytes > 0 {
                        Text("\(editor.memoryBytes / 1024) kB").font(.caption2.monospaced()).foregroundStyle(.secondary)
                    }
                }
            }
            Spacer()
            if canEditObject && editor.canEdit {
                Button(showEditor ? "Hide Code" : "Edit Code") { showEditor.toggle() }
                if editor.isRunning {
                    Button("Stop", role: .destructive) { editor.stop() }
                } else {
                    Button("Run") { editor.saveAndRun(draft.isEmpty ? editor.source : draft) }
                        .buttonStyle(.borderedProminent)
                }
            }
        }
        .padding(10)
        .background(.black.opacity(0.24), in: .rect(cornerRadius: 10))
    }

    private var editorPane: some View {
        VStack(alignment: .leading, spacing: 8) {
            TextEditor(text: $draft)
                .font(.system(.caption, design: .monospaced))
                .scrollContentBackground(.hidden)
                .padding(8)
                .background(.black.opacity(0.35), in: .rect(cornerRadius: 10))
                .frame(minHeight: 180)
            if !editor.diagnostics.isEmpty {
                ForEach(Array(editor.diagnostics.prefix(4).enumerated()), id: \.offset) { _, d in
                    Text(verbatim: "Line \(d.line): \(d.message)")
                        .font(.caption.monospaced())
                        .foregroundStyle(d.isError ? .red : .orange)
                }
            }
            HStack(spacing: 8) {
                Button("Check") { editor.check(draft) }
                Button("Save & Run") { editor.saveAndRun(draft) }.buttonStyle(.borderedProminent)
                if editor.isRunning { Button("Stop", role: .destructive) { editor.stop() } }
                if !editor.notice.isEmpty {
                    Text(verbatim: editor.notice).font(.caption).foregroundStyle(.secondary).lineLimit(1)
                }
            }
            HStack(spacing: 8) {
                TextField("Ask AI to edit this script...", text: $aiPrompt).textFieldStyle(.roundedBorder)
                Button("Ask AI") {
                    let q = aiPrompt.trimmingCharacters(in: .whitespacesAndNewlines)
                    guard !q.isEmpty else { return }
                    aiPrompt = ""
                    editor.askAi(q, source: draft, history: [])
                }
                .disabled(aiPrompt.trimmingCharacters(in: .whitespacesAndNewlines).isEmpty || editor.aiStatus == .working)
            }
            if !editor.aiProposedSource.isEmpty {
                HStack {
                    Text("AI draft ready").font(.caption.bold()).foregroundStyle(.cyan)
                    Spacer()
                    Button("Apply & Run") {
                        draft = editor.aiProposedSource
                        editor.saveAndRun(draft)
                    }
                    .buttonStyle(.borderedProminent)
                }
            }
            if !editor.consoleLines.isEmpty {
                VStack(alignment: .leading, spacing: 2) {
                    Text("Console").font(.caption2.bold()).foregroundStyle(.secondary)
                    ForEach(Array(editor.consoleLines.suffix(6).enumerated()), id: \.offset) { _, line in
                        Text(verbatim: line).font(.caption2.monospaced())
                    }
                }
                .padding(8)
                .frame(maxWidth: .infinity, alignment: .leading)
                .background(.black.opacity(0.28), in: .rect(cornerRadius: 8))
            }
        }
    }

    private func sync() {
        guard editor.isKnown else { return }
        if editor.thingId != loadedThing {
            loadedThing = editor.thingId
            draft = editor.source
            importError = ""
        } else if draft.isEmpty && !editor.source.isEmpty {
            draft = editor.source
        }
    }
}
