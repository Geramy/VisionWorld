import Observation
import SwiftUI

/// What a page that changes the player's look shows, and what it does to the editor.
@MainActor @Observable
final class LookModel {
    /// Nothing while the people are still being read from the app.
    private(set) var state: VWLookState?
    private(set) var reach = ""
    var part = LookPart.body
    /// The titles of the groups whose sliders are shown.
    var open: Set<String> = []

    private let editor: VWAvatarEditor

    init(editor: VWAvatarEditor) {
        self.editor = editor
    }

    var people: [String] { editor.people }

    /// Goes on until the page is gone.
    func run() async {
        while !editor.begin(), !Task.isCancelled {
            try? await Task.sleep(for: .milliseconds(250))
        }
        state = editor.state
        // So that there is something to drag right away.
        let groups = state?.sliderGroups ?? []
        open = Set([groups.first { !$0.isOfFace }, groups.first(where: \.isOfFace)].compactMap { $0?.title })
        while !Task.isCancelled {
            reach = editor.reach
            try? await Task.sleep(for: .milliseconds(500))
        }
    }

    func end() { editor.end() }

    func change(_ step: (VWAvatarEditor) -> Void) {
        guard state != nil else { return }
        step(editor)
        state = editor.state
    }
}

enum LookPart: CaseIterable {
    case body, face, clothes, colors

    var title: LocalizedStringKey {
        switch self {
        case .body: "Body"
        case .face: "Face"
        case .clothes: "Clothes"
        case .colors: "Colors"
        }
    }
}
