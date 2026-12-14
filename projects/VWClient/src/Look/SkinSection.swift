import SwiftUI
import UniformTypeIdentifiers

/// Saves pictures to paint a skin on with any program, and puts painted ones on.
struct SkinSection: View {
    let model: LookModel
    let isWorn: Bool

    @State private var saved: SkinPictureFile?
    @State private var isSaving = false
    @State private var isChoosing = false
    @State private var isOfMakeHuman = false

    static func controllerRows(worn: Bool) -> [String] {
        ["save-skin", "save-guide", "choose-skin", "choose-makehuman"] + (worn ? ["take-skin-off"] : [])
    }

    var body: some View {
        Section {
            Button("Save my skin as a picture", systemImage: "square.and.arrow.down", action: saveSkin)
                .controllerMenuAction("save-skin", activate: saveSkin)
            Button("Save the lines and names", systemImage: "squareshape.split.3x3", action: saveGuide)
                .controllerMenuAction("save-guide", activate: saveGuide)
            .fileExporter(isPresented: $isSaving, document: saved, contentType: .png, defaultFilename: saved?.name) { _ in
                saved = nil
            }
        } footer: {
            Text("Paint on the first picture with any program. Lay the second one over it to see what goes where.")
        }
        Section {
            let painted = { choose(isOfMakeHuman: false) }
            let makeHuman = { choose(isOfMakeHuman: true) }
            Button("Choose a painted skin", systemImage: "paintbrush", action: painted)
                .controllerMenuAction("choose-skin", activate: painted)
            Button("Choose a MakeHuman skin", systemImage: "person.crop.square", action: makeHuman)
                .controllerMenuAction("choose-makehuman", activate: makeHuman)
                .fileImporter(isPresented: $isChoosing, allowedContentTypes: [.png, .jpeg]) { result in
                    guard case .success(let file) = result else { return }
                    Task { await model.choose(skin: file, isOfMakeHuman: isOfMakeHuman) }
                }
            if isWorn {
                Button("Take the painted skin off", systemImage: "arrow.uturn.backward", action: model.takeSkinOff)
                    .controllerMenuAction("take-skin-off", activate: model.takeSkinOff)
            }
            if model.isPreparingSkin { ProgressView().frame(maxWidth: .infinity) }
            if let problem = model.skinProblem {
                Label(LocalizedStringKey(problem), systemImage: "exclamationmark.triangle")
            }
        } footer: {
            Text("Everybody sees it once you save. Others can report it. Underwear always stays on.")
        }
        .disabled(model.isPreparingSkin)
    }

    private func saveSkin() { Task { save(await model.skinTemplate(), as: "My skin") } }
    private func saveGuide() { save(model.skinGuide, as: "Skin lines and names") }

    private func save(_ picture: Data?, as name: String) {
        guard let picture else { return }
        saved = SkinPictureFile(name: name, picture: picture)
        isSaving = true
    }

    private func choose(isOfMakeHuman: Bool) {
        self.isOfMakeHuman = isOfMakeHuman
        isChoosing = true
    }
}

private struct SkinPictureFile: FileDocument {
    static let readableContentTypes = [UTType.png]

    let name: String
    let picture: Data

    init(name: String, picture: Data) {
        self.name = name
        self.picture = picture
    }

    init(configuration: ReadConfiguration) throws {
        throw CocoaError(.featureUnsupported)
    }

    func fileWrapper(configuration: WriteConfiguration) throws -> FileWrapper {
        FileWrapper(regularFileWithContents: picture)
    }
}
