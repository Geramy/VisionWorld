import SwiftUI

/// How an entry looks, in the list and as a tile.
extension VWEntry {
    var symbol: String {
        if isHome {
            return switch number {
            case 1: "cube"
            case 2: "person.crop.square"
            case 3: "tshirt"
            case 4: "photo.on.rectangle"
            case .notes: "note.text"
            case .places: "mappin.and.ellipse"
            case 7: "curlybraces"
            case 8: "viewfinder"
            default: "trash"
            }
        }
        return switch kind {
        case .folder: "folder.fill"
        case .thing: "cube.fill"
        case .look: "person.crop.square.fill"
        case .clothes: "tshirt.fill"
        case .picture: "photo.fill"
        case .note: "doc.text.fill"
        case .place: "mappin.circle.fill"
        case .script: "curlybraces.square.fill"
        case .scan: "viewfinder.circle.fill"
        @unknown default: "questionmark.square"
        }
    }

    var tint: Color {
        switch kind {
        case .folder: isHome ? .primary : .cyan
        case .thing: .orange
        case .look, .clothes: .pink
        case .picture: .green
        case .note: .yellow
        case .place: .red
        case .script: .purple
        default: .secondary
        }
    }

    var picture: some View {
        Image(systemName: symbol)
            .symbolRenderingMode(.hierarchical)
            .foregroundStyle(tint)
            .accessibilityHidden(true)
    }

    /// The folder in a search, or who made it and when.
    var details: Text? {
        if let liesIn {
            return Text("In \(liesIn)")
        }
        guard let changedAt, kind != .folder else { return nil }
        let when = Text(changedAt, format: .relative(presentation: .named))
        // Others chose their names, so they are not read as markup.
        return maker.map { Text("By \(Text(verbatim: $0)), \(when)") } ?? when
    }
}

extension VWEntryOption {
    var symbol: String {
        switch self {
        case .open: "arrow.up.forward.square"
        case .goThere: "figure.walk"
        case .placeIt: "cube.transparent"
        case .rename: "pencil"
        case .move: "folder"
        case .copy: "plus.square.on.square"
        case .rights: "lock.open"
        case .giveAway: "gift"
        case .throwAway: "trash"
        case .restore: "arrow.uturn.backward"
        case .remove, .emptyTrash: "trash.slash"
        @unknown default: "questionmark"
        }
    }

    var role: ButtonRole? {
        switch self {
        case .throwAway, .remove, .emptyTrash: .destructive
        default: nil
        }
    }
}

/// The options of one entry or of several, for a menu of any sort.
struct EntryOptionButtons: View {
    let options: [VWEntryOption]
    var usesController = false
    let choose: (VWEntryOption) -> Void

    var body: some View {
        ForEach(options, id: \.rawValue) { option in
            let action = { choose(option) }
            let button = Button(LocalizedStringKey(option.name), systemImage: option.symbol,
                                role: option.role, action: action)
            if usesController {
                button.controllerMenuAction("option-\(option.rawValue)", activate: action)
            } else {
                button
            }
        }
    }
}
