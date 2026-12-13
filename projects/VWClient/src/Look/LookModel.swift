import Observation
import SwiftUI

/// What a page that changes the player's look shows, and what it does to the editor.
@MainActor @Observable
final class LookModel {
    /// Nothing while the people are still being read from the app.
    private(set) var state: VWLookState?
    private(set) var reach = ""
    var part: LookPart {
        didSet { Self.lastPart = part }
    }
    /// Not in the welcome, as it takes another program.
    let offersSkins: Bool
    private(set) var skinProblem: String?
    private(set) var isPreparingSkin = false
    /// The titles of the groups whose sliders are shown.
    var open: Set<String> = []

    /// In a headset the page comes after the player, and is where it was then.
    private static var lastPart = LookPart.body
    /// The old page may go only after the new one has come.
    private static weak var newest: LookModel?
    private let editor: VWAvatarEditor
    private let skins: VWSkinChoice

    init(editor: VWAvatarEditor, offersSkins: Bool = true) {
        self.editor = editor
        skins = VWSkinChoice(editor: editor)
        self.offersSkins = offersSkins
        part = offersSkins ? Self.lastPart : .body
    }

    var people: [String] { editor.people }

    /// Goes on until the page is gone.
    func run() async {
        Self.newest = self
        while !editor.begin(), !Task.isCancelled {
            try? await Task.sleep(for: .milliseconds(250))
        }
        state = editor.state
        // So that there is something to drag right away.
        let groups = state?.sliderGroups ?? []
        open = Set([groups.first { !$0.isOfFace }, groups.first(where: \.isOfFace)].compactMap { $0?.title })
        await paintAsLaunched()
        while !Task.isCancelled {
            reach = editor.reach
            try? await Task.sleep(for: .milliseconds(500))
        }
    }

    /// Launch with "-PaintSkin <path>" to put a skin on without the chooser.
    private func paintAsLaunched() async {
        guard offersSkins, let path = UserDefaults.standard.string(forKey: "PaintSkin") else { return }
        part = .skin
        // Some systems end the app when all of the page changes before it was drawn once.
        try? await Task.sleep(for: .seconds(1))
        await choose(skin: URL(filePath: path), isOfMakeHuman: false)
        if UserDefaults.standard.bool(forKey: "SavePaintedSkin") { change { $0.save() } }
    }

    func end() {
        guard Self.newest === self || Self.newest == nil else { return }
        editor.end()
        #if !os(visionOS)
            Self.lastPart = .body
        #endif
    }

    func choose(skin: URL, isOfMakeHuman: Bool) async {
        isPreparingSkin = true
        skinProblem = await skins.choose(skin: skin, isOfMakeHuman: isOfMakeHuman)
        isPreparingSkin = false
        state = editor.state
    }

    func takeSkinOff() { change { _ in skins.takeSkinOff() } }

    func skinTemplate() async -> Data? {
        isPreparingSkin = true
        defer { isPreparingSkin = false }
        return await skins.template()
    }

    var skinGuide: Data? { skins.skinGuide }

    func change(_ step: (VWAvatarEditor) -> Void) {
        guard state != nil else { return }
        step(editor)
        state = editor.state
    }
}

enum LookPart: CaseIterable {
    case body, face, clothes, colors, skin

    var title: LocalizedStringKey {
        switch self {
        case .body: "Body"
        case .face: "Face"
        case .clothes: "Clothes"
        case .colors: "Colors"
        case .skin: "Skin"
        }
    }
}
