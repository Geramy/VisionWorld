import SwiftUI

extension MenuPage {
    static let importing = MenuPage(
        "import", title: "Import", symbol: "square.and.arrow.down", isOnlyInWorld: true, isListed: false
    ) { ImportPage() }
}

/// A file before it is imported: the player sees it in the world and gets to know it here.
private struct ImportPage: View {
    @Environment(Entrance.self) private var entrance
    @State private var view: VWImportView?
    @State private var isChoosing = false

    private let isDrill = UserDefaults.standard.string(forKey: "DrillImport") == "finish"
    private var importing: VWImport { entrance.engine.importing }

    private var rows: [String] {
        switch view?.stage {
        case .shown:
            return (view?.advice.filter { $0.cure != nil }.map { "advice-\($0.words)" } ?? [])
                + ["finish", "drag", "unit", "stand", "turn", "bring", "choose", "take-away"]
        case .fetching, .reading, .packing, .sending: return ["cancel"]
        default: return ["choose"]
        }
    }

    var body: some View {
        Group {
            switch view?.stage {
            case .shown: ImportForm(importing: importing, view: view!, isChoosing: $isChoosing)
            case .fetching: busy("Waiting for the file", "It may have to come from iCloud first.")
            case .reading: busy("Reading the file", nil)
            case .packing: finishing("Making it ready for the world", share: nil)
            case .sending: finishing("On its way into the world", share: Double(view!.share))
            case .done:
                ContentUnavailableView {
                    Label("It is in your inventory", systemImage: "checkmark.circle")
                } description: {
                    Text("It also stands where you saw it, if you may build there. You can put it into the world again from your inventory at any time.")
                } actions: {
                    chooseButton("Import something else")
                }
            case .failed:
                ContentUnavailableView {
                    Label("This cannot be shown", systemImage: "exclamationmark.triangle")
                } description: {
                    Text(LocalizedStringKey(view?.problem ?? ""))
                } actions: {
                    chooseButton("Choose another file")
                }
            default:
                ContentUnavailableView {
                    Label("Bring something of your own", systemImage: "square.and.arrow.down")
                } description: {
                    Text("Choose a .glb file. It stands in front of you first, and nobody else sees it.")
                } actions: {
                    chooseButton("Choose a file")
                }
            }
        }
        .controllerMenuNavigation(entrance.menu, page: MenuPage.importing.id, rows: rows)
        .choosesFile($isChoosing, for: importing) {}
        .task {
            while !Task.isCancelled {
                view = importing.view
                if isDrill, view?.stage == .shown, view?.refusal == nil { importing.finish() }
                try? await Task.sleep(for: .milliseconds(100))
            }
        }
    }

    private func chooseButton(_ words: LocalizedStringKey) -> some View {
        let choose = { isChoosing = true }
        return Button(words, systemImage: "folder", action: choose)
            .controllerMenuAction("choose", activate: choose)
    }

    private func busy(_ title: LocalizedStringKey, _ more: LocalizedStringKey?) -> some View {
        VStack(spacing: 16) {
            ProgressView()
            Text(title).font(.headline)
            if let more { Text(more).foregroundStyle(.secondary) }
            Button("Cancel", action: importing.takeAway)
                .controllerMenuAction("cancel", activate: importing.takeAway)
        }
        .frame(maxWidth: .infinity, maxHeight: .infinity)
    }

    /// Everything was looked at, and the player can still change their mind.
    private func finishing(_ title: LocalizedStringKey, share: Double?) -> some View {
        VStack(spacing: 16) {
            if let share {
                ProgressView(value: share).frame(maxWidth: 320)
            } else {
                ProgressView()
            }
            Text(title).font(.headline)
            Button("Cancel", action: importing.stopFinishing)
                .controllerMenuAction("cancel", activate: importing.stopFinishing)
        }
        .frame(maxWidth: .infinity, maxHeight: .infinity)
    }
}

private struct ImportForm: View {
    let importing: VWImport
    let view: VWImportView
    @Binding var isChoosing: Bool
    @State private var drag = VWImportDrag.move

