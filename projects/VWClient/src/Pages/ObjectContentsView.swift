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
-- Vision World Helicopter (Quick-tap menu, 4 seats, physical headset hand joysticks, GLB animations)
object:setRotorcraft(44000, 18000, 14000, 12000)
object:addSeat("pilot", 0.79, -1.78, 3.65, 180)
object:addSeat("copilot", -0.15, -1.78, 3.65, 180)
object:addSeat("cabin_right", 0.70, -1.78, 1.80, 180)
object:addSeat("cabin_left", -0.15, -1.78, 1.80, 180)
object:addControl("CyclicStick", "joystick", { minX = -25, maxX = 25, minY = -25, maxY = 25, reach = 0.95 })
object:addControl("CollectiveLever", "lever", { minX = 0, maxX = -40, reach = 0.85 })
local doorOpen, engineRunning = false, false
local collective, pitch, roll, yaw = 0.0, 0.0, 0.0, 0.0

local function refreshMenu()
    local items = {
        { id = "sit", label = "Sit", symbol = "chair" },
        { id = "door", label = if doorOpen then "Close Door" else "Open Door", symbol = "door.left.hand.open" },
        { id = "engine", label = if engineRunning then "Stop Engine" else "Start Engine", symbol = "fan.fill" },
    }
    if engineRunning then
        table.insert(items, { id = "climb", label = "Lift Off / Climb", symbol = "arrow.up.circle" })
        table.insert(items, { id = "hover", label = "Hover", symbol = "equal.circle" })
        table.insert(items, { id = "land", label = "Descend / Land", symbol = "arrow.down.circle" })
    end
    object:setMenu(items)
end
refreshMenu()

object:onMenuAction(function(player, actionId: string)
    if actionId == "sit" then object:sit(player)
    elseif actionId == "door" then
        doorOpen = not doorOpen
        object:playAnimation(if doorOpen then "OpenDoor" else "CloseDoor", false, 1.0)
        object:setPartSolid("CabinDoor", not doorOpen)
        refreshMenu()
    elseif actionId == "engine" then
        engineRunning = not engineRunning
        if engineRunning then object:playAnimation("SpinRotors", true, 3.0); collective = 0.42
        else object:stopAnimation("SpinRotors"); collective, pitch, roll = 0.0, 0.0, 0.0 end
        object:setRotorControls(collective, pitch, roll, yaw)
        refreshMenu()
    elseif actionId == "climb" and engineRunning then collective = 0.65; object:setRotorControls(collective, pitch, roll, yaw)
    elseif actionId == "hover" and engineRunning then collective = 0.46; pitch = 0.0; roll = 0.0; object:setRotorControls(collective, pitch, roll, yaw)
    elseif actionId == "land" and engineRunning then collective = 0.30; object:setRotorControls(collective, pitch, roll, yaw)
    end
end)

object:onControl("CyclicStick", function(_p, x: number, y: number, active: boolean)
    if not engineRunning then return end
    roll = if active then x else 0.0; pitch = if active then y else 0.0
    object:setRotorControls(collective, pitch, roll, yaw)
end)

object:onControl("CollectiveLever", function(_p, x: number, _y: number, _active: boolean)
    if not engineRunning and x > 0.15 then engineRunning = true; object:playAnimation("SpinRotors", true, 3.0); refreshMenu() end
    collective = x; object:setRotorControls(collective, pitch, roll, yaw)
end)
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