    var body: some View {
        Form {
            Section {
                LabeledContent("Size", value: size)
                LabeledContent("Triangles", value: view.triangles.formatted())
                LabeledContent("Pictures", value: view.pictures.formatted())
                LabeledContent("Room it takes") {
                    if view.bytes > 0 {
                        Text(view.bytes.formatted(.byteCount(style: .file)))
                    } else if view.refusal == nil {
                        ProgressView().controlSize(.small)
                    }
                }
                ForEach(view.advice, id: \.words, content: row)
            } header: {
                Text(verbatim: view.name).lineLimit(1)
            } footer: {
                Text("Only you see it. Nothing leaves your \(DeviceWords.name) before you finish.")
            }
            Section {
                if let refusal = view.refusal {
                    Label(LocalizedStringKey(refusal), systemImage: "exclamationmark.triangle")
                }
                Button("Finish import", systemImage: "checkmark", action: importing.finish)
                    .controllerMenuAction("finish", activate: importing.finish)
            } footer: {
                Text("You then have it in your inventory, and it stands where you see it now. Everyone who comes near can see it.")
            }
            Section {
                Picker("What a drag does", selection: $drag) {
                    Text("Move").tag(VWImportDrag.move)
                    Text("Turn").tag(VWImportDrag.turn)
                    Text("Size").tag(VWImportDrag.size)
                }
                .pickerStyle(.segmented)
                .labelsHidden()
                .onChange(of: drag) { importing.drag = drag }
                .onAppear { drag = importing.drag }
                .controllerMenuPicker("drag", selection: $drag, choices: [.move, .turn, .size])
                Picker("Its unit", selection: unit) {
                    ForEach(VWImportUnit.all, id: \.metres) {
                        Text(LocalizedStringKey($0.name)).tag(Float?.some($0.metres))
                    }
                    if unit.wrappedValue == nil { Text("your own").tag(Float?.none) }
                }
                .controllerMenuPicker("unit", selection: unit, choices: VWImportUnit.all.map { Optional($0.metres) })
                Button("Stand it up or lay it down", systemImage: "arrow.up.and.down.and.arrow.left.and.right",
                       action: importing.standUp)
                    .controllerMenuAction("stand", activate: importing.standUp)
                Button("Turn it", systemImage: "arrow.clockwise", action: turn)
                    .controllerMenuAction("turn", activate: turn)
                Button("Bring it in front of me", systemImage: "arrow.down.to.line", action: importing.bringHere)
                    .controllerMenuAction("bring", activate: importing.bringHere)
            } header: {
                Text("\(DeviceWords.drag) it in the world to")
            }
            Section {
                Button("Choose another file", systemImage: "folder", action: choose)
                    .controllerMenuAction("choose", activate: choose)
                Button("Take it away", systemImage: "trash", role: .destructive, action: importing.takeAway)
                    .controllerMenuAction("take-away", activate: importing.takeAway)
            }
        }
    }

    private func row(_ advice: VWImportAdvice) -> some View {
        VStack(alignment: .leading, spacing: 8) {
            Label(LocalizedStringKey(advice.words), systemImage: "exclamationmark.triangle")
            if let cure = advice.cure {
                let apply = { importing.set(metres: advice.metres) }
                Button(LocalizedStringKey(cure), action: apply)
                    .controllerMenuAction("advice-\(advice.words)", activate: apply)
            }
        }
    }

    private func choose() { isChoosing = true }
    private func turn() { importing.turn(by: 45) }

    /// Nothing after the player changed the size by hand.
    private var unit: Binding<Float?> {
        Binding {
            VWImportUnit.all.first { $0.metres == view.metres }?.metres
        } set: {
            if let metres = $0 { importing.set(metres: metres) }
        }
    }

    /// Width, height and depth, in what the player's region uses.
    private var size: String {
        [view.width, view.height, view.depth].map {
            Measurement(value: Double($0), unit: UnitLength.meters)
                .formatted(.measurement(width: .abbreviated, usage: .general,
                                        numberFormatStyle: .number.precision(.significantDigits(1...3))))
        }.joined(separator: " × ")
    }
}
